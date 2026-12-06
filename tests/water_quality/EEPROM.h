#pragma once
#include <cstring>
struct FakeEEPROM {
  unsigned char bytes[1024];
  FakeEEPROM() { memset(bytes,255,sizeof(bytes)); }
  template<class T> void get(int a,T &v) { memcpy(&v,bytes+a,sizeof(v)); }
  template<class T> void put(int a,const T &v) { memcpy(bytes+a,&v,sizeof(v)); }
};
inline FakeEEPROM EEPROM;
