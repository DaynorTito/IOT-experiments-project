#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

#define PIN_LED_RED   18
#define PIN_LED_BLUE  19
#define PIN_BUZZER    21

#define PIN_SDA 22
#define PIN_SCL 23
LiquidCrystal_I2C lcdDisplay(0x27, 16, 2);

const char* FLASK_ENDPOINT = "http://traceless-unincisively-hilario.ngrok-free.dev/data";

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lcdDisplay.setCursor(0, 0);
  lcdDisplay.print("Conectando WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
  lcdDisplay.clear();
  lcdDisplay.setCursor(0, 0);
  lcdDisplay.print("WiFi OK!");
  delay(1000);
  lcdDisplay.clear();
}

void initializeHardware() {
  Wire.begin(PIN_SDA, PIN_SCL);
  lcdDisplay.init();
  lcdDisplay.backlight();

  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
}

float parseTemperature(JsonArray dataArray) {
  float tempValue = NAN;
  for (JsonObject entry : dataArray) {
    if (entry.containsKey("temperature")) {
      if (entry["temperature"].is<String>()) {
        tempValue = entry["temperature"].as<String>().toFloat();
      } else if (entry["temperature"].is<float>()) {
        tempValue = entry["temperature"].as<float>();
      }
      break;
    }
  }
  return tempValue;
}

void updateLCDAndActuators(float temperature) {
  lcdDisplay.clear();
  lcdDisplay.setCursor(0, 0);
  lcdDisplay.print("Temp: ");
  lcdDisplay.print(temperature, 1);
  lcdDisplay.print(" C");

  if (temperature > 30.0) {
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_BLUE, LOW);
    tone(PIN_BUZZER, 2000);
    lcdDisplay.setCursor(0, 1);
    lcdDisplay.print("ALTA TEMP!");
    Serial.println("Temperatura ALTA: " + String(temperature));
  } else if (temperature < 30.0) {
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_BLUE, HIGH);
    tone(PIN_BUZZER, 2000);
    lcdDisplay.setCursor(0, 1);
    lcdDisplay.print("BAJA TEMP!");
    Serial.println("Temperatura BAJA: " + String(temperature));
  } else {
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_BLUE, LOW);
    noTone(PIN_BUZZER);
    lcdDisplay.setCursor(0, 1);
    lcdDisplay.print("Temp NORMAL");
    Serial.println("Temperatura NORMAL: " + String(temperature));
  }
}

void setup() {
  Serial.begin(115200);
  initializeHardware();
  connectWiFi();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient httpClient;
    httpClient.begin(FLASK_ENDPOINT);
    int httpCode = httpClient.GET();

    if (httpCode == 200) {
      String responsePayload = httpClient.getString();
      Serial.println("Respuesta recibida:");
      Serial.println(responsePayload);

      DynamicJsonDocument jsonDoc(8192);
      DeserializationError error = deserializeJson(jsonDoc, responsePayload);

      if (!error) {
        JsonArray dataArray = jsonDoc["data"].as<JsonArray>();
        float temperature = parseTemperature(dataArray);

        if (!isnan(temperature)) {
          updateLCDAndActuators(temperature);
        } else {
          Serial.println("No se pudo obtener temperatura");
          lcdDisplay.clear();
          lcdDisplay.setCursor(0, 0);
          lcdDisplay.print("Sin datos temp");
        }
      } else {
        Serial.println("Error parseando JSON: " + String(error.c_str()));
        lcdDisplay.clear();
        lcdDisplay.setCursor(0, 0);
        lcdDisplay.print("Error JSON");
      }

    } else {
      Serial.println("Error HTTP: " + String(httpCode));
      lcdDisplay.clear();
      lcdDisplay.setCursor(0, 0);
      lcdDisplay.print("Error HTTP:");
      lcdDisplay.setCursor(0, 1);
      lcdDisplay.print(httpCode);
    }

    httpClient.end();
  } else {
    Serial.println("WiFi desconectado");
    lcdDisplay.clear();
    lcdDisplay.setCursor(0, 0);
    lcdDisplay.print("WiFi OFF");
  }

  delay(10000); // Esperar 10 segundos
}
