#include <Keypad.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define SDA_PIN 21
#define SCL_PIN 22
#define LOCK_SERVO 18
#define LED_OK 4
#define LED_FAIL 2
#define ANALOG_INPUT 34

const byte ROW_COUNT = 4;
const byte COL_COUNT = 4;
const byte PIN_SIZE = 6;
const unsigned long LCD_DELAY = 3000;
const unsigned long BUTTON_DELAY = 50;
const unsigned long INPUT_LIMIT = 30000;

const char* wifiName = "Wokwi-GUEST";
const char* wifiPass = "";
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* mqttTopic = "monitoreo/puerta-acceso1332";
const char* clientName = "ESP32_Puerta_001";

char keypadLayout[ROW_COUNT][COL_COUNT] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte keypadRows[ROW_COUNT] = {13, 12, 14, 27};
byte keypadCols[COL_COUNT] = {26, 25, 33, 32};

Keypad pad = Keypad(makeKeymap(keypadLayout), keypadRows, keypadCols, ROW_COUNT, COL_COUNT);
LiquidCrystal_I2C screen(0x27, 16, 2);
Servo gateMotor;
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

String SECRET_CODE = "123456";
String typedCode = "";
unsigned long lastPress = 0;
unsigned long stateClock = 0;
unsigned long typingStart = 0;
bool typingActive = false;
bool isBlocked = false;
unsigned long reconnectTimer = 0;

enum ModeState {
  MODE_IDLE,
  MODE_CHECK,
  MODE_OPEN,
  MODE_BLOCK,
  MODE_FAULT
};

ModeState mode = MODE_IDLE;

// Prototipos de funciones
void i2cSearch();
void bootSystem();
void readInput();
void checkCode();
void allowAccess();
void rejectAccess();
void fatalError();
void handleKeys();
void compareCode();
void restart();
void lcdMessage(const String &t1, const String &t2 = "");
void ledStatus(bool ok, bool fail);
void moveServo(int pos);
bool digitAllowed(char k);
void drawMask();
void typingTimeout();
void setupWifi();
void setupMqtt();
void mqttReconnect();
void mqttCallback(char* topic, byte* message, unsigned int length);
void publishAccessEvent(String status, String pin);
void processRemoteCommand(String command);

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println("=== INICIANDO PANEL DE SEGURIDAD ===");

  Wire.begin(SDA_PIN, SCL_PIN);
  i2cSearch();

  bootSystem();
  setupWifi();
  setupMqtt();

  Serial.println("Sistema operativo.");
}

void loop() {
  if (!mqttClient.connected()) {
    if (millis() - reconnectTimer > 5000) {
      mqttReconnect();
      reconnectTimer = millis();
    }
  } else {
    mqttClient.loop();
  }

  if (isBlocked) {
    return;
  }

  switch (mode) {
    case MODE_IDLE:     readInput(); break;
    case MODE_CHECK:    checkCode(); break;
    case MODE_OPEN:     allowAccess(); break;
    case MODE_BLOCK:    rejectAccess(); break;
    case MODE_FAULT:    fatalError(); break;
  }

  typingTimeout();
}

void setupWifi() {
  Serial.print("Conectando a WiFi: ");
  Serial.println(wifiName);
  
  lcdMessage("Conectando WiFi", "Espere...");
  
  WiFi.begin(wifiName, wifiPass);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi conectado");
    Serial.print("Direccion IP: ");
    Serial.println(WiFi.localIP());
    lcdMessage("WiFi OK", String(WiFi.localIP().toString()));
    delay(1500);
  } else {
    Serial.println("\nError en WiFi");
    lcdMessage("WiFi ERROR", "Modo local");
    delay(2000);
  }
}

void setupMqtt() {
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
  mqttReconnect();
}

void mqttReconnect() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  
  if (!mqttClient.connected()) {
    Serial.print("Intentando MQTT...");
    
    if (mqttClient.connect(clientName)) {
      Serial.println("Conectado!");
      mqttClient.subscribe(mqttTopic);
      Serial.print("Subscrito a: ");
      Serial.println(mqttTopic);
      
      String msg = "{\"device\":\"" + String(clientName) + "\",\"status\":\"online\"}";
      mqttClient.publish(mqttTopic, msg.c_str());
    } else {
      Serial.print("Fallo, rc=");
      Serial.println(mqttClient.state());
    }
  }
}

