#include "Arduino.h"
#include "WiFi.h"
#include "WebServer.h"
#include "Preferences.h"
#include "Update.h"
#include "ESPmDNS.h"
#include "DHT.h"
#include <chrono>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <unistd.h>
#include <signal.h>
SerialT Serial;EspT ESP;WiFiT WiFi;MT MDNS;UT Update;
static auto t0=std::chrono::steady_clock::now();
static uint32_t acel=getenv("BASE_MS")?strtoul(getenv("BASE_MS"),0,10):0;
uint32_t millis(){return acel+std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-t0).count();}
void delay(uint32_t m){usleep(m*1000);}void yield(){}
// sensores.txt: temp umid mv boot
static double S(int i){std::ifstream f("sensores.txt");double v[4]={25,50,300,1};for(double&x:v){std::string s;f>>s;x=s=="nan"?NAN:atof(s.c_str());}return v[i];}
static std::ofstream lg("pinos.log");static std::mutex lm;static void reg(const char*n,int v){static std::map<std::string,int>u;std::lock_guard<std::mutex>g(lm);if(u.count(n)&&u[n]==v)return;u[n]=v;lg<<millis()<<" "<<n<<" "<<v<<std::endl;}
void pinMode(int,int){}void digitalWrite(int p,int v){reg(p==3?"LED":p==2?"BUZ0":"?",v);}int digitalRead(int){static uint32_t t=0;static int b=1;if(millis()-t>200){t=millis();b=S(3)!=0;}return b;}
int32_t analogReadMilliVolts(uint8_t){return S(2);}bool ledcAttach(uint8_t,uint32_t,uint8_t){return true;}uint32_t ledcWriteTone(uint8_t,uint32_t f){reg("TOM",f);return f;}
void rgbLedWrite(uint8_t,uint8_t r,uint8_t g,uint8_t b){reg("RGB",(r<<16)|(g<<8)|b);}
float DHT::readHumidity(){return S(1);}float DHT::readTemperature(){return S(0);}
static char**av;void EspT::restart(){printf("REINICIO\n");fflush(stdout);for(int i=3;i<200;i++)close(i);execv(av[0],av);}
String Preferences::getString(const char*k,const char*d){std::ifstream f(std::string("nvs_")+k);if(!f)return d;std::stringstream s;s<<f.rdbuf();return s.str().c_str();}
size_t Preferences::putString(const char*k,const String&v){std::ofstream f(std::string("nvs_")+k);f<<v.c_str();return v.length();}
int WiFiClient::connect(IPAddress a,uint16_t p){return connect(a.toString().c_str(),p);}
int WiFiClient::connect(const char*h,uint16_t p){stop();fd=socket(AF_INET,SOCK_STREAM,0);sockaddr_in s{};s.sin_family=AF_INET;s.sin_port=htons(p);if(inet_pton(AF_INET,h,&s.sin_addr)!=1||::connect(fd,(sockaddr*)&s,sizeof s)){close(fd);fd=-1;return 0;}return 1;}
size_t WiFiClient::write(uint8_t b){return write(&b,1);}size_t WiFiClient::write(const uint8_t*b,size_t n){return fd<0?0: ::send(fd,b,n,MSG_NOSIGNAL);}
int WiFiClient::available(){int n=0;if(fd>=0)ioctl(fd,FIONREAD,&n);return n;}int WiFiClient::read(){uint8_t b;return read(&b,1)==1?b:-1;}int WiFiClient::read(uint8_t*b,size_t n){return recv(fd,b,n,0);}
void WiFiClient::stop(){if(fd>=0)close(fd);fd=-1;}uint8_t WiFiClient::connected(){if(fd<0)return 0;char b;int r=recv(fd,&b,1,MSG_PEEK|MSG_DONTWAIT);if(r==0){stop();return 0;}return 1;}
void WebServer::begin(){ls=socket(AF_INET,SOCK_STREAM,0);int o=1;setsockopt(ls,SOL_SOCKET,SO_REUSEADDR,&o,4);sockaddr_in s{};s.sin_family=AF_INET;s.sin_port=htons(getenv("PORT")?atoi(getenv("PORT")):8099);s.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(ls,(sockaddr*)&s,sizeof s))perror("bind");listen(ls,16);}
static std::string b64(const std::string&i){static const char*t="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";std::string o;int v=0,b=-6;for(unsigned char c:i){v=(v<<8)+c;b+=8;while(b>=0){o+=t[(v>>b)&63];b-=6;}}if(b>-6)o+=t[((v<<8)>>(b+8))&63];while(o.size()%4)o+='=';return o;}
bool WebServer::authenticate(const char*u,const char*p){return hd["authorization"]=="Basic "+b64(std::string(u)+":"+p);}
String WebServer::header(const char*k){std::string s=k;std::transform(s.begin(),s.end(),s.begin(),::tolower);return hd[s].c_str();}
void WebServer::requestAuthentication(int,const char*r){extra+=std::string("WWW-Authenticate: Basic realm=\"")+r+"\"\r\n";send(401,"text/plain","");}
void WebServer::send(int c_,const char*t,const String&s){std::string o="HTTP/1.1 "+std::to_string(c_)+" X\r\nContent-Type: "+t+"\r\nConnection: close\r\nContent-Length: "+std::to_string(s.length())+"\r\n"+extra+"\r\n";o.append(s.c_str(),s.length());extra="";size_t p=0;while(p<o.size()){int n=::send(c,o.data()+p,o.size()-p,MSG_NOSIGNAL);if(n<=0)break;p+=n;}}
void WebServer::handleClient(){pollfd pf{ls,POLLIN,0};if(poll(&pf,1,0)<=0)return;c=accept(ls,0,0);timeval tv{1,0};setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);std::string q;char b[4096];size_t e;while((e=q.find("\r\n\r\n"))==std::string::npos){int n=recv(c,b,4096,0);if(n<=0){close(c);return;}q.append(b,n);}
 hd.clear();std::istringstream is(q.substr(0,e));std::string m,p,l;is>>m>>p;std::getline(is,l);while(std::getline(is,l)){auto k=l.find(':');std::string a=l.substr(0,k),v=l.substr(k+2);if(!v.empty()&&v.back()=='\r')v.pop_back();std::transform(a.begin(),a.end(),a.begin(),::tolower);hd[a]=v;}
 body=q.substr(e+4);size_t cl=atoi(hd["content-length"].c_str());while(body.size()<cl){int n=recv(c,b,4096,0);if(n<=0)break;body.append(b,n);}
 int mm=m=="POST";for(auto&x:r)if(x.p==p&&x.m==mm){if(x.u){size_t a=body.find("\r\n\r\n");up={UPLOAD_FILE_START,0,0};x.u();if(a!=std::string::npos){std::string d=body.substr(a+4,body.rfind("\r\n--")-a-4);up={UPLOAD_FILE_WRITE,(uint8_t*)d.data(),d.size()};x.u();}up={UPLOAD_FILE_END,0,0};x.u();}x.h();goto f;}nf();f:shutdown(c,SHUT_WR);close(c);}
