#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

const uint8_t PIN_DHT = 4;
const uint8_t DHT_MODEL = DHT22;
DHT dhtSensor(PIN_DHT, DHT_MODEL);

const char* WIFI_NAME = "Wokwi-GUEST";
const char* WIFI_KEY = "";
const char* MQTT_HOST = "broker.hivemq.com";
const uint16_t MQTT_PORT_NUMBER = 1883;
const char* DEVICE_ID = "PublisherESP32_V2";
const char* TOPIC_NAME = "home/hall/temperature1";

const unsigned long INTERVALO_ENVIO = 3000;
const unsigned long RETARDO_WIFI = 400;
const unsigned long INTENTO_MQTT = 7000;

WiFiClient networkClient;
PubSubClient mqtt(networkClient);

void iniciarWifi();
void verificarConexionMqtt();
void transmitirDato(const char* valor);
void leerYEnviarTemperatura();
float obtenerTemperatura();
bool temperaturaValida(float valor);
void temperaturaAString(float valor, char* destino);

void setup() {
  Serial.begin(115200);
  dhtSensor.begin();
  
  iniciarWifi();
  
  mqtt.setServer(MQTT_HOST, MQTT_PORT_NUMBER);
}

void loop() {
  verificarConexionMqtt();
  mqtt.loop();

  leerYEnviarTemperatura();
  delay(INTERVALO_ENVIO);
}

void iniciarWifi() {
  WiFi.begin(WIFI_NAME, WIFI_KEY);
  Serial.print("Conectando a WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(RETARDO_WIFI);
  }

  Serial.println("\nWiFi OK");
}

void verificarConexionMqtt() {
  while (!mqtt.connected()) {
    Serial.print("Intentando conectar al broker MQTT... ");

    if (mqtt.connect(DEVICE_ID)) {
      Serial.println("Conectado");
    } else {
      Serial.print("Error, estado=");
      Serial.println(mqtt.state());
      delay(INTENTO_MQTT);
    }
  }
}

void leerYEnviarTemperatura() {
  float tempValue = obtenerTemperatura();

  if (!temperaturaValida(tempValue)) {
    Serial.println("No se pudo obtener dato del DHT22");
    return;
  }

  char bufferTemp[10];
  temperaturaAString(tempValue, bufferTemp);

  transmitirDato(bufferTemp);
}

float obtenerTemperatura() {
  return dhtSensor.readTemperature();
}

bool temperaturaValida(float valor) {
  return !isnan(valor);
}

void temperaturaAString(float valor, char* destino) {
  dtostrf(valor, 4, 2, destino);
}

void transmitirDato(const char* valor) {
  mqtt.publish(TOPIC_NAME, valor);
  Serial.print("Enviado -> ");
  Serial.println(valor);
}
