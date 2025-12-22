#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>

LiquidCrystal_I2C lcdScreen(0x27, 16, 2);

const int LED_SEQUIA = 19;
const int LED_SOBRECAL = 18;

const char* SSID_WIFI = "Wokwi-GUEST";
const char* PASSWORD_WIFI = "";

const char* MQTT_SERVER = "b87615cda04d40e8afd72410e6afbbd4.s1.eu.hivemq.cloud";
const int MQTT_PORT = 8883;
const char* MQTT_USER = "subscriber_lab1";
const char* MQTT_PASS = "Admin123";
const char* TOPIC_ALERT = "/iot/alertas";

const char* ROOT_CERT = \
"-----BEGIN CERTIFICATE-----\n" \
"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\n" \
"-----END CERTIFICATE-----\n";

WiFiClientSecure wifiSecureClient;
PubSubClient mqttClient(wifiSecureClient);

void setup() {
  iniciarSerial();
  configurarLCD();
  configurarLeds();
  conectarWifi();
  configurarTLS();
  inicializarMqtt();
}

void loop() {
  mantenerConexionMqtt();
  mqttClient.loop();
}


void iniciarSerial() {
  Serial.begin(115200);
}

void configurarLCD() {
  lcdScreen.init();
  lcdScreen.backlight();
}

void configurarLeds() {
  pinMode(LED_SEQUIA, OUTPUT);
  pinMode(LED_SOBRECAL, OUTPUT);
}

void conectarWifi() {
  Serial.print("Conectando a WiFi...");
  WiFi.begin(SSID_WIFI, PASSWORD_WIFI);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println(" conectado!");
}

void configurarTLS() {
  Serial.println("Configurando TLS seguro...");
  wifiSecureClient.setCACert(ROOT_CERT);
  Serial.println("TLS configurado correctamente");
}

void inicializarMqtt() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(procesarMensajeMqtt);
}

void mantenerConexionMqtt() {
  if (!mqttClient.connected()) {
    reconectarBroker();
  }
}

void procesarMensajeMqtt(char* topic, byte* payload, unsigned int length) {
  String mensaje = extraerMensaje(payload, length);
  
  Serial.println("Mensaje recibido:");
  Serial.println(mensaje);
  
  apagarTodosLeds();
  mostrarAlertaLCD(mensaje);
}

String extraerMensaje(byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  return msg;
}

void apagarTodosLeds() {
  digitalWrite(LED_SEQUIA, LOW);
  digitalWrite(LED_SOBRECAL, LOW);
}

void mostrarAlertaLCD(String mensaje) {
  lcdScreen.clear();
  lcdScreen.setCursor(0, 0);
  lcdScreen.print("Alerta:");
  
  if (esAlertaSequia(mensaje)) {
    alertaSequia();
  } else if (esAlertaSobreCal(mensaje)) {
    alertaSobreCal();
  } else {
    alertaDesconocida();
  }
}

bool esAlertaSequia(String msg) {
  return msg.indexOf("drought") != -1;
}

bool esAlertaSobreCal(String msg) {
  return msg.indexOf("overheating") != -1;
}

void alertaSequia() {
  lcdScreen.setCursor(0, 1);
  lcdScreen.print("Posible sequia");
  digitalWrite(LED_SEQUIA, HIGH);
}

void alertaSobreCal() {
  lcdScreen.setCursor(0, 1);
  lcdScreen.print("Sobrecalentamiento");
  digitalWrite(LED_SOBRECAL, HIGH);
}

void alertaDesconocida() {
  lcdScreen.setCursor(0, 1);
  lcdScreen.print("Tipo desconocido");
}

void reconectarBroker() {
  while (!mqttClient.connected()) {
    Serial.print("Intentando conexion MQTT...");
    
    if (conectarMqtt()) {
      conexionExitosa();
    } else {
      conexionFallida();
    }
  }
}

bool conectarMqtt() {
  return mqttClient.connect("ESP32_Client", MQTT_USER, MQTT_PASS);
}

void conexionExitosa() {
  Serial.println(" conectado");
  mqttClient.subscribe(TOPIC_ALERT);
  Serial.println("Suscrito al topic");
}

void conexionFallida() {
  int rc = mqttClient.state();
  Serial.print(" fallo, rc=");
  Serial.print(rc);
  registrarErrorMqtt(rc);
  Serial.println(" reintentando en 2s");
  delay(2000);
}

struct CodigoErrorMqtt {
  int codigo;
  const char* descripcion;
};

const CodigoErrorMqtt ERRORES_MQTT[] = {
  {-4, " (Tiempo de conexion agotado)"},
  {-3, " (Conexion perdida)"},
  {-2, " (Conexion fallida)"},
  {-1, " (Desconectado)"},
  {1, " (Version protocolo incorrecta)"},
  {2, " (ID cliente incorrecto)"},
  {3, " (Servidor no disponible)"},
  {4, " (Credenciales invalidas)"},
  {5, " (No autorizado)"}
};

const int NUM_ERRORES_MQTT = sizeof(ERRORES_MQTT) / sizeof(ERRORES_MQTT[0]);

void registrarErrorMqtt(int codigo) {
  for (int i = 0; i < NUM_ERRORES_MQTT; i++) {
    if (ERRORES_MQTT[i].codigo == codigo) {
      Serial.println(ERRORES_MQTT[i].descripcion);
      return;
    }
  }
  Serial.println(" (Error desconocido)");
}
