/* ModBio browser integration. Based on your tested motor sketch.
   Same pins and M1/STOP/STATUS commands. PING at least once per 3 seconds
   is required to keep running. USB loss/browser sleep stops motor output.
   Stopping the output does not mechanically brake a coasting impeller.
   Original sketch in Downloads is unchanged. */
/*
  BioreactorMotorEncoder.ino
  One standalone Arduino sketch: motor PWM + an encoder for each motor.

  Assumptions:
  - Arduino Uno/Nano (ATmega328P); only D2 and D3 are external interrupt pins.
  - Each motor uses an H-bridge with two direction inputs. Its ENABLE input,
    if present, must already be enabled. For an L298N, keep ENA/ENB jumpered.
  - Motor #1 uses controller inputs D8 and D9 (D9 must support PWM).
  - Encoder is a two-channel quadrature encoder (A and B).

  IMPORTANT: Set COUNTS_PER_OUTPUT_REV to your actual encoder + gearbox value.
  The example 600.0f is NOT a universal encoder specification.
  Because this code counts BOTH edges of encoder A, counts per output
  revolution = A-channel cycles per motor-shaft revolution * 2 * gear ratio.

  Serial Monitor: 115200 baud, Newline or Both NL & CR
    M1 150   -> run motor 1 with PWM of 150 (out of 255)
    M2 150   -> run motor 2 (only if MOTOR_COUNT is set to 2)
    M1 0     -> stop motor 1
    STOP     -> stop all motors
    ZERO     -> reset rotation counters
    STATUS   -> print counts, revolutions, measured RPM

  Motors start stopped for safety. Position and RPM are measured from the
  encoder; PWM does not guarantee an exact RPM (no closed-loop control here).
*/

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

const uint8_t MOTOR_COUNT = 1;  // Change to 2 after wiring the second motor.
const unsigned long REPORT_INTERVAL_MS = 1000UL;
const unsigned long LINK_TIMEOUT_MS = 3000UL;
// Set true only after checking encoder counts against actual shaft revolutions.
const bool ENCODER_CALIBRATED = false;
unsigned long lastLinkMs = 0;

void printIdentity() {
  Serial.print(F("MODBIO/1 CALIBRATED="));
  Serial.println(ENCODER_CALIBRATED ? 1 : 0);
}

struct MotorConfig {
  uint8_t in1;          // Held HIGH when running forward
  uint8_t in2Pwm;       // PWM-capable input (inverted PWM)
  uint8_t encoderA;     // External interrupt pin
  uint8_t encoderB;     // Any digital input
  float countsPerOutputRev;
};

//                         IN1 IN2 EncA EncB  Example CPR (CHANGE to yours)
const MotorConfig motors[2] = {
  {8,  9,  2,  4,  600.0f},  // Motor 1: original pins 8 and 9
  {7, 10,  3,  5,  600.0f}   // Motor 2: optional example wiring
};

volatile long signedCounts[2] = {0, 0};
volatile unsigned long totalEdges[2] = {0, 0};
long lastCounts[2] = {0, 0};
float measuredRpm[2] = {0.0f, 0.0f};
uint8_t requestedPwm[2] = {0, 0};
unsigned long lastReportMs = 0;

void encoder1ISR() {
  bool a = digitalRead(motors[0].encoderA);
  bool b = digitalRead(motors[0].encoderB);
  signedCounts[0] += (a == b) ? 1 : -1;
  totalEdges[0]++;
}

void encoder2ISR() {
  bool a = digitalRead(motors[1].encoderA);
  bool b = digitalRead(motors[1].encoderB);
  signedCounts[1] += (a == b) ? 1 : -1;
  totalEdges[1]++;
}

void setMotorSpeed(uint8_t index, int pwm) {
  if (index >= MOTOR_COUNT) return;
  pwm = constrain(pwm, 0, 255);
  requestedPwm[index] = (uint8_t)pwm;

  if (pwm == 0) {
    // Both controller inputs LOW: usually coast/stop on an H-bridge.
    digitalWrite(motors[index].in1, LOW);
    digitalWrite(motors[index].in2Pwm, LOW);
  } else {
    // Forward at full speed: IN1=HIGH, IN2=LOW.
    // For lower speed, alternate IN2 between HIGH (brake) and LOW (drive).
    digitalWrite(motors[index].in1, HIGH);
    analogWrite(motors[index].in2Pwm, 255 - pwm);
  }
}

void stopAllMotors() {
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) setMotorSpeed(i, 0);
}

void zeroEncoders() {
  noInterrupts();
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    signedCounts[i] = 0;
    totalEdges[i] = 0;
    lastCounts[i] = 0;
    measuredRpm[i] = 0.0f;
  }
  interrupts();
  lastReportMs = millis();
}

