#pragma once
#include "Arduino.h"
#include <functional>
#define HTTP_GET 1
#define HTTP_POST 2
#define UPLOAD_FILE_START 0
#define UPLOAD_FILE_WRITE 1
#define UPLOAD_FILE_END 2
struct HTTPUpload{int status;String filename;uint8_t buf[16];size_t currentSize,totalSize;};
struct WebServer{ WebServer(int){} String uri(){return "";} std::map<std::string,std::function<void()>> h; HTTPUpload up; std::map<std::string,std::string> args; std::string last;
 void on(const char* p,std::function<void()> f){h[p]=f;} void on(const char* p,int,std::function<void()> f){h[p]=f;} void on(const char* p,int,std::function<void()> f,std::function<void()>){h[p]=f;}
 void onNotFound(std::function<void()>){} void begin(){} void handleClient(){} void collectHeaders(const char**,size_t){}
 String arg(const char* k){auto it=args.find(k);return it==args.end()?String(""):String(it->second.c_str());} String arg(const String& k){return arg(k.c_str());}
 bool hasArg(const char* k){return args.count(k);} bool hasArg(const String& k){return args.count(k.c_str());} String header(const char*){return "";}
 void send(int,const char*,const String& b){last=b.c_str();} void sendHeader(const char*,const String&,bool=false){} HTTPUpload& upload(){return up;} };
