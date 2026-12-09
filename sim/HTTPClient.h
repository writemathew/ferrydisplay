#pragma once
#include "WiFiClientSecure.h"
struct HTTPClient{ void setTimeout(int){} bool begin(WiFiClientSecure&,const String&){return false;} void addHeader(const char*,const char*){} int GET(){return -1;} String getString(){return "";} bool connected(){return false;} WiFiClientSecure* getStreamPtr(){static WiFiClientSecure c;return &c;} void end(){} };