void setup();void loop();
#include "esp_now.h"
static int NODE=getenv("NODE")?atoi(getenv("NODE")):0;static uint8_t MEU[6];static int us=-1;static esp_now_recv_cb_t rcb;static std::mutex um;
static void lemac(){unsigned v[6]={0x02,0,0,0,0,(unsigned)NODE};if(getenv("MAC"))sscanf(getenv("MAC"),"%x:%x:%x:%x:%x:%x",v,v+1,v+2,v+3,v+4,v+5);for(int i=0;i<6;i++)MEU[i]=v[i];}
uint64_t EspT::getEfuseMac(){lemac();uint64_t r=0;for(int i=5;i>=0;i--)r=(r<<8)|MEU[i];return r;}
uint8_t*WiFiT::macAddress(uint8_t*m){lemac();memcpy(m,MEU,6);return m;}
esp_err_t esp_now_init(){lemac();us=socket(AF_INET,SOCK_DGRAM,0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(9100+NODE);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(us,(sockaddr*)&a,sizeof a)){perror("udp");return 1;}
 std::thread([]{uint8_t b[512];for(;;){int n=recv(us,b,512,0);if(n>6&&rcb){static const uint8_t bc[6]={255,255,255,255,255,255};esp_now_recv_info_t i{b,bc};rcb(&i,b+6,n-6);}}}).detach();return 0;}
esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t c){rcb=c;return 0;}esp_err_t esp_now_add_peer(const esp_now_peer_info_t*){return 0;}
esp_err_t esp_now_send(const uint8_t*,const uint8_t*d,size_t n){if(access("radio_off",F_OK)==0)return 0;uint8_t b[512];memcpy(b,MEU,6);memcpy(b+6,d,n);{std::ofstream f("ultimo_envio.bin",std::ios::binary);f.write((char*)b,n+6);}
 for(int k=0;k<8;k++)if(k!=NODE){sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(9100+k);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);sendto(us,b,n+6,0,(sockaddr*)&a,sizeof a);}return 0;}
int main(int,char**a){av=a;signal(SIGPIPE,SIG_IGN);setup();for(;;)loop();}
extern "C" char* itoa(int v,char*s,int){sprintf(s,"%d",v);return s;}
extern "C" char* utoa(unsigned v,char*s,int){sprintf(s,"%u",v);return s;}
