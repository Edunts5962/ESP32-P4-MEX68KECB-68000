#pragma once
#include <stdint.h>
#include <stddef.h>
struct WireStub { bool begin(int,int,uint32_t); void setTimeOut(uint16_t); void beginTransmission(uint8_t); size_t write(uint8_t); uint8_t endTransmission(bool=true); size_t requestFrom(uint8_t,size_t,bool); int available(); int read(); };
extern WireStub Wire1;
