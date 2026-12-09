#pragma once
#include <functional>
typedef int ota_error_t;
struct ArduinoOTAT { void setHostname(const char*){} void setPassword(const char*){} void setMdnsEnabled(bool){} void onStart(std::function<void()>){} void onEnd(std::function<void()>){} void onError(std::function<void(ota_error_t)>){} void begin(){} void handle(){} };
static ArduinoOTAT ArduinoOTA;
