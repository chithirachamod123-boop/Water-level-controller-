#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pins
const int trigPin = 2;
const int echoPin = 3;
const int modeButton = 11;
const int pushButton = 10;
const int relayPin = 13;
const int redPin = 12;
const int greenPin = 9;
const int bluePin = 8;

// Variables
long duration, distance;
float percentage;
bool pump = 0;
bool prevMode = false;
bool blueBlinking = false;
unsigned long blinkStart = 0;
bool buttonState = 0;
bool emergencyStop = false;

// Tank calibration
const long emptyLevel = 22;  // 0% level (slightly above 24cm bottom)
const long fullLevel = 5;    // 100% level

void setup() {

  lcd.init();
  lcd.backlight();

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(modeButton, INPUT_PULLUP);
  pinMode(pushButton, INPUT_PULLUP);
  pinMode(relayPin, OUTPUT);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  digitalWrite(relayPin, HIGH); // Pump OFF initially
}

void loop() {

  // -------- Measure water level --------
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);  // Correct ultrasonic pulse
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 30000);
  distance = microsecondsToCm(duration);

  // Clamp distance
  if (distance < fullLevel) distance = fullLevel;
  if (distance > emptyLevel) distance = emptyLevel;

  // Calculate percentage
  percentage = ((float)(emptyLevel - distance) * 100.0) / (emptyLevel - fullLevel);
  if (percentage > 100.0) percentage = 100.0;
  if (percentage < 0.0) percentage = 0.0;

  // -------- Mode detection --------
  bool currentMode = digitalRead(modeButton); // HIGH = AUTO

  // -------- Blue LED blink on mode change --------
  if (currentMode != prevMode) {
    digitalWrite(bluePin, HIGH);
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, LOW);
    blinkStart = millis();
    blueBlinking = true;

    // Stop pump when switching AUTO -> MANUAL
    if (!currentMode && prevMode) {
      pump = 0;
    }
  }

  if (blueBlinking && millis() - blinkStart >= 1000) {
    digitalWrite(bluePin, LOW);
    blueBlinking = false;
  }

  // -------- Pump control --------
  if (currentMode) { // AUTO MODE

    // Toggle emergency
    if (!digitalRead(pushButton) && !buttonState) {
      buttonState = 1;
      emergencyStop = !emergencyStop;
    }

    if (digitalRead(pushButton)) buttonState = 0;

    if (emergencyStop) {
      pump = 0;
    }
    else {
      if (percentage < 100.0) pump = 1;
      else pump = 0;
    }
  }
  else { // MANUAL MODE

    if (!digitalRead(pushButton) && !buttonState) {
      buttonState = 1;
      pump = !pump;
    }

    if (digitalRead(pushButton)) buttonState = 0;
  }

  // -------- Relay control (active LOW) --------
  digitalWrite(relayPin, pump ? LOW : HIGH);

  // -------- LED control --------
  if (!blueBlinking) {
    if (pump) {
      digitalWrite(greenPin, HIGH);
      digitalWrite(redPin, LOW);
    }
    else {
      digitalWrite(greenPin, LOW);
      digitalWrite(redPin, HIGH);
    }
  }

  // -------- LCD DISPLAY --------
  lcd.setCursor(0, 0);
  lcd.print("LEVEL:");
  lcd.setCursor(7, 0);
  lcd.print((int)percentage);
  lcd.print("% ");

  lcd.setCursor(0, 1);
  lcd.print("PUMP:");

  lcd.setCursor(5, 1);
  if (currentMode && emergencyStop) {
    lcd.print("EMG ");
  }
  else {
    lcd.print(pump ? "ON " : "OFF ");
  }

  lcd.setCursor(9, 1);
  lcd.print(currentMode ? "AUTO  " : "MANUAL");

  prevMode = currentMode;

  delay(300);
}

// -------- Convert microseconds to cm --------
long microsecondsToCm(long microseconds) {
  return microseconds / 29 / 2;
}
