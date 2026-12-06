#include <cassert>
#include <iostream>
#define MODBIO_DO_ENABLED 1
#include "../../firmware/ModBioWaterQuality/ModBioWaterQuality.ino"

void addCRC(uint8_t *p,size_t n) {
  uint16_t crc=crc16(p,n-2); p[n-2]=crc&255; p[n-1]=crc>>8;
}
void stableWindow(int value) {
  phWindow.clear(); for(int i=0;i<100;i++) phWindow.add(value);
}
int main() {
  // Published DFRobot request and response provide independent known answers.
  const uint8_t expected[]={1,3,0,0,0,6,0xC5,0xC8};
  uint8_t query[8]; request(1,query); assert(!memcmp(query,expected,8));
  uint8_t packet[]={1,3,12,0x3F,0x6A,0xEB,0x52,0x40,0xE2,0x48,0xB0,0x41,0xE5,0x85,0xC5,0xA7,0x49};
  DOReading v={}; assert(decode(packet,17,1,v)==OK);
  assert(fabs(v.saturationPct-91.7653f)<0.001f);
  assert(fabs(v.mgL-7.071373f)<0.00001f);
  assert(fabs(v.temperatureC-28.690317f)<0.00001f);
  DOReading before=v;
  packet[7]^=1; assert(decode(packet,17,1,v)==BAD_CRC);
  assert(!memcmp(&v,&before,sizeof(v))); packet[7]^=1;
  assert(decode(packet,16,1,v)==BAD_FRAME);
  assert(decode(packet,17,2,v)==BAD_FRAME);
  uint8_t error[]={1,0x83,2,0,0}; addCRC(error,5);
  assert(decode(error,5,1,v)==EXCEPTION);
  uint8_t invalid[17]; memcpy(invalid,packet,17);
  invalid[7]=0x7F; invalid[8]=0xC0; invalid[9]=invalid[10]=0; addCRC(invalid,17);
  assert(decode(invalid,17,1,v)==OUT_OF_RANGE); // NaN with valid CRC
  memcpy(invalid,packet,17); invalid[11]=0x42; invalid[12]=0x48; invalid[13]=invalid[14]=0;
  addCRC(invalid,17); assert(decode(invalid,17,1,v)==OUT_OF_RANGE); // 50 C

  setup(); assert(!valid(phCalibration));
  stableWindow(307); Serial.output.clear(); report(1000);
  assert(Serial.output.find("NA,NEEDS_CALIBRATION")!=std::string::npos);
  handleCommand("PHBEGIN"); handleCommand("PH7"); assert(!got7);
  stableWindow(307); handleCommand("PH7"); assert(got7);
  handleCommand("PHSAVE"); assert(!valid(phCalibration)); // No half-calibration
  stableWindow(416); phWindow.add(430); handleCommand("PH4"); assert(!got4);
  stableWindow(416); handleCommand("PH4"); handleCommand("PHSAVE");
  assert(valid(phCalibration));
  assert(fabs(phValue(307,phCalibration)-7)<0.0001f);
  assert(fabs(phValue(416,phCalibration)-4)<0.0001f);
  assert(fabs(phValue(361.5,phCalibration)-5.5)<0.0001f);
  PHCalibration saved; EEPROM.get(PH_EEPROM_ADDRESS,saved); assert(valid(saved));
  saved.ph4Counts=NAN; assert(!valid(saved));
  handleCommand("PHBEGIN"); stableWindow(307); handleCommand("PH7");
  handleCommand("PHCANCEL"); assert(valid(phCalibration));
  assert(EEPROM.bytes[0]==255 && EEPROM.bytes[63]==255);
  Serial.feed(std::string(30,'x')+"PHCLEAR\n");
  readCommands(); readCommands(); assert(valid(phCalibration));

  // Fragmented serial response, timeout after a good reading, then recovery.
  fakeTime=3000; pollDO(fakeTime); assert(waiting);
  assert(doSerial.output==std::string(reinterpret_cast<const char*>(expected),8));
  doSerial.feed(std::string(reinterpret_cast<const char*>(packet),8));
  fakeTime=3010; pollDO(fakeTime); assert(waiting);
  doSerial.feed(std::string(reinterpret_cast<const char*>(packet+8),9));
  fakeTime=3020; pollDO(fakeTime); fakeTime=3041; pollDO(fakeTime);
  assert(doStatus==OK && !waiting);
  Serial.output.clear(); report(3050); assert(Serial.output.find("OK_UNVERIFIED")!=std::string::npos);
  Serial.output.clear(); report(7000); assert(Serial.output.find("NA,NA,NA,STALE")!=std::string::npos);
  fakeTime=5000; pollDO(fakeTime); fakeTime=6001; pollDO(fakeTime);
  assert(doStatus==TIMEOUT);
  Serial.output.clear(); report(6001); assert(Serial.output.find("NA,NA,NA,TIMEOUT")!=std::string::npos);
  fakeTime=7000; pollDO(fakeTime); doSerial.feed(std::string(reinterpret_cast<const char*>(packet),17));
  fakeTime=7010; pollDO(fakeTime); fakeTime=7031; pollDO(fakeTime); assert(doStatus==OK);
  handleCommand("PHCLEAR"); assert(!valid(phCalibration));
  EEPROM.get(PH_EEPROM_ADDRESS,saved); assert(!valid(saved));
  std::cout<<"Water quality packet, calibration, persistence and timeout tests passed.\n";
}
