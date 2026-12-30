#pragma once
#include "Arduino.h"
struct MT{void end(){}bool begin(const char*){return true;}void addService(const char*,const char*,int){}};extern MT MDNS;
