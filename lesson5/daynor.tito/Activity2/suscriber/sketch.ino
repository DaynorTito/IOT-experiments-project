#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>

const uint8_t LCD_I2C_ADDRESS = 0x27;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;
const unsigned long REINTENTO_DELAY = 5000;
const unsigned long WIFI_WAIT = 500;
const unsigned long SERIAL_SPEED = 115200;
const uint16_t MQTT_SECURE_PORT = 8883;

const char* RED_WIFI = "Wokwi-GUEST";
const char* CLAVE_WIFI = "";
const char* BROKER_MQTT = "1666d9940ce34668bc594248816e70de.s1.eu.hivemq.cloud";
const char* CLIENTE_ID = "MiESP32Subscriber";
const char* USUARIO_MQTT = "suscriber";
const char* CLAVE_MQTT = "Admin123";
const char* TOPICO_MQTT = "home/hall/temperature1";

const char* MENSAJE_INICIAL = "Esperando datos...";
const char* ETIQUETA_TEMP = "Temperatura:";
const char* UNIDAD_TEMP = " °C";

const char* CERT_HIVEMQ_ROOT = \
"-----BEGIN CERTIFICATE-----\n" \
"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\n" \
"-----END CERTIFICATE-----\n" ;


WiFiClientSecure clienteSeguro;
PubSubClient clienteMQTT(clienteSeguro);
LiquidCrystal_I2C lcdDisplay(LCD_I2C_ADDRESS, LCD_COLS, LCD_ROWS);

String ultimoMensaje = "";

void setup() {
  Serial.begin(SERIAL_SPEED);
  inicializarLcd();
  conectarWiFi();
  configurarTLS();
  clienteMQTT.setServer(BROKER_MQTT, MQTT_SECURE_PORT);
  clienteMQTT.setCallback(procesarMensajeRecibido);
}

void loop() {
  mantenerConexionMQTT();
  clienteMQTT.loop();
}

void inicializarLcd() {
  lcdDisplay.init();
  lcdDisplay.backlight();
  lcdDisplay.setCursor(0, 0);
  lcdDisplay.print(MENSAJE_INICIAL);
}

void conectarWiFi() {
  Serial.print("Conectando a WiFi");
  WiFi.begin(RED_WIFI, CLAVE_WIFI);
  while (WiFi.status() != WL_CONNECTED) {
    delay(WIFI_WAIT);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado");
  Serial.print("IP asignada: ");
  Serial.println(WiFi.localIP());
}

void configurarTLS() {
  Serial.println("Configurando conexión segura TLS...");
  clienteSeguro.setCACert(CERT_HIVEMQ_ROOT);
  Serial.println("TLS configurado correctamente");
}

void mantenerConexionMQTT() {
  while (!clienteMQTT.connected()) {
    conectarBrokerMQTT();
  }
}

bool conectarBrokerMQTT() {
  Serial.print("Conectando al broker MQTT de forma segura...");
  if (clienteMQTT.connect(CLIENTE_ID, USUARIO_MQTT, CLAVE_MQTT)) {
    Serial.println(" Conexión exitosa");
    clienteMQTT.subscribe(TOPICO_MQTT);
    Serial.println("Suscrito al tópico de temperatura");
    return true;
  }

  Serial.print(" Falló! Código: ");
  Serial.println(clienteMQTT.state());
  Serial.println("Reintentando en 5 segundos...");
  delay(REINTENTO_DELAY);
  return false;
}

void procesarMensajeRecibido(char* topic, byte* payload, unsigned int length) {
  String mensaje = convertirPayloadAString(payload, length);
  manejarMensaje(mensaje);
}

void manejarMensaje(const String& mensaje) {
  Serial.print("Mensaje recibido: ");
  Serial.println(mensaje);

  if (mensaje != ultimoMensaje) {
    ultimoMensaje = mensaje;
    mostrarTemperaturaEnLcd(mensaje);
  }
}

void mostrarTemperaturaEnLcd(const String& temperatura) {
  lcdDisplay.clear();
  lcdDisplay.setCursor(0, 0);
  lcdDisplay.print(ETIQUETA_TEMP);
  lcdDisplay.setCursor(0, 1);
  lcdDisplay.print(temperatura + UNIDAD_TEMP);
}

String convertirPayloadAString(byte* payload, unsigned int length) {
  String mensaje = "";
  for (int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }
  return mensaje;
}
