#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <ctime>
#include <functional>
#include <string>
#include <map>
#include <mutex>
#include <thread>
#include "pgmspace.h"
#include "WString.h"
using std::isnan; using std::isfinite;
typedef bool boolean; typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
uint32_t millis(); void delay(uint32_t); void yield();
void pinMode(int,int); void digitalWrite(int,int); int digitalRead(int);
int32_t analogReadMilliVolts(uint8_t); bool ledcAttach(uint8_t,uint32_t,uint8_t); uint32_t ledcWriteTone(uint8_t,uint32_t);
#define RGB_BUILTIN 38
void rgbLedWrite(uint8_t,uint8_t,uint8_t,uint8_t);
typedef std::mutex* SemaphoreHandle_t; inline SemaphoreHandle_t xSemaphoreCreateMutex(){return new std::mutex;}
#define portMAX_DELAY 0
inline void xSemaphoreTake(SemaphoreHandle_t m,int){m->lock();} inline void xSemaphoreGive(SemaphoreHandle_t m){m->unlock();}
#define pdMS_TO_TICKS(x) (x)
inline void vTaskDelay(int m){delay(m);}
inline void xTaskCreate(void(*f)(void*),const char*,int,void*p,int,void*){std::thread(f,p).detach();}
inline void configTzTime(const char*,const char*,const char* =0){}
struct Print{virtual size_t write(uint8_t){return 0;} virtual size_t write(const uint8_t*b,size_t n){return n;} size_t print(const String&s){printf("%s",s.c_str());fflush(stdout);return 0;} size_t println(const String&s){printf("%s\n",s.c_str());fflush(stdout);return 0;}};
struct Stream:Print{virtual int available(){return 0;} virtual int read(){return -1;} virtual int peek(){return -1;} virtual void flush(){}};
struct SerialT:Stream{void begin(int){}}; extern SerialT Serial;
struct EspT{uint64_t getEfuseMac(); void restart();}; extern EspT ESP;
template<class T> T constrain(T v,T a,T b){return v<a?a:v>b?b:v;}
class IPAddress{public:uint8_t b[4]={0,0,0,0};IPAddress(){}IPAddress(uint8_t a,uint8_t c,uint8_t d,uint8_t e){b[0]=a;b[1]=c;b[2]=d;b[3]=e;}
 bool fromString(const String&s){int a[4];char x;if(sscanf(s.c_str(),"%d.%d.%d.%d%c",a,a+1,a+2,a+3,&x)!=4)return false;for(int i=0;i<4;i++){if(a[i]<0||a[i]>255)return false;b[i]=a[i];}return true;}
 operator uint32_t()const{uint32_t v;memcpy(&v,b,4);return v;} uint8_t operator[](int i)const{return b[i];} uint8_t&operator[](int i){return b[i];}
 String toString()const{char t[20];snprintf(t,20,"%d.%d.%d.%d",b[0],b[1],b[2],b[3]);return t;}};
