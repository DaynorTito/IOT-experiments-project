#include <WiFi.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>


const uint8_t I2C_LCD_ADDR = 0x27;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;


const char* WIFI_NAME = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_SERVER = "broker.hivemq.com";
const uint16_t MQTT_SERVER_PORT = 1883;
const char* CLIENT_IDENTIFIER = "ESP32_Sub_Client";
const char* TOPIC_SUB = "home/hall/temperature1";


const char* LCD_INIT_MSG = "Esperando datos";
const char* LABEL_TEMP = "Leido:";
const char* DEGREE_UNIT = " C";
const unsigned long WIFI_RETRY = 450;
const unsigned long MQTT_RETRY = 9000;

WiFiClient netClient;
PubSubClient mqtt(netClient);
LiquidCrystal_I2C lcd(I2C_LCD_ADDR, LCD_COLS, LCD_ROWS);

String lastPayload = "";


void iniciarWifi();
void configurarLcd();
void reconectarMqtt();
void procesarMensaje(const String& dato);
String payloadAString(byte* datos, unsigned int cantidad);
void mostrarTemperatura(const String& dato);


void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg = payloadAString(payload, length);
  procesarMensaje(msg);
}

void setup() {
  Serial.begin(115200);

  configurarLcd();
  iniciarWifi();

  mqtt.setServer(MQTT_SERVER, MQTT_SERVER_PORT);
  mqtt.setCallback(onMqttMessage);
}


void loop() {
  reconectarMqtt();
  mqtt.loop();
}


void iniciarWifi() {
  Serial.print("Conectando WiFi");
  WiFi.begin(WIFI_NAME, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(WIFI_RETRY);
  }
  Serial.println("\nWiFi OK");
}

void configurarLcd() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(LCD_INIT_MSG);
}

void reconectarMqtt() {
  while (!mqtt.connected()) {
    Serial.print("Conectando a broker... ");

    if (mqtt.connect(CLIENT_IDENTIFIER)) {
      Serial.println("OK");
      mqtt.subscribe(TOPIC_SUB);
    } else {
      Serial.print("Error (");
      Serial.print(mqtt.state());
      Serial.println(") esperando...");
      delay(MQTT_RETRY);
    }
  }
}

void procesarMensaje(const String& dato) {
  Serial.print("MQTT => ");
  Serial.println(dato);

  if (dato != lastPayload) {
    lastPayload = dato;
    mostrarTemperatura(dato);
  }
}

void mostrarTemperatura(const String& dato) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(LABEL_TEMP);
  lcd.setCursor(0, 1);
  lcd.print(dato + DEGREE_UNIT);
}

String payloadAString(byte* datos, unsigned int cantidad) {
  String r = "";
  for (unsigned int i = 0; i < cantidad; i++) {
    r += (char)datos[i];
  }
  return r;
}
