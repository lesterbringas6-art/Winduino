#include <Servo.h>

// ====== Servos ======
Servo servo1;  
Servo servo2;  

// Pins
const int trigPin   = 7;   // Ultrasonic TRIG
const int echoPin   = 6;   // Ultrasonic ECHO
const int rainPin   = A0;  // Rain sensor (analog)
const int ldrPin    = A1;  // LDR analog input
const int buzzerPin = 5;   // Buzzer
const int ledPin    = 4;   // Red LED

// Positions
const int OPEN_POS  = 90;
const int CLOSE_POS = 0;

// Thresholds
const int RAIN_WET_LEVEL = 500;  // lower = wetter
const int DAY_LEVEL      = 420;  // sunrise
const int NIGHT_LEVEL    = 320;  // sunset

// State
int  currentPos   = OPEN_POS; // track servo angle
bool isOpen       = true;     
bool isNightState = false;    

// --- Smoothing helper ---
int smoothRead(int pin, int samples = 5) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / samples;
}

void setup() {
  servo1.attach(9);
  servo2.attach(8);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(rainPin, INPUT);
  pinMode(ldrPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  Serial.begin(9600);

  // Start open
  servo1.write(OPEN_POS);
  servo2.write(90 - OPEN_POS);
  digitalWrite(ledPin, LOW);
  noTone(buzzerPin);
}

// --- Light detection with hysteresis ---
bool updateNightState(int ldrValue) {
  if (!isNightState && ldrValue <= NIGHT_LEVEL) {
    isNightState = true;   // sunset
  } else if (isNightState && ldrValue >= DAY_LEVEL) {
    isNightState = false;  // sunrise
  }
  return isNightState;
}

void loop() {
  // Read sensors
  int rainValue = smoothRead(rainPin);
  int ldrValue  = smoothRead(ldrPin);

  bool nightNow = updateNightState(ldrValue);
  bool isRaining = (rainValue < RAIN_WET_LEVEL);

  // Debug
  Serial.print("Rain: "); Serial.print(rainValue);
  Serial.print("  LDR: "); Serial.print(ldrValue);
  Serial.print("  Light: "); Serial.print(isNightState ? "NIGHT" : "DAY");
  Serial.print("  Raining: "); Serial.println(isRaining ? "YES" : "NO");

  // ====== PRIORITY DECISION ======
  if (isRaining) {
    // 🔴 Rain overrides everything → CLOSE even if daytime
    if (isOpen || currentPos > CLOSE_POS) {
      closeWindow();
      Serial.println("Action: CLOSED due to RAIN");
    }
  } 
  else if (nightNow) {
    // 🌙 No rain, but night → CLOSE
    if (isOpen || currentPos > CLOSE_POS) {
      closeWindow();
      Serial.println("Action: CLOSED due to NIGHT");
    }
  } 
  else {
    // ☀️ No rain & day → OPEN
    if (!isOpen) {
      openWindow();
      Serial.println("Action: OPENED due to DAY");
    }
  }

  delay(150);
}

// ====== Motion functions ======
void openWindow() {
  noTone(buzzerPin);
  digitalWrite(ledPin, LOW);

  for (int pos = currentPos; pos <= OPEN_POS; pos++) {
    servo1.write(pos);
    servo2.write(90 - pos);
    delay(15);
    currentPos = pos;
  }
  isOpen = true;
  noTone(buzzerPin);
  digitalWrite(ledPin, LOW);
}

void closeWindow() {
  for (int pos = currentPos; pos >= CLOSE_POS; pos--) {
    int distance = getDistance();

    if (distance < 20) {
      Serial.println("⚠️ Obstacle detected! Pausing close (buzzer + LED).");
      tone(buzzerPin, 1000);
      digitalWrite(ledPin, HIGH);
      currentPos = pos;
      return; // stop, retry next loop
    }

    noTone(buzzerPin);
    digitalWrite(ledPin, LOW);

    servo1.write(pos);
    servo2.write(90 - pos);
    delay(15);
    currentPos = pos;
  }

  isOpen = false;
  noTone(buzzerPin);
  digitalWrite(ledPin, LOW);
}

// ====== Ultrasonic ======
int getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000UL);
  if (duration == 0) return 999; 
  return duration * 0.034 / 2; 
}
