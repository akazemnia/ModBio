#pragma once
#include <cstdint>
#include <string>
#include <deque>
#include <sstream>
using uint8_t=std::uint8_t;
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 3
#define F(s) s
inline unsigned long fakeTime=0;
inline int pins[20]={0};
inline unsigned long millis(){return fakeTime;}
inline void digitalWrite(int p,int v){pins[p]=v;}
inline void analogWrite(int p,int v){pins[p]=v;}
inline int digitalRead(int p){return pins[p];}
inline void pinMode(int,int){}
inline void noInterrupts(){}
inline void interrupts(){}
inline int digitalPinToInterrupt(int p){return p;}
inline void attachInterrupt(int,void(*)(),int){}
inline int constrain(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
struct FakeSerial {
 std::deque<char> input; std::string output;
 void begin(int){}
 int available(){return input.size();}
 int read(){char c=input.front();input.pop_front();return c;}
 template<typename T>void print(T x){std::ostringstream out;out<<x;output+=out.str();}
 void print(float x,int){print(x);}
 void println(){output+='\n';}
 template<typename T>void println(T x){print(x);println();}
 void feed(std::string s){for(char c:s)input.push_back(c);}
};
inline FakeSerial Serial;
