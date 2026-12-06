#pragma once
#include <cstdint>
#include <string>
#include <deque>
#include <sstream>
#include <cstring>
#define F(x) x
#define A1 15
#define INPUT 0
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define DEFAULT 1
inline unsigned long fakeTime = 0;
inline int adc = 307;
inline unsigned long millis() { return fakeTime; }
inline void pinMode(int,int) {}
inline void digitalWrite(int,int) {}
inline void analogReference(int) {}
inline int analogRead(int) { return adc; }
struct FakePort {
  std::deque<uint8_t> input;
  std::string output;
  void begin(unsigned long) {}
  int available() { return input.size(); }
  int read() { int b=input.front(); input.pop_front(); return b; }
  size_t write(const uint8_t *p,size_t n) { output.append(reinterpret_cast<const char*>(p),n); return n; }
  template<class T> void print(T x) { std::ostringstream s; s<<x; output+=s.str(); }
  void print(float v,int) { print(v); }
  void println() { output+='\n'; }
  template<class T> void println(T x) { print(x); println(); }
  void feed(const std::string &s) { for (unsigned char c:s) input.push_back(c); }
};
inline FakePort Serial;
