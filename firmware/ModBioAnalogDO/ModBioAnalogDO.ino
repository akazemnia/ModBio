/* First electrical signal test for the three-wire Gravity analog DO board
   shown in your photo (Dissolved Oxygen Sensor V1.0).
   Board + -> UNO 5V, board - -> GND, board A -> A0.
   NOT for the SEN0680 RS485 probe or DFR0845 adapter.
   Serial Monitor: 115200 baud. No additional libraries required.
   This prints raw ADC counts and nominal millivolts, NOT oxygen concentration.
   A floating/disconnected analog input can also produce numbers.
   Disconnect actuator power: this replaces the running motor sketch.
   Reference: https://wiki.dfrobot.com/sen0237-a
*/
#include <Arduino.h>

const uint8_t DO_SIGNAL_PIN = A0;
const float NOMINAL_REFERENCE_MV = 5000.0f; // Assumed, not measured/calibrated.
unsigned long lastSampleMs = 0;
uint32_t sum = 0;
uint8_t samples = 0;
uint16_t lowest = 1023, highest = 0;

void setup() {
  Serial.begin(115200);
  analogReference(DEFAULT);
  pinMode(DO_SIGNAL_PIN, INPUT);
  Serial.println(F("Analog DO signal test on A0. No oxygen calibration yet."));
  Serial.println(F("Numbers alone do not confirm probe connection or accuracy."));
}

void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs < 100UL) return;
  lastSampleMs = now;
  uint16_t raw = analogRead(DO_SIGNAL_PIN);
  sum += raw;
  if (raw < lowest) lowest = raw;
  if (raw > highest) highest = raw;
  if (++samples < 10) return;

  float average = sum / 10.0f;
  Serial.print(F("ADC=")); Serial.print(average, 1);
  Serial.print(F(" | approx_mV=")); Serial.print(average * NOMINAL_REFERENCE_MV / 1024.0f, 1);
  Serial.print(F(" | min=")); Serial.print(lowest);
  Serial.print(F(" | max=")); Serial.print(highest);
  Serial.println(F(" | DO=NOT_CALIBRATED"));
  sum = 0; samples = 0; lowest = 1023; highest = 0;
}
