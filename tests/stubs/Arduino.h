#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cstdlib>
#include <initializer_list>
#define CONFIG_IDF_TARGET_ESP32P4 1
struct SerialStub { void begin(unsigned); void println(const char* s=""); template<class... T> void printf(const char*,T...) {} int available(); int read(); size_t write(uint8_t); };
extern SerialStub Serial;
uint32_t millis();uint32_t micros();void delay(unsigned long);
#define OUTPUT 1
#define HIGH 1
#define LOW 0
void pinMode(int,int);void digitalWrite(int,int);
template<class T>T constrain(T x,T a,T b){return x<a?a:x>b?b:x;}
#include <string>
struct String : std::string {using std::string::string; using std::string::operator=; String()=default; String(const std::string&s):std::string(s){} int indexOf(char c)const{auto p=find(c);return p==npos?-1:int(p);} };
#define PROGMEM
struct ESPStub { unsigned restarts=0; void restart(){++restarts;}  uint32_t getFreeHeap(){return 100000;} };
extern ESPStub ESP;
