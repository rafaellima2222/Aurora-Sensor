#pragma once
#include <cstring>
#include <cstdio>
#define PROGMEM
#define PGM_P const char*
#define PSTR(s) (s)
#define pgm_read_byte_near(p) (*(const unsigned char*)(p))
#define pgm_read_byte(p) (*(const unsigned char*)(p))
#define strlen_P strlen
#define strcpy_P strcpy
#define strnlen_P strnlen
#define memcpy_P memcpy
