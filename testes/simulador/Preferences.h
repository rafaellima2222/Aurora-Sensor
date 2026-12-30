#pragma once
#include "Arduino.h"
struct Preferences{void begin(const char*,bool){}String getString(const char*k,const char*d);size_t putString(const char*k,const String&v);uint32_t getUInt(const char*k,uint32_t d=0){String s=getString(k,"");return s.length()?strtoul(s.c_str(),0,10):d;}size_t putUInt(const char*k,uint32_t v){return putString(k,String(v));}uint8_t getUChar(const char*k,uint8_t d=0){return getUInt(k,d);}size_t putUChar(const char*k,uint8_t v){return putUInt(k,v);}};
