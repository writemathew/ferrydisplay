#pragma once
struct WireT { void begin(int,int){} void beginTransmission(int){} void write(int){} int endTransmission(){return 0;} int requestFrom(int,int){return 6;} int read(){ static int i=0; const int v[6]={0x66,0x66,0,0x73,0x33,0}; return v[(i++)%6]; } };
static WireT Wire;
