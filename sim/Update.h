#pragma once
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
struct UpdateT { void abort(){} bool begin(size_t){return true;} size_t write(uint8_t*,size_t n){return n;} bool end(bool){return true;} bool hasError(){return false;} const char* errorString(){return "";} void printError(SerialT&){} }; static UpdateT Update;
