/* UNO R3 standalone pH + DO bench test. See docs/WATER_QUALITY_START.md.
   HARDWARE NOTE: the later photo shows an ANALOG DO board. For that board,
   use ModBioAnalogDO instead; this sketch's DO support is RS485 only.
   SEN0161-V2 analog pH at A1; SEN0680 DO via an RS485-to-UART adapter.
   USB Serial Monitor: 115200 baud, Newline. No third-party libraries.
   Uploading replaces the running motor program. Disconnect actuator power
   before uploading: this sketch does not manage the motor/heater/pumps.
   Dashboard integration is not implemented in this standalone sketch.
*/
#include <Arduino.h>
#include <EEPROM.h>
#include <SoftwareSerial.h>
#include "WaterQuality.h"
using namespace WaterQuality;

// Leave false for the first pH-only test. Set true once the DO adapter is wired.
#ifndef MODBIO_DO_ENABLED
#define MODBIO_DO_ENABLED 0
#endif
const bool DO_ENABLED = MODBIO_DO_ENABLED;
const uint8_t PH_PIN = A1;
const uint8_t DO_RX = 6;   // Arduino receives FROM adapter TX (T/RO).
const uint8_t DO_TX = 7;   // Arduino sends TO adapter RX (R/DI).
const uint8_t DO_ADDRESS = 1;
const unsigned long DO_BAUD = 4800; // Factory setting, 8N1.
// -1: automatic direction adapter, e.g. DFR0845. For a manual direction board,
// use D12 only after confirming its DE and active-low RE wiring/logic.
const int8_t DO_DIRECTION_PIN = -1;
const int PH_EEPROM_ADDRESS = 64; // Does not reuse DFRobot library's bytes 0-7.
SoftwareSerial doSerial(DO_RX, DO_TX); // Constructor order is RX, TX.
PHCalibration phCalibration = {};
PHWindow phWindow;
bool calibrating = false, got7 = false, got4 = false;
float pending7 = NAN, pending4 = NAN;
DOReading oxygen = {};
DOStatus doStatus = DISABLED;
uint8_t response[32], responseLength = 0;
bool waiting = false, overflow = false;
unsigned long requestMs = 0, lastByteMs = 0, lastGoodMs = 0;
unsigned long lastPHMs = 0, lastReportMs = 0;

void printHelp() {
  Serial.println(F("# ModBio water-quality bench test; no actuator control."));
  Serial.println(F("# PHBEGIN -> stable pH 7 buffer -> PH7 -> stable pH 4 buffer -> PH4 -> PHSAVE"));
  Serial.println(F("# PHCANCEL cancels pending points; PHCLEAR removes saved calibration; HELP repeats this."));
  Serial.println(F("# pH is NOT temperature compensated. DO calibration/settings are not modified."));
  Serial.println(F("# time_ms,ph_adc,ph_mV_nominal,ph,ph_status,do_mg_L,do_sat_pct,water_temp_C,do_status,do_age_ms"));
}

void handleCommand(const char *line) {
  if (!strcmp(line, "HELP")) { printHelp(); return; }
  if (!strcmp(line, "PHBEGIN")) {
    calibrating = true; got7 = got4 = false;
    phWindow.clear();
    Serial.println(F("# Calibration started. Use pH 7.00 buffer, wait until stable, send PH7."));
  } else if (!strcmp(line, "PHCANCEL")) {
    calibrating = got7 = got4 = false;
    Serial.println(F("# Pending points discarded; saved calibration unchanged."));
  } else if (!strcmp(line, "PHCLEAR")) {
    phCalibration = PHCalibration{};
    EEPROM.put(PH_EEPROM_ADDRESS, phCalibration);
    calibrating = got7 = got4 = false;
    Serial.println(F("# Saved pH calibration removed."));
  } else if (!strcmp(line, "PH7") || !strcmp(line, "PH4")) {
    if (!calibrating) { Serial.println(F("# Send PHBEGIN first.")); return; }
    if (!phWindow.stable()) {
      Serial.println(F("# Not stable: need 10 seconds with <=3 ADC counts variation. Wait and retry.")); return;
    }
    float counts = phWindow.mean();
    float mv = counts * 5000.0f / 1024.0f;
    bool seven = !strcmp(line, "PH7");
    if ((seven && (mv <= 1322 || mv >= 1678)) || (!seven && (mv <= 1854 || mv >= 2210))) {
      Serial.println(F("# Outside expected buffer voltage. Check buffer, probe, wiring and 5V supply.")); return;
    }
    if (seven) { pending7 = counts; got7 = true; }
    else { pending4 = counts; got4 = true; }
    phWindow.clear();
    Serial.println(F("# Point captured, not saved. Rinse for other buffer; PHSAVE after both points."));
  } else if (!strcmp(line, "PHSAVE")) {
    if (!calibrating || !got7 || !got4 || !validPoints(pending7, pending4)) {
      Serial.println(F("# Need BOTH new PH7 and PH4 points in this calibration session.")); return;
    }
    phCalibration.ph7Counts = pending7; phCalibration.ph4Counts = pending4;
    seal(phCalibration);
    EEPROM.put(PH_EEPROM_ADDRESS, phCalibration);
    calibrating = got7 = got4 = false;
    Serial.println(F("# Both pH points saved. Verify in fresh buffer before measuring samples."));
  } else {
    Serial.println(F("# Unknown command. Send HELP. Commands are uppercase."));
  }
}

