#pragma once
#include "Arduino.h"
struct WiFiClientSecure{ void setInsecure(){} int available(){return 0;} int read(){return -1;} bool connected(){return false;} };
