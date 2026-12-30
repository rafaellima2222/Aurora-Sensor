#pragma once
#include "Client.h"
#include <unistd.h>
// arquivos na pasta do no: "semwifi" derruba o roteador, "celular" poe alguem na rede propria
enum{WL_CONNECTED=3,WL_X=6,WIFI_STA=1,WIFI_AP_STA=3};
struct WiFiT{bool ap=false;bool con=false;void persistent(bool){}void setHostname(const char*){}void mode(int){}void setSleep(bool){}void setAutoReconnect(bool){}int status(){if(con&&!access("semwifi",0))con=false;return con?WL_CONNECTED:WL_X;}
 bool config(IPAddress,IPAddress,IPAddress,IPAddress){return true;}void begin(const char*s,const char*){con=String(s)=="RedeBoa"&&access("semwifi",0);}bool softAP(const char*,const char*,int=1){return ap=true;}int channel(){return 6;}uint8_t*macAddress(uint8_t*m);IPAddress softAPIP(){return{192,168,4,1};}int softAPgetStationNum(){return access("celular",0)?0:1;}
 void softAPdisconnect(bool){ap=false;}void disconnect(){con=false;}IPAddress localIP(){int n=getenv("NODE")?atoi(getenv("NODE")):0;return{192,168,1,(uint8_t)(51+n)};}int RSSI(){return-55;}};extern WiFiT WiFi;
class WiFiClient:public Client{public:int fd=-1;int connect(IPAddress,uint16_t);int connect(const char*,uint16_t);size_t write(uint8_t);size_t write(const uint8_t*,size_t);int available();int read();int read(uint8_t*,size_t);int peek(){return-1;}void flush(){}void stop();uint8_t connected();operator bool(){return fd>=0;}void setConnectionTimeout(uint32_t){}};
