#pragma once
#include "Arduino.h"
struct IPAddress{String toString(){return "192.168.4.1";}};
struct DNSServer{ bool start(int,const char*,IPAddress){return true;} void processNextRequest(){} void stop(){} };