void readCommands() {
  static char line[24];
  static uint8_t length = 0;
  static bool discard = false;
  uint8_t budget = 32;
  while (Serial.available() && budget--) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (!discard && length) { line[length] = 0; handleCommand(line); }
      if (discard) Serial.println(F("# Command too long; ignored."));
      length = 0; discard = false;
    } else if (!discard && length < sizeof(line)-1) line[length++] = c;
    else { discard = true; length = 0; }
  }
}

void pollDO(unsigned long now) {
  if (!DO_ENABLED) return;
  if (!waiting && now >= 3000UL && now - requestMs >= 2000UL) {
    // 2-second poll spacing, 1-second timeout, read-only function 03.
    while (doSerial.available()) doSerial.read();
    responseLength = 0; overflow = false;
    uint8_t query[8]; request(DO_ADDRESS, query);
    if (DO_DIRECTION_PIN >= 0) digitalWrite(DO_DIRECTION_PIN, HIGH);
    doSerial.write(query, sizeof(query)); // SoftwareSerial transmits synchronously.
    if (DO_DIRECTION_PIN >= 0) digitalWrite(DO_DIRECTION_PIN, LOW);
    requestMs = millis(); waiting = true;
    return;
  }
  if (!waiting) return;
  while (doSerial.available()) {
    int value = doSerial.read();
    if (responseLength < sizeof(response)) response[responseLength++] = value;
    else overflow = true;
    lastByteMs = millis();
  }
  now = millis();
  // Wait for an end-of-frame gap, not just a byte count, to reject trailing data.
  if ((responseLength && now - lastByteMs >= 20UL) || now - requestMs >= 1000UL) {
    doStatus = overflow ? BAD_FRAME : responseLength ?
      decode(response, responseLength, DO_ADDRESS, oxygen) : TIMEOUT;
    if (doStatus == OK) lastGoodMs = now;
    waiting = false;
  }
}

void printDOStatus() {
  switch (doStatus) {
    case OK: Serial.print(F("OK_UNVERIFIED")); break;
    case WAITING: Serial.print(F("WAITING")); break;
    case TIMEOUT: Serial.print(F("TIMEOUT")); break;
    case BAD_CRC: Serial.print(F("CRC_ERROR")); break;
    case BAD_FRAME: Serial.print(F("FRAME_ERROR")); break;
    case EXCEPTION: Serial.print(F("MODBUS_EXCEPTION")); break;
    case OUT_OF_RANGE: Serial.print(F("OUT_OF_RANGE")); break;
    default: Serial.print(F("DISABLED")); break;
  }
}

void report(unsigned long now) {
  Serial.print(now); Serial.print(',');
  float counts = phWindow.mean();
  if (isfinite(counts)) { Serial.print(counts, 1); Serial.print(','); Serial.print(counts*5000/1024, 1); }
  else Serial.print(F("NA,NA"));
  Serial.print(',');
  float ph = phValue(counts, phCalibration);
  bool signalOK = isfinite(counts) && counts > 1 && counts*5000/1024 <= 3050;
  if (calibrating) Serial.print(F("NA,CALIBRATING"));
  else if (!signalOK) Serial.print(F("NA,CHECK_SIGNAL"));
  else if (!valid(phCalibration)) Serial.print(F("NA,NEEDS_CALIBRATION"));
  else if (!isfinite(ph) || ph < 0 || ph > 14) Serial.print(F("NA,OUT_OF_RANGE"));
  else { Serial.print(ph, 2); Serial.print(F(",CALIBRATED_NO_TEMP_COMP")); }
  Serial.print(',');
  bool fresh = doStatus == OK && now - lastGoodMs <= 3500UL;
  if (fresh) {
    Serial.print(oxygen.mgL, 2); Serial.print(',');
    Serial.print(oxygen.saturationPct, 1); Serial.print(',');
    Serial.print(oxygen.temperatureC, 1); Serial.print(',');
    printDOStatus(); Serial.print(','); Serial.print(now-lastGoodMs);
  } else {
    Serial.print(F("NA,NA,NA,"));
    if (doStatus == OK) Serial.print(F("STALE")); else printDOStatus();
    Serial.print(F(",NA"));
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  analogReference(DEFAULT); pinMode(PH_PIN, INPUT);
  EEPROM.get(PH_EEPROM_ADDRESS, phCalibration);
  if (!valid(phCalibration)) phCalibration = PHCalibration{};
  if (DO_ENABLED) {
    if (DO_DIRECTION_PIN >= 0) {
      digitalWrite(DO_DIRECTION_PIN, LOW); pinMode(DO_DIRECTION_PIN, OUTPUT);
    }
    doSerial.begin(DO_BAUD); doStatus = WAITING;
  }
  printHelp();
}

void loop() {
  readCommands();
  unsigned long now = millis();
  if (now - lastPHMs >= 100UL) {
    lastPHMs = now; phWindow.add(analogRead(PH_PIN));
  }
  pollDO(now);
  now = millis();
  if (now - lastReportMs >= 1000UL) { lastReportMs = now; report(now); }
}
