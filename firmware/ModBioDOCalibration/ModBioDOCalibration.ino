/* SEN0237-A analog DO calibration and standalone measurement, Arduino UNO R3.
   Signal board + -> 5V, - -> GND, A -> A0; probe -> board BNC.
   Serial Monitor: 115200 baud, Newline. HELP lists commands.
   Prepare the probe with the specified electrolyte BEFORE calibration.
   Disconnect motor/heater/pump power before uploading this standalone sketch.
   No dashboard protocol or actuator control. EEPROM bytes 256 onward reserved.
   References:
   https://wiki.dfrobot.com/sen0237-a/docs/22521
   https://wiki.dfrobot.com/sen0237-a/docs/20892
*/
#include <Arduino.h>
#include <EEPROM.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

const uint8_t DO_PIN = A0;
const float VREF_MV = 5000.0f; // Nominal UNO ADC reference, NOT measured.
const int EEPROM_ADDRESS = 256; // Separate from this project's pH calibration.
const uint32_t CAL_MAGIC = 0x444F4331UL;
const uint8_t WINDOW = 100; // 10 seconds, one ADC sample every 100 ms.
const uint16_t MAX_SPREAD = 3; // Project sanity check, not an accuracy guarantee.
const unsigned long SETTLE_MS = 90000UL;

struct Calibration {
  uint32_t magic;
  float temperature[2];
  float voltage[2];
  float reference;
  uint8_t points;
  uint16_t checksum;
};
Calibration saved = {}, pending = {};
bool calibrating = false;
uint8_t wanted = 0;
float waterTemperature = NAN; // Must be entered again after every reset.
uint16_t readings[WINDOW] = {};
uint8_t used = 0, cursor = 0;
unsigned long lastSample = 0, lastReport = 0, settleStarted = 0;
char command[48];
uint8_t commandLength = 0;
bool overflow = false;

// DFRobot freshwater saturation data, micrograms/L, integer temperatures 0..40 C.
const uint16_t SATURATION[41] = {
  14460,14220,13820,13440,13090,12740,12420,12110,11810,11530,
  11260,11010,10770,10530,10300,10080,9860,9660,9460,9270,
  9080,8900,8730,8570,8410,8250,8110,7960,7820,7690,
  7560,7430,7300,7180,7070,6950,6840,6730,6630,6530,6410
};

