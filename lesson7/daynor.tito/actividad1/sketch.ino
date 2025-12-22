#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Pines y configuración de sensores
#define PIN_DHT 13
#define TIPO_DHT DHT22
#define PIN_SENSOR_LUZ 34
#define PIN_TRIGGER_ULTRASONICO 19
#define PIN_ECHO_ULTRASONICO 18

// Pines de indicadores
#define LED_ROJO 16
#define LED_VERDE 4
#define LED_AZUL 17
#define PIN_BUZZER 25

const int FREC_BUZZER = 1000;
const int UMBRAL_LUZ_BAJA = 300;
const float UMBRAL_TEMP_ALTA = 30.0;
const float UMBRAL_TEMP_CRITICA = 35.0;
const int UMBRAL_OBSTACULO_CM = 30;
const int UMBRAL_HUMEDAD_BAJA = 40;

DHT sensorClima(PIN_DHT, TIPO_DHT);
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Lecturas {
  float temperatura;
  float humedad;
  int nivelLuz;
  long distanciaCm;
};

struct EstadoSistema {
  bool ledRojoEncendido;
  bool ledVerdeEncendido;
  bool ledAzulEncendido;
  bool buzzerEncendido;
  String mensajeEstado;
};

void setup() {
  Serial.begin(115200);
  sensorClima.begin();
  
  configurarPines();
  configurarPantalla();
}

void loop() {
  Lecturas lecturasActuales = obtenerLecturas();
  mostrarLecturasSerial(lecturasActuales);
  
  apagarTodosIndicadores();
  
  EstadoSistema estado = analizarCondiciones(lecturasActuales);
  activarIndicadores(estado);
  
  mostrarEnLCD(lecturasActuales, estado.mensajeEstado);
  
  delay(1000);
}

void configurarPines() {
  pinMode(PIN_TRIGGER_ULTRASONICO, OUTPUT);
  pinMode(PIN_ECHO_ULTRASONICO, INPUT);
  pinMode(PIN_SENSOR_LUZ, INPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
}

void configurarPantalla() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Sistema IoT Listo");
  delay(2000);
  lcd.clear();
}

long medirDistanciaCm() {
  digitalWrite(PIN_TRIGGER_ULTRASONICO, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIGGER_ULTRASONICO, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIGGER_ULTRASONICO, LOW);
  
  long tiempoEcho = pulseIn(PIN_ECHO_ULTRASONICO, HIGH);
  return tiempoEcho * 0.034 / 2;
}

Lecturas obtenerLecturas() {
  Lecturas datos;
  datos.temperatura = sensorClima.readTemperature();
  datos.humedad = sensorClima.readHumidity();
  datos.nivelLuz = analogRead(PIN_SENSOR_LUZ);
  datos.distanciaCm = medirDistanciaCm();
  return datos;
}

void mostrarLecturasSerial(const Lecturas& datos) {
  Serial.print("Temp: ");
  Serial.print(datos.temperatura);
  Serial.print(" °C, Hum: ");
  Serial.print(datos.humedad);
  Serial.print(" %, Luz: ");
  Serial.print(datos.nivelLuz);
  Serial.print(", Distancia: ");
  Serial.print(datos.distanciaCm);
  Serial.println(" cm");
}

void apagarTodosIndicadores() {
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AZUL, LOW);
  noTone(PIN_BUZZER);
}

EstadoSistema analizarCondiciones(const Lecturas& datos) {
  EstadoSistema estado;
  estado.ledRojoEncendido = false;
  estado.ledVerdeEncendido = false;
  estado.ledAzulEncendido = false;
  estado.buzzerEncendido = false;
  estado.mensajeEstado = "Normal";

  if (datos.nivelLuz < UMBRAL_LUZ_BAJA && datos.temperatura > UMBRAL_TEMP_ALTA) {
    estado.ledVerdeEncendido = true;
    estado.ledAzulEncendido = true;
    estado.mensajeEstado = "Paso + Ventilacion";
  }

  if (datos.distanciaCm < UMBRAL_OBSTACULO_CM) {
    estado.ledRojoEncendido = true;
    estado.buzzerEncendido = true;
    estado.mensajeEstado = "Peligro: Obstruccion";
  }

  if (datos.temperatura > UMBRAL_TEMP_CRITICA && datos.humedad < UMBRAL_HUMEDAD_BAJA) {
    estado.ledRojoEncendido = true;
    estado.ledAzulEncendido = true;
    estado.buzzerEncendido = true;
    estado.mensajeEstado = "Alerta Climatica!";
  }

  return estado;
}

void activarIndicadores(const EstadoSistema& estado) {
  digitalWrite(LED_ROJO, estado.ledRojoEncendido ? HIGH : LOW);
  digitalWrite(LED_VERDE, estado.ledVerdeEncendido ? HIGH : LOW);
  digitalWrite(LED_AZUL, estado.ledAzulEncendido ? HIGH : LOW);
  
  if (estado.buzzerEncendido) {
    tone(PIN_BUZZER, FREC_BUZZER);
  }
}

void mostrarLecturasLCD(const Lecturas& datos) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(datos.temperatura, 1);
  lcd.print("C H:");
  lcd.print(datos.humedad, 0);
  lcd.print("%");
  
  lcd.setCursor(0, 1);
  lcd.print("Luz:");
  lcd.print(datos.nivelLuz);
  lcd.print(" D:");
  lcd.print(datos.distanciaCm);
  lcd.print("cm");
  delay(2000);
}

void mostrarEstadoLCD(const String& mensaje) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Estado:");
  lcd.setCursor(0, 1);
  lcd.print(mensaje);
  delay(2000);
}

void mostrarEnLCD(const Lecturas& datos, const String& mensaje) {
  mostrarLecturasLCD(datos);
  mostrarEstadoLCD(mensaje);
}
