#include <Keypad.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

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

const String SECRET_CODE = "123456";
String typedCode = "";
unsigned long lastPress = 0;
unsigned long stateClock = 0;
unsigned long typingStart = 0;
bool typingActive = false;

enum ModeState {
  MODE_IDLE,
  MODE_CHECK,
  MODE_OPEN,
  MODE_BLOCK,
  MODE_FAULT
};

ModeState mode = MODE_IDLE;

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

void setup() {
  Serial.begin(115200);
  delay(800);

  Serial.println("=== BOOTING SECURITY PANEL ===");

  Wire.begin(SDA_PIN, SCL_PIN);
  i2cSearch();

  bootSystem();

  Serial.println("System Ready.");
}

void loop() {
  switch (mode) {
    case MODE_IDLE:     readInput(); break;
    case MODE_CHECK:    checkCode(); break;
    case MODE_OPEN:     allowAccess(); break;
    case MODE_BLOCK:    rejectAccess(); break;
    case MODE_FAULT:    fatalError(); break;
  }

  typingTimeout();
}

void i2cSearch() {
  byte err, addr;
  int count = 0;

  Serial.println("I2C Scan...");

  for (addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    err = Wire.endTransmission();
    if (err == 0) {
      Serial.print("Device found: 0x");
      Serial.println(addr, HEX);
      count++;
    }
  }

  if (count == 0) Serial.println("No I2C devices.");
}

void bootSystem() {
  screen.init();
  screen.backlight();
  screen.clear();
  screen.print("Initializing...");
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
    Serial.println("System recovery...");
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

  Serial.print("Pressed: ");
  Serial.println(k);

  if (k == '#') {
    if (typedCode.length() == PIN_SIZE) {
      mode = MODE_CHECK;
      lcdMessage("Checking...", "Wait");
    } else {
      lcdMessage("Length Error!", "6 digits req");
      delay(1200);
      lcdMessage("Enter Code:", ">");
      drawMask();
    }
    return;
  }

  if (k == '*') {
    if (typedCode.length() > 0) {
      typedCode.remove(typedCode.length() - 1);
      lcdMessage("Enter Code:", ">");
      drawMask();
    }
    return;
  }

  if (k == 'A') {
    typedCode = "";
    typingActive = false;
    lcdMessage("Cleared", "Enter Code:");
    delay(800);
    lcdMessage("Enter Code:", ">");
    return;
  }

  if (digitAllowed(k) && typedCode.length() < PIN_SIZE) {
    typedCode += k;
    lcdMessage("Enter Code:", ">");
    drawMask();
  } else if (typedCode.length() >= PIN_SIZE) {
    lcdMessage("Max digits!", "Press #");
    delay(800);
    lcdMessage("Enter Code:", ">");
    drawMask();
  }
}

void compareCode() {
  Serial.print("Code typed: ");
  Serial.println(typedCode);

  if (typedCode.length() != PIN_SIZE) {
    mode = MODE_FAULT;
    lcdMessage("Error", "Size mismatch");
    stateClock = millis();
    return;
  }

  if (typedCode == SECRET_CODE) {
    lcdMessage("Access OK", "Welcome");
    moveServo(180);
    ledStatus(true, false);
    mode = MODE_OPEN;
  } else {
    lcdMessage("Access Denied", "Wrong PIN");
    ledStatus(false, true);
    moveServo(0);
    mode = MODE_BLOCK;
  }

  stateClock = millis();
}

void restart() {
  typedCode = "";
  typingActive = false;
  moveServo(0);
  ledStatus(false, false);
  mode = MODE_IDLE;
  lcdMessage("Enter Code:", ">");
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
    lcdMessage("Timeout", "Try again");
    delay(1500);
    restart();
  }
}
