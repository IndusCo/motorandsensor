// FlexAssist_FinalProject.ino: This file contains the 'main' function. Program execution begins and ends there.
// Ahsan Tariq
// Professor Matthew Prater
// RBT173 - UAT
// 8/24/2025

// Two DC motors through L293D represent hip and knee joints
// Potentiometer sets base speed
// Ultrasonic sensor enforces proximity safety
// No Serial commands are used

// ---------------- Direction codes ----------------
const uint8_t DIR_STOP = 0;
const uint8_t DIR_FWD  = 1;
const uint8_t DIR_REV  = 2;

// ---------------- Pin Definitions ----------------
const int ENA = 5;   // L293D Enable 1 2  to Arduino D5 PWM
const int IN1 = 8;   // L293D IN1 to Arduino D8
const int IN2 = 7;   // L293D IN2 to Arduino D7

const int ENB = 6;   // L293D Enable 3 4  to Arduino D6 PWM
const int IN3 = 4;   // L293D IN3 to Arduino D4
const int IN4 = 3;   // L293D IN4 to Arduino D3

const int POT_PIN  = A0;   // Potentiometer wiper
const int TRIG_PIN = 12;   // Ultrasonic trigger
const int ECHO_PIN = 11;   // Ultrasonic echo

const int LED_RED    = 2;   // STOP
const int LED_YELLOW = 9;   // CAUTION
const int LED_GREEN  = 13;  // CLEAR

// ---------------- Safety Thresholds ----------------
const int STOP_CM    = 20;   // Stop below this distance
const int CAUTION_CM = 60;   // Caution up to this distance
const int MAX_CM     = 150;  // Clamp readings above this

// ---------------- Demo Sequence ----------------
const unsigned long PHASE_MS = 2000;
int phase = 0;
unsigned long lastPhase = 0;

// ---------------- Helpers ----------------
void driveMotorA(uint8_t dir, uint8_t pwm) {
  analogWrite(ENA, pwm);
  if (dir == DIR_FWD)      { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  }
  else if (dir == DIR_REV) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); }
  else                     { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);  } // coast
}

void driveMotorB(uint8_t dir, uint8_t pwm) {
  analogWrite(ENB, pwm);
  if (dir == DIR_FWD)      { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  }
  else if (dir == DIR_REV) { digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
  else                     { digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);  } // coast
}

long readDistanceCm() {
  // trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // echo with timeout around four meters round trip
  unsigned long dur = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (dur == 0) return MAX_CM;               // treat as far if no echo
  long cm = (long)(dur * 0.034 / 2.0);       // speed of sound in cm per microsecond
  if (cm < 1) cm = 1;
  if (cm > MAX_CM) cm = MAX_CM;
  return cm;
}

void setIndicators(int cm) {
  bool stop    = (cm <= STOP_CM);
  bool caution = (cm > STOP_CM && cm <= CAUTION_CM);
  bool clear   = (cm > CAUTION_CM);

  digitalWrite(LED_RED,    stop    ? HIGH : LOW);
  digitalWrite(LED_YELLOW, caution ? HIGH : LOW);
  digitalWrite(LED_GREEN,  clear   ? HIGH : LOW);
}

// ---------------- Setup and Loop ----------------
void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  // start coasting
  driveMotorA(DIR_STOP, 0);
  driveMotorB(DIR_STOP, 0);
  lastPhase = millis();
}

void loop() {
  // read inputs
  int potRaw = analogRead(POT_PIN);             // 0 to 1023
  int basePwm = map(potRaw, 0, 1023, 0, 255);   // desired speed
  long cm = readDistanceCm();

  // safety state
  int pwm = basePwm;
  uint8_t hipDir  = DIR_FWD;
  uint8_t kneeDir = DIR_FWD;

  if (cm <= STOP_CM) {
    pwm = 0;                     // hold
  } else if (cm <= CAUTION_CM) {
    if (pwm > 120) pwm = 120;    // cap speed in caution
  }

  // demo phase logic to prove control
  unsigned long now = millis();
  if (now - lastPhase >= PHASE_MS) {
    phase = (phase + 1) % 4;
    lastPhase = now;
  }

  switch (phase) {
    case 0: hipDir = DIR_FWD;  kneeDir = DIR_STOP; break;
    case 1: hipDir = DIR_STOP; kneeDir = DIR_FWD;  break;
    case 2: hipDir = DIR_FWD;  kneeDir = DIR_FWD;  break;
    case 3: hipDir = DIR_REV;  kneeDir = DIR_REV;  break;
  }

  // outputs
  setIndicators((int)cm);
  driveMotorA(hipDir, pwm);
  driveMotorB(kneeDir, pwm);

  delay(20);
}
