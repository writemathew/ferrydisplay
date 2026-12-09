#pragma once
#include "Adafruit_GFX.h"
#include <vector>
#define GxEPD_BLACK 0x0000
#define GxEPD_WHITE 0xFFFF
struct SPISettings{SPISettings(long,int,int){}}; 
#define MSBFIRST 1
#define SPI_MODE0 0
struct SPIc{ void begin(int,int,int,int){} }; extern SPIc SPI;
struct GxEPD2_420_SE0420NQ04 { static const int HEIGHT=300; GxEPD2_420_SE0420NQ04(int,int,int,int){} void selectSPI(SPIc&,SPISettings){} };
extern int sim_full_refreshes, sim_partial_refreshes;
template<typename E,int HH> class GxEPD2_BW : public Adafruit_GFX {
 public:
  E epd2; std::vector<uint8_t> buf; int state=0; bool partial=false; int wx=0,wy=0,ww=400,wh=300;
  GxEPD2_BW(E e):Adafruit_GFX(400,300),epd2(e),buf(400*300,0){}
  void init(long,bool,int,bool){}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override {if(x<0||y<0||x>=400||y>=300)return;buf[y*400+x]=(c==GxEPD_BLACK);}
  void setFullWindow(){partial=false;} void setPartialWindow(int x,int y,int w,int h){partial=true;wx=x;wy=y;ww=w;wh=h;}
  void firstPage(){state=0;} bool nextPage(){ if(state==0){state=1; if(partial)sim_partial_refreshes++; else sim_full_refreshes++; return false;} return false; }
  void powerOff(){} void hibernate(){} void clearScreen(uint8_t=0xFF){}
  void save(const char* fn){FILE*f=fopen(fn,"w");fprintf(f,"P1\n400 300\n");for(int i=0;i<400*300;i++)fputc(buf[i]?'1':'0',f),fputc(i%400==399?'\n':' ',f);fclose(f);}
};
