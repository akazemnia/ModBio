#include <cassert>
#include <iostream>
#include "../firmware/ModBioMotor/ModBioMotor.ino"
void command(const char* text){char line[100];strcpy(line,text);handleCommand(line);}
int main(){
 setup();assert(requestedPwm[0]==0);
 command("M1 51");assert(requestedPwm[0]==51);assert(pins[8]==HIGH);assert(pins[9]==204);
 fakeTime=2500;command("PING");fakeTime=5000;loop();assert(requestedPwm[0]==51);
 fakeTime=5500;loop();assert(requestedPwm[0]==0);assert(pins[8]==LOW&&pins[9]==LOW);
 command("PING");assert(requestedPwm[0]==0); // Heartbeat cannot restart after timeout.
 command("M1 256");assert(requestedPwm[0]==0);
 command("M1 20 junk");assert(requestedPwm[0]==0);
 Serial.feed(std::string(40,'x')+"M1 100\n");while(Serial.available())loop();assert(requestedPwm[0]==0);
 command("M1 100");assert(requestedPwm[0]==100);command("STOP");assert(requestedPwm[0]==0);
 std::cout<<"PASS: actual firmware logic startup, PWM pins, heartbeat expiry, no automatic restart, invalid/overlong commands, STOP. Host stub only.\n";
}
