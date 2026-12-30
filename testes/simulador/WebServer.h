#pragma once
#include "Arduino.h"
#include <vector>
enum{HTTP_GET,HTTP_POST};enum{BASIC_AUTH,DIGEST_AUTH};enum{UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED};
struct HTTPUpload{int status;uint8_t*buf;size_t currentSize;};
struct WebServer{typedef std::function<void()>H;struct R{std::string p;int m;H h,u;};std::vector<R>r;H nf;int ls=-1,c=-1;std::map<std::string,std::string>hd;std::string body,extra;HTTPUpload up;
 WebServer(int){}void on(const char*p,int m,H h,H u=nullptr){r.push_back({p,m,h,u});}void onNotFound(H h){nf=h;}void collectHeaders(const char**,size_t){}
 void begin();void handleClient();bool authenticate(const char*,const char*);void requestAuthentication(int,const char*);String header(const char*k);String arg(const char*){return body.c_str();}
 void sendHeader(const char*k,const char*v){extra+=std::string(k)+": "+v+"\r\n";}void send(int,const char*,const String&);void send_P(int a,const char*b,const char*d){send(a,b,String(d));}HTTPUpload&upload(){return up;}};