void mqttCallback(char* topic, byte* message, unsigned int length) {
  String receivedMsg = "";
  
  for (int i = 0; i < length; i++) {
    receivedMsg += (char)message[i];
  }
  
  Serial.print("Mensaje recibido en [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(receivedMsg);
  
  processRemoteCommand(receivedMsg);
}

void processRemoteCommand(String command) {
  command.trim();
  command.toUpperCase();
  if (command.startsWith("{")) {
    Serial.println("Mensaje JSON del sistema - ignorado");
    return;
  }
  
  if (command == "BLOQUEAR" || command == "BLOCK") {
    isBlocked = true;
    ledStatus(false, true);
    lcdMessage("SISTEMA BLOQUEADO", "Acceso Denegado");
    moveServo(0);
    Serial.println("Sistema bloqueado remotamente");
    
    String msg = "{\"event\":\"system_blocked\",\"device\":\"" + String(clientName) + "\"}";
    mqttClient.publish(mqttTopic, msg.c_str());
    
  } else if (command == "DESBLOQUEAR" || command == "UNLOCK") {
    isBlocked = false;
    Serial.println("Sistema desbloqueado remotamente");
    restart();
    
    String msg = "{\"event\":\"system_unlocked\",\"device\":\"" + String(clientName) + "\"}";
    mqttClient.publish(mqttTopic, msg.c_str());
    
  } else if (command == "ABRIR_REMOTO" || command == "OPEN") {
    isBlocked = false;
    lcdMessage("apertura remota", "Bienvenido!");
    moveServo(180);
    ledStatus(true, false);
    Serial.println("Puerta abierta remotamente");
    
    String msg = "{\"event\":\"remote_open\",\"device\":\"" + String(clientName) + "\"}";
    mqttClient.publish(mqttTopic, msg.c_str());
    
    delay(5000);
    restart();
    
  } else if (command.startsWith("CAMBIAR_PIN:") || command.startsWith("CHANGEPIN:")) {
    int separatorPos = command.indexOf(':');
    if (separatorPos != -1) {
      String newPin = command.substring(separatorPos + 1);
      newPin.trim();
      
      if (newPin.length() == PIN_SIZE) {
        bool allDigits = true;
        for (int i = 0; i < newPin.length(); i++) {
          if (!isDigit(newPin[i])) {
            allDigits = false;
            break;
          }
        }
        
        if (allDigits) {
          SECRET_CODE = newPin;
          lcdMessage("PIN actualizado", "Exitosamente");
          Serial.print("Nueva clave: ");
          Serial.println(SECRET_CODE);
          
          String msg = "{\"event\":\"pin_updated\",\"device\":\"" + String(clientName) + "\"}";
          mqttClient.publish(mqttTopic, msg.c_str());
          
          delay(2000);
          restart();
        } else {
          lcdMessage("Error: PIN", "solo numeros");
          delay(2000);
        }
      } else {
        lcdMessage("Error: PIN debe", "tener 6 digitos");
        delay(2000);
      }
    }
  } else {
    Serial.println("Comando desconocido");
  }
}

void publishAccessEvent(String status, String pin) {
  if (!mqttClient.connected()) {
    return;
  }
  
  String mensaje = "{\"event\":\"access_attempt\",\"device\":\"" + String(clientName) + 
                   "\",\"status\":\"" + status + "\",\"pin\":\"" + pin + 
                   "\",\"timestamp\":" + String(millis()) + "}";
  
  mqttClient.publish(mqttTopic, mensaje.c_str());
  
  Serial.println("Evento publicado:");
  Serial.println(mensaje);
}

void i2cSearch() {
  byte err, addr;
  int count = 0;

  Serial.println("Escaneando I2C...");

  for (addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    err = Wire.endTransmission();
    if (err == 0) {
      Serial.print("Dispositivo hallado: 0x");
      Serial.println(addr, HEX);
      count++;
    }
  }

  if (count == 0) Serial.println("Sin dispositivos I2C.");
}

void bootSystem() {
  screen.init();
  screen.backlight();
  screen.clear();
  screen.print("Cargando...");
  delay(800);

  gateMotor.attach(LOCK_SERVO);
  moveServo(0);

  pinMode(LED_OK, OUTPUT);
  pinMode(LED_FAIL, OUTPUT);
  pinMode(ANALOG_INPUT, INPUT);

  ledStatus(false, false);

  restart();
}

void readInput() {
  handleKeys();
}

void checkCode() {
  compareCode();
}

void allowAccess() {
  if (millis() - stateClock > LCD_DELAY) restart();
}

void rejectAccess() {
  if (millis() - stateClock > LCD_DELAY) restart();
}

void fatalError() {
  if (millis() - stateClock > LCD_DELAY * 2) {
    Serial.println("Recuperando sistema...");
    bootSystem();
  }
}

void handleKeys() {
  char k = pad.getKey();
  if (!k) return;

  unsigned long now = millis();
  if (now - lastPress < BUTTON_DELAY) return;
  lastPress = now;

  if (!typingActive) {
    typingActive = true;
    typingStart = now;
  }

  Serial.print("Tecla: ");
  Serial.println(k);

  if (k == '#') {
    if (typedCode.length() == PIN_SIZE) {
      mode = MODE_CHECK;
      lcdMessage("verificando...", "aguarde");
    } else {
      lcdMessage("Error longitud!", "requiere 6 digs");
      delay(1200);
      lcdMessage("ingrese clave:", ">");
      drawMask();
    }
    return;
  }

  if (k == '*') {
    if (typedCode.length() > 0) {
      typedCode.remove(typedCode.length() - 1);
      lcdMessage("ingrese clave:", ">");
      drawMask();
    }
    return;
  }

  if (k == 'A') {
    typedCode = "";
    typingActive = false;
    lcdMessage("Borrado", "ingrese clave:");
    delay(800);
    lcdMessage("ingrese clave:", ">");
    return;
  }

  if (digitAllowed(k) && typedCode.length() < PIN_SIZE) {
    typedCode += k;
    lcdMessage("ingrese clave:", ">");
    drawMask();
  } else if (typedCode.length() >= PIN_SIZE) {
    lcdMessage("limite alcanzado", "presione #");
    delay(800);
    lcdMessage("ingrese clave:", ">");
    drawMask();
  }
}

void compareCode() {
  Serial.print("Clave ingresada: ");
  Serial.println(typedCode);

  if (typedCode.length() != PIN_SIZE) {
    mode = MODE_FAULT;
    lcdMessage("Fallo", "longitud erronea");
    stateClock = millis();
    return;
  }

  if (typedCode == SECRET_CODE) {
    lcdMessage("acceso permitido", "Bienvenido!");
    moveServo(180);
    ledStatus(true, false);
    mode = MODE_OPEN;
    
    publishAccessEvent("granted", typedCode);
  } else {
    lcdMessage("acceso rechazado", "clave incorrecta");
    ledStatus(false, true);
    moveServo(0);
    mode = MODE_BLOCK;
    
    publishAccessEvent("denied", typedCode);
  }

  stateClock = millis();
}

void restart() {
  typedCode = "";
  typingActive = false;
  moveServo(0);
  ledStatus(false, false);
  mode = MODE_IDLE;
  lcdMessage("ingrese clave:", ">");
}

void lcdMessage(const String &t1, const String &t2) {
  screen.clear();
  screen.setCursor(0, 0);
  screen.print(t1);
  if (t2.length() > 0) {
    screen.setCursor(0, 1);
    screen.print(t2);
  }
}

void ledStatus(bool ok, bool fail) {
  digitalWrite(LED_OK, ok ? HIGH : LOW);
  digitalWrite(LED_FAIL, fail ? HIGH : LOW);
}

void moveServo(int pos) {
  pos = constrain(pos, 0, 180);
  gateMotor.write(pos);
}

bool digitAllowed(char k) {
  return (k >= '0' && k <= '9');
}

void drawMask() {
  screen.setCursor(1, 1);
  for (int i = 0; i < typedCode.length(); i++) screen.print("*");
  for (int j = typedCode.length(); j < PIN_SIZE; j++) screen.print("_");
}

void typingTimeout() {
  if (typingActive && (millis() - typingStart > INPUT_LIMIT)) {
    lcdMessage("tiempo agotado", "intente de nuevo");
    delay(1500);
    restart();
  }
}