#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
#include "DNSServer.h"
#define WIFI_AP_STA 3
struct WiFiT{ int st=3; int status(){return st;} void mode(int){} void begin(const char*,const char*){} void setHostname(const char*){} void disconnect(bool=false){} void softAP(const char*,const char*){} void softAPdisconnect(bool){} IPAddress softAPIP(){return IPAddress();}
 int scanNetworks(){return 3;} String SSID(int i){const char* n[]={"Gilmore House","Gilmore Guest","Shop"};return n[i];} int RSSI(int i){return -50-i*15;} void scanDelete(){} struct IP{String toString(){return "10.0.0.2";}}; IP localIP(){return IP();} }; 
extern WiFiT WiFi;
