#pragma once
#include "Arduino.h"
typedef struct { uint16_t bitmapOffset; uint8_t width, height, xAdvance; int8_t xOffset, yOffset; } GFXglyph;
typedef struct { uint8_t* bitmap; GFXglyph* glyph; uint16_t first, last; uint8_t yAdvance; } GFXfont;
class Adafruit_GFX {
 public:
  int16_t W,H,cx=0,cy=0; uint16_t tc=0; const GFXfont* font=nullptr; uint8_t tsize=1;
  Adafruit_GFX(int16_t w,int16_t h):W(w),H(h){}
  virtual ~Adafruit_GFX(){}
  virtual void drawPixel(int16_t x,int16_t y,uint16_t c)=0;
  int16_t width() const {return W;} int16_t height() const {return H;}
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c){for(int i=0;i<w;i++)drawPixel(x+i,y,c);}
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c){for(int i=0;i<h;i++)drawPixel(x,y+i,c);}
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)drawPixel(x+i,y+j,c);}
  void fillScreen(uint16_t c){fillRect(0,0,W,H,c);}
  void drawRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c){drawFastHLine(x,y,w,c);drawFastHLine(x,y+h-1,w,c);drawFastVLine(x,y,h,c);drawFastVLine(x+w-1,y,h,c);}
  void drawLine(int16_t x0,int16_t y0,int16_t x1,int16_t y1,uint16_t c){
    int16_t dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;
    for(;;){drawPixel(x0,y0,c);if(x0==x1&&y0==y1)break;int e2=2*err;if(e2>=dy){err+=dy;x0+=sx;}if(e2<=dx){err+=dx;y0+=sy;}}}
  void drawCircle(int16_t x0,int16_t y0,int16_t r,uint16_t c){int16_t f=1-r,dx=1,dy=-2*r,x=0,y=r;drawPixel(x0,y0+r,c);drawPixel(x0,y0-r,c);drawPixel(x0+r,y0,c);drawPixel(x0-r,y0,c);
    while(x<y){if(f>=0){y--;dy+=2;f+=dy;}x++;dx+=2;f+=dx;
      drawPixel(x0+x,y0+y,c);drawPixel(x0-x,y0+y,c);drawPixel(x0+x,y0-y,c);drawPixel(x0-x,y0-y,c);
      drawPixel(x0+y,y0+x,c);drawPixel(x0-y,y0+x,c);drawPixel(x0+y,y0-x,c);drawPixel(x0-y,y0-x,c);}}
  void fillCircle(int16_t x0,int16_t y0,int16_t r,uint16_t c){for(int y=-r;y<=r;y++){int h=(int)sqrt((double)(r*r-y*y));drawFastHLine(x0-h,y0+y,2*h+1,c);}}
  void fillTriangle(int16_t x0,int16_t y0,int16_t x1,int16_t y1,int16_t x2,int16_t y2,uint16_t c){
    int mnx=min(x0,min(x1,x2)),mxx=max(x0,max(x1,x2)),mny=min(y0,min(y1,y2)),mxy=max(y0,max(y1,y2));
    auto ed=[&](int ax,int ay,int bx,int by,int px,int py){return (bx-ax)*(py-ay)-(by-ay)*(px-ax);};
    for(int y=mny;y<=mxy;y++)for(int x=mnx;x<=mxx;x++){int a=ed(x0,y0,x1,y1,x,y),b=ed(x1,y1,x2,y2,x,y),d=ed(x2,y2,x0,y0,x,y);
      if((a>=0&&b>=0&&d>=0)||(a<=0&&b<=0&&d<=0))drawPixel(x,y,c);}}
  void drawTriangle(int16_t x0,int16_t y0,int16_t x1,int16_t y1,int16_t x2,int16_t y2,uint16_t c){drawLine(x0,y0,x1,y1,c);drawLine(x1,y1,x2,y2,c);drawLine(x2,y2,x0,y0,c);}
  void drawRoundRect(int16_t x,int16_t y,int16_t w,int16_t h,int16_t r,uint16_t c){drawRect(x,y,w,h,c);}
  void fillRoundRect(int16_t x,int16_t y,int16_t w,int16_t h,int16_t r,uint16_t c){
    fillRect(x+r,y,w-2*r,h,c);fillRect(x,y+r,w,h-2*r,c);
    for(int yy=0;yy<r;yy++)for(int xx=0;xx<r;xx++){int dx=r-xx-1,dy=r-yy-1;if(dx*dx+dy*dy<=r*r){drawPixel(x+xx,y+yy,c);drawPixel(x+w-1-xx,y+yy,c);drawPixel(x+xx,y+h-1-yy,c);drawPixel(x+w-1-xx,y+h-1-yy,c);}}}
  void drawBitmap(int16_t x,int16_t y,const uint8_t* bm,int16_t w,int16_t h,uint16_t c){int16_t bw=(w+7)/8;for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(pgm_read_byte(&bm[j*bw+i/8])&(128>>(i&7)))drawPixel(x+i,y+j,c);}
  void drawBitmap(int16_t x,int16_t y,const uint8_t* bm,int16_t w,int16_t h,uint16_t c,uint16_t bg){int16_t bw=(w+7)/8;for(int j=0;j<h;j++)for(int i=0;i<w;i++)drawPixel(x+i,y+j,(pgm_read_byte(&bm[j*bw+i/8])&(128>>(i&7)))?c:bg);}
  void setFont(const GFXfont* f=nullptr){font=f;} void setTextSize(uint8_t s){tsize=s;} void setTextColor(uint16_t c){tc=c;} void setTextColor(uint16_t c,uint16_t){tc=c;}
  void setCursor(int16_t x,int16_t y){cx=x;cy=y;} int16_t getCursorX() const {return cx;} int16_t getCursorY() const {return cy;}
  void setRotation(uint8_t){}
  size_t write(uint8_t ch){
    if(!font||!font->bitmap){cx+=6*tsize;return 1;}
    if(ch=='\n'||ch=='\r')return 1; if(ch<font->first||ch>font->last)return 1;
    const GFXglyph* g=&font->glyph[ch-font->first]; const uint8_t* bm=font->bitmap; uint16_t bo=g->bitmapOffset; uint8_t bits=0,bit=0;
    for(int yy=0;yy<g->height;yy++)for(int xx=0;xx<g->width;xx++){ if(!(bit++&7))bits=bm[bo++]; if(bits&0x80)drawPixel(cx+g->xOffset+xx,cy+g->yOffset+yy,tc); bits<<=1; }
    cx+=g->xAdvance; return 1; }
  void print(const String& s){for(char c:s.s)write((uint8_t)c);} void print(const char* s){for(;*s;s++)write(*s);} void print(char c){write(c);} void print(int v){print(String(v));}
  void println(const String& s){print(s);} 
  void getTextBounds(const String& str,int16_t x,int16_t y,int16_t* x1,int16_t* y1,uint16_t* w,uint16_t* h){
    int mnx=1<<20,mxx=-(1<<20),mny=1<<20,mxy=-(1<<20),px=x;
    for(char ch:str.s){ if(!font||!font->bitmap){px+=6;mnx=min(mnx,x);mxx=max(mxx,px);mny=min(mny,y);mxy=max(mxy,y+8);continue;}
      if((uint8_t)ch<font->first||(uint8_t)ch>font->last)continue; const GFXglyph* g=&font->glyph[ch-font->first];
      mnx=min(mnx,px+g->xOffset);mxx=max(mxx,px+g->xOffset+g->width);mny=min(mny,y+g->yOffset);mxy=max(mxy,y+g->yOffset+g->height);px+=g->xAdvance;}
    if(mnx>mxx){*x1=x;*y1=y;*w=0;*h=0;return;} *x1=mnx;*y1=mny;*w=mxx-mnx;*h=mxy-mny; }
};