bool validTemperature(float t) { return isfinite(t) && t >= 0 && t <= 40; }
uint16_t checksum(const Calibration &c) {
  const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&c);
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < offsetof(Calibration, checksum); ++i) {
    crc ^= bytes[i];
    for (uint8_t b = 0; b < 8; ++b)
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}
bool validPoints(const Calibration &c) {
  if (c.points != 1 && c.points != 2) return false;
  for (uint8_t i = 0; i < c.points; ++i)
    if (!validTemperature(c.temperature[i]) || !isfinite(c.voltage[i]) ||
        c.voltage[i] < 100 || c.voltage[i] > 3000) return false;
  if (c.points == 2) {
    const float dt = c.temperature[1] - c.temperature[0];
    const float dv = c.voltage[1] - c.voltage[0];
    // Require meaningful separation and voltage increasing with temperature.
    if (fabs(dt) < 5 || dv * dt <= 0) return false;
  }
  return true;
}
bool validSaved() {
  return saved.magic == CAL_MAGIC && saved.reference == VREF_MV &&
         saved.checksum == checksum(saved) && validPoints(saved);
}
void resetWindow() { used = 0; cursor = 0; settleStarted = millis(); }
float meanCounts(uint16_t &spread) {
  if (!used) { spread = 0; return NAN; }
  uint32_t sum = 0;
  uint16_t lo = 1023, hi = 0;
  for (uint8_t i = 0; i < used; ++i) {
    uint16_t r = readings[i]; sum += r;
    if (r < lo) lo = r;
    if (r > hi) hi = r;
  }
  spread = hi - lo;
  return float(sum) / used;
}
float saturationMgL(float t) {
  uint8_t i = uint8_t(t);
  if (i == 40) return SATURATION[40] / 1000.0f;
  return (SATURATION[i] + (SATURATION[i+1] - float(SATURATION[i])) * (t-i)) / 1000.0f;
}
float saturationVoltage(float t) {
  if (saved.points == 1)
    return saved.voltage[0] + 35.0f * (t - saved.temperature[0]);
  return saved.voltage[0] + (t-saved.temperature[0]) *
         (saved.voltage[1]-saved.voltage[0]) /
         (saved.temperature[1]-saved.temperature[0]);
}
bool temperatureCovered(float t) {
  // Single point is restricted to near its calibration temperature.
  if (saved.points == 1) return fabs(t-saved.temperature[0]) <= 1.0f;
  float a = saved.temperature[0], b = saved.temperature[1];
  return t >= fmin(a,b) && t <= fmax(a,b); // No extrapolation.
}
void help() {
  Serial.println(F("SEN0237-A on A0. Prepare electrolyte and saturated water first."));
  Serial.println(F("BEGIN1: new single-point calibration; BEGIN2: two temperatures."));
  Serial.println(F("Wait >=90 s AND for stable readings in each calibration sample."));
  Serial.println(F("CAL 25.0: capture at YOUR thermometer temperature, 0..40 C."));
  Serial.println(F("Two points: >=5 C apart; wait again after changing sample."));
  Serial.println(F("SAVE: save completed points. CANCEL: keep previous calibration."));
  Serial.println(F("TEMP 25.0: enter CURRENT sample temperature before measuring."));
  Serial.println(F("STATUS: show saved/pending points. CLEAR: erase this DO calibration."));
  Serial.println(F("HELP: this list. Use Newline; temperatures above are examples."));
}
void printCalibration(const Calibration &c) {
  for (uint8_t i=0; i<c.points && i<2; ++i) {
    Serial.print(F("Point ")); Serial.print(int(i+1));
    Serial.print(F(": temperature_C=")); Serial.print(c.temperature[i],2);
    Serial.print(F(" approx_mV=")); Serial.println(c.voltage[i]);
  }
}
bool number(const char *s, float &value) {
  char *end;
  value = strtod(s, &end);
  if (end == s || !isfinite(value)) return false;
  while (*end == ' ' || *end == '\t') ++end;
  return *end == '\0';
}
void handleCommand(const char *s) {
  if (!strcmp(s,"HELP")) { help(); return; }
  if (!strcmp(s,"STATUS")) {
    Serial.println(validSaved() ? F("Saved calibration:") : F("No valid saved calibration."));
    if (validSaved()) printCalibration(saved);
    if (calibrating) { Serial.println(F("Unsaved points:")); printCalibration(pending); }
    return;
  }
  if (!strcmp(s,"BEGIN1") || !strcmp(s,"BEGIN2")) {
    memset(&pending,0,sizeof(pending));
    wanted = s[5]-'0'; calibrating = true; waterTemperature = NAN;
    resetWindow();
    Serial.println(F("Calibration started. Place in prepared sample; wait >=90 s and stable."));
    return;
  }
  if (!strcmp(s,"CANCEL")) {
    calibrating = false; waterTemperature = NAN; resetWindow();
    Serial.println(F("Cancelled. Previous saved calibration retained. Enter TEMP to measure."));
    return;
  }
  if (!strcmp(s,"CLEAR")) {
    memset(&saved,0,sizeof(saved)); EEPROM.put(EEPROM_ADDRESS,saved);
    calibrating = false; waterTemperature = NAN;
    Serial.println(F("DO calibration erased. pH calibration unchanged.")); return;
  }
  if (!strcmp(s,"SAVE")) {
    if (!calibrating || pending.points != wanted || !validPoints(pending)) {
      Serial.println(F("Cannot save: capture all valid calibration points first.")); return;
    }
    pending.magic = CAL_MAGIC; pending.reference = VREF_MV;
    pending.checksum = checksum(pending);
    EEPROM.put(EEPROM_ADDRESS,pending); EEPROM.get(EEPROM_ADDRESS,saved);
    calibrating = false; waterTemperature = NAN; resetWindow();
    Serial.println(validSaved() ? F("Saved. Enter TEMP with current water temperature to measure.")
                               : F("ERROR: saved calibration did not verify. Retry calibration."));
    return;
  }
  float t;
  bool isCal = !strncmp(s,"CAL ",4), isTemp = !strncmp(s,"TEMP ",5);
  if (!isCal && !isTemp) { Serial.println(F("Unknown command. Send HELP.")); return; }
  if (!number(s+(isCal?4:5),t) || !validTemperature(t)) {
    Serial.println(F("Enter a measured temperature between 0 and 40 C.")); return;
  }
  if (isTemp) {
    if (calibrating) { Serial.println(F("Finish SAVE or CANCEL first.")); return; }
    waterTemperature = t; resetWindow();
    Serial.println(F("Manual water temperature set. Update whenever water temperature changes."));
    return;
  }
  if (!calibrating || pending.points >= wanted) {
    Serial.println(F("Send BEGIN1/BEGIN2 first, or SAVE completed points.")); return;
  }
  uint16_t spread;
  float mv = meanCounts(spread) * VREF_MV / 1024.0f;
  if (used < WINDOW || millis()-settleStarted < SETTLE_MS || spread > MAX_SPREAD) {
    Serial.println(F("Not ready: wait >=90 s and for a stable 10-second signal.")); return;
  }
  if (!isfinite(mv) || mv < 100 || mv > 3000) {
    Serial.println(F("Rejected calibration voltage: check wiring, electrolyte and membrane.")); return;
  }
  Calibration candidate = pending;
  candidate.temperature[candidate.points] = t;
  candidate.voltage[candidate.points++] = mv;
  if (!validPoints(candidate)) {
    Serial.println(F("Rejected pair: temperatures must differ >=5 C; warmer voltage must be higher.")); return;
  }
  pending = candidate;
  printCalibration(pending);
  resetWindow();
  Serial.println(pending.points == wanted ? F("Points captured, not saved. Send SAVE.")
                                         : F("Move to second saturated sample. Wait >=90 s, then CAL temperature."));
}
void report() {
  uint16_t spread;
  float counts = meanCounts(spread), mv = counts * VREF_MV / 1024.0f;
  Serial.print(F("ADC=")); Serial.print(counts,1);
  Serial.print(F(" approx_mV=")); Serial.print(mv,1);
  Serial.print(F(" spread_counts=")); Serial.print(spread);
  if (calibrating) {
    bool ready = used == WINDOW && spread <= MAX_SPREAD &&
                 millis()-settleStarted >= SETTLE_MS && mv >= 100 && mv <= 3000;
    Serial.println(ready ? F(" CAL=READY_IF_SAMPLE_IS_PREPARED") : F(" CAL=WAIT_OR_CHECK_SIGNAL"));
    return;
  }
  if (!validSaved()) { Serial.println(F(" DO=NOT_CALIBRATED")); return; }
  if (!validTemperature(waterTemperature)) { Serial.println(F(" DO=ENTER_TEMP")); return; }
  Serial.print(F(" manual_temp_C=")); Serial.print(waterTemperature,2);
  if (!temperatureCovered(waterTemperature)) {
    Serial.println(F(" DO=OUTSIDE_CALIBRATION_TEMPERATURE_RANGE")); return;
  }
  if (used < WINDOW) { Serial.println(F(" DO=WAIT_FOR_SAMPLES")); return; }
  if (mv <= 0 || mv > 3000) { Serial.println(F(" DO=CHECK_SIGNAL")); return; }
  float vs = saturationVoltage(waterTemperature);
  if (!isfinite(vs) || vs <= 0) { Serial.println(F(" DO=INVALID_CALIBRATION")); return; }
  float oxygen = mv / vs * saturationMgL(waterTemperature);
  if (!isfinite(oxygen) || oxygen > 20) { Serial.println(F(" DO=OUT_OF_SENSOR_RANGE")); return; }
  Serial.print(F(" DO_mg_L=")); Serial.print(oxygen,2);
  Serial.println(F(" ESTIMATE_FRESHWATER_MANUAL_TEMP"));
}
void setup() {
  Serial.begin(115200); analogReference(DEFAULT); pinMode(DO_PIN,INPUT);
  EEPROM.get(EEPROM_ADDRESS,saved);
  help();
  Serial.println(validSaved() ? F("Saved calibration loaded. Enter TEMP; temperature is not measured.")
                             : F("No valid saved calibration. Send BEGIN1 or BEGIN2 when prepared."));
}
void loop() {
  // Bound input processing so continuous serial traffic cannot starve sampling.
  for (uint8_t n=0; n<32 && Serial.available(); ++n) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (overflow) Serial.println(F("Command too long; ignored."));
      else if (commandLength) { command[commandLength]='\0'; handleCommand(command); }
      commandLength=0; overflow=false;
    } else if (!overflow) {
      if (commandLength < sizeof(command)-1) command[commandLength++]=c;
      else overflow=true;
    }
  }
  unsigned long now = millis();
  if (now-lastSample >= 100UL) {
    lastSample = now; readings[cursor] = analogRead(DO_PIN);
    cursor = (cursor+1)%WINDOW; if (used < WINDOW) ++used;
  }
  if (now-lastReport >= 1000UL) { lastReport=now; report(); }
}
