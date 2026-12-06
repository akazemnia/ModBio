// Host tests exercise the actual sketch with the existing Arduino/EEPROM stubs.
#define A0 14
#include "../../firmware/ModBioDOCalibration/ModBioDOCalibration.ino"
#include <cassert>
#include <iostream>

void runFor(unsigned long ms, int raw) {
  adc = raw;
  for (unsigned long n=0; n<ms/100; ++n) { fakeTime+=100; loop(); }
}
void send(const char *s) { Serial.feed(std::string(s)+"\r\n"); loop(); }
bool contains(const char *s) { return Serial.output.find(s)!=std::string::npos; }
int main() {
  setup(); assert(!validSaved());
  send("BEGIN1");
  runFor(91000,0); send("CAL 25"); assert(pending.points==0);
  send("SAVE"); assert(!validSaved());
  runFor(10000,328); send("CAL nan"); assert(pending.points==0);
  send("CAL 41"); send("CAL 25garbage"); assert(pending.points==0);
  send("BEGIN1"); runFor(10000,328); send("CAL 25"); assert(!pending.points);
  runFor(81000,328);
  readings[0]=400; send("CAL 25"); assert(!pending.points); // unstable
  runFor(10000,328); send("CAL 25"); assert(pending.points==1);
  send("SAVE"); assert(validSaved()); assert(isnan(waterTemperature));
  assert(EEPROM.bytes[64]==255 && EEPROM.bytes[255]==255);
  send("TEMP 25"); runFor(10000,328);
  Serial.output.clear(); report(); assert(contains("DO_mg_L=8.25"));
  assert(fabs(saturationMgL(25)-8.25)<0.001);
  assert(fabs(saturationMgL(25.5)-8.18)<0.001);
  assert(fabs(saturationMgL(40)-6.41)<0.001);
  assert(!temperatureCovered(27));
  send("TEMP nan"); assert(waterTemperature==25);
  // Reset: saved values reload but runtime temperature must be re-entered.
  waterTemperature=NAN; memset(&saved,0,sizeof(saved)); setup();
  assert(validSaved() && isnan(waterTemperature));
  Calibration original=saved;
  send("BEGIN2"); runFor(91000,266); send("CAL 15"); assert(pending.points==1);
  runFor(91000,328); send("CAL 18"); assert(pending.points==1);
  send("CAL 25"); assert(pending.points==2); send("SAVE");
  assert(validSaved() && saved.points==2);
  assert(fabs(saturationVoltage(20)-(266+328)*0.5*5000/1024)<0.001);
  assert(temperatureCovered(15) && temperatureCovered(25) && !temperatureCovered(26));
  send("BEGIN2"); runFor(91000,328); send("CAL 25");
  runFor(91000,266); send("CAL 15"); send("SAVE"); // reverse order
  assert(validSaved() && saved.temperature[0]==25);
  send("BEGIN2"); runFor(91000,328); send("CAL 15");
  runFor(91000,266); send("CAL 25"); assert(pending.points==1); // negative slope
  send("CANCEL"); assert(validSaved() && saved.points==2);
  // Oversize command ending in CLEAR must not erase an existing calibration.
  Serial.feed(std::string(60,'X')+"CLEAR\n"); loop(); loop(); loop(); assert(validSaved());
  saved.voltage[0]+=1; assert(!validSaved()); // corruption
  saved=original; saved.reference=3300; saved.checksum=checksum(saved); assert(!validSaved());
  saved=original;
  send("TEMP 25"); runFor(10000,0); Serial.output.clear(); report(); assert(contains("CHECK_SIGNAL"));
  runFor(10000,1023); Serial.output.clear(); report(); assert(contains("CHECK_SIGNAL"));
  send("CLEAR"); assert(!validSaved()); assert(EEPROM.bytes[64]==255);
  std::cout << "DO calibration tests passed\n";
}
