#pragma once
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0
struct UT{size_t n=0;bool e=false,f=false;bool begin(int){n=0;e=f=false;return true;}size_t write(uint8_t*b,size_t s){if(!n&&s&&b[0]!=0xE9)e=true;n+=s;return s;}bool end(bool){f=!e&&n;return f;}void abort(){e=true;}bool hasError(){return e;}bool isFinished(){return f;}};extern UT Update;
