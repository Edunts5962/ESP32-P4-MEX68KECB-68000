#pragma once
#include <stddef.h>
struct Preferences { bool begin(const char*,bool); void end(); bool getBool(const char*,bool); size_t putBool(const char*,bool); size_t getBytesLength(const char*); size_t getBytes(const char*,void*,size_t); size_t putBytes(const char*,const void*,size_t); };