void printStatus(unsigned long elapsedMs) {
  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    long counts;
    unsigned long edges;
    noInterrupts();
    counts = signedCounts[i];
    edges = totalEdges[i];
    interrupts();

    if (elapsedMs > 0) {
      long delta = counts - lastCounts[i];
      if (motors[i].countsPerOutputRev > 0.0f) {
        measuredRpm[i] = (delta * 60000.0f) /
                         (motors[i].countsPerOutputRev * elapsedMs);
      }
      lastCounts[i] = counts;
    }

    Serial.print(F("Motor "));
    Serial.print(i + 1);
    Serial.print(F(" | PWM="));
    Serial.print(requestedPwm[i]);
    Serial.print(F(" | signed counts="));
    Serial.print(counts);
    Serial.print(F(" | total edges="));
    Serial.print(edges);

    if (motors[i].countsPerOutputRev > 0.0f) {
      Serial.print(F(" | total rotations="));
      Serial.print(edges / motors[i].countsPerOutputRev, 3);
      Serial.print(F(" | net rotations="));
      Serial.print(counts / motors[i].countsPerOutputRev, 3);
      Serial.print(F(" | signed RPM="));
      Serial.print(measuredRpm[i], 1);
    } else {
      Serial.print(F(" | set countsPerOutputRev to calculate rev/RPM"));
    }
    Serial.println();
  }
}

void handleCommand(char *line) {
  if (strcmp(line, "HELLO") == 0) { printIdentity(); return; }
  if (strcmp(line, "PING") == 0) { lastLinkMs = millis(); return; }
  if (strcmp(line, "STOP") == 0) {
    stopAllMotors();
    Serial.println(F("All motors stopped."));
    return;
  }
  if (strcmp(line, "ZERO") == 0) {
    zeroEncoders();
    Serial.println(F("Encoder counters reset."));
    return;
  }
  if (strcmp(line, "STATUS") == 0) {
    printStatus(0);  // Display latest RPM measurement (not recalculate).
    return;
  }

  int motorNumber = 0;
  int pwm = 0;
  char extra;
  if (sscanf(line, "M%d %d %c", &motorNumber, &pwm, &extra) == 2 &&
      motorNumber >= 1 && motorNumber <= MOTOR_COUNT &&
      pwm >= 0 && pwm <= 255) {
    lastLinkMs = millis();
    setMotorSpeed((uint8_t)(motorNumber - 1), pwm);
    Serial.print(F("Motor "));
    Serial.print(motorNumber);
    Serial.print(F(" set to PWM "));
    Serial.println(pwm);
  } else {
    Serial.println(F("Commands: M1 150, M1 0, STOP, ZERO, STATUS"));
    if (MOTOR_COUNT == 2) Serial.println(F("Also: M2 150, M2 0"));
  }
}

void readSerialCommands() {
  static char line[32];
  static uint8_t length = 0;
  static bool discard = false;
  uint8_t budget = 32;
  while (Serial.available() > 0 && budget--) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (!discard && length > 0) {
        line[length] = '\0';
        handleCommand(line);
      }
      length = 0;
      discard = false;
    } else if (!discard && length < sizeof(line) - 1) {
      line[length++] = c;
    } else {
      discard = true; // Reject entire overlong command, including its tail.
      length = 0;
    }
  }
}

void setup() {
  Serial.begin(115200);
  lastLinkMs = millis();

  for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
    pinMode(motors[i].in1, OUTPUT);
    pinMode(motors[i].in2Pwm, OUTPUT);
    pinMode(motors[i].encoderA, INPUT_PULLUP);
    pinMode(motors[i].encoderB, INPUT_PULLUP);
    setMotorSpeed(i, 0);
  }

  attachInterrupt(digitalPinToInterrupt(motors[0].encoderA), encoder1ISR, CHANGE);
  if (MOTOR_COUNT == 2) {
    attachInterrupt(digitalPinToInterrupt(motors[1].encoderA), encoder2ISR, CHANGE);
  }

  lastReportMs = millis();
  printIdentity();
  Serial.println(F("Bioreactor motor and encoder controller ready."));
  Serial.println(F("Set correct countsPerOutputRev before trusting revolutions/RPM!"));
  Serial.println(F("Type M1 150 to start motor 1; STOP to stop."));
}

void loop() {
  readSerialCommands();
  unsigned long now = millis();
  if (now - lastLinkMs >= LINK_TIMEOUT_MS) {
    bool wasRunning = false;
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) wasRunning |= requestedPwm[i] > 0;
    stopAllMotors();
    if (wasRunning) Serial.println(F("FAULT link timeout; motor stopped. Send a new motor command to restart."));
  }
  unsigned long elapsed = now - lastReportMs;
  if (elapsed >= REPORT_INTERVAL_MS) {
    printStatus(elapsed);
    lastReportMs = now;
  }
}
