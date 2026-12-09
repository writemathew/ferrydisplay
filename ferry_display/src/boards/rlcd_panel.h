// Waveshare RLCD (ST7305) as a 400x300 1-bit drawing surface with the same calls the pages use on the
// e-paper (setFullWindow/setPartialWindow/firstPage/nextPage/powerOff): pages draw into a buffer, and
// nextPage() sends the whole frame to the panel through U8g2 (U8G2_ST7305_300X400, rotated to landscape).
#pragma once
#include "../../nb_gfx.h"
#ifndef GxEPD_BLACK
#define GxEPD_BLACK 0x0000
#define GxEPD_WHITE 0xFFFF
#endif
#ifndef SIM_HOST
#include <U8g2lib.h>
#endif
#define RLCD_DARK_IS_1 1         // U8g2 draw colour 1 = dark pixel (to verify on the panel; set 0 if the screen comes out inverted)

class RlcdPanel : public Adafruit_GFX {
 public:
  static const int W = 400, H = 300;
  uint8_t buf[W * H / 8];        // 1 bit per pixel, 1 = black
  RlcdPanel() : Adafruit_GFX(W, H) { memset(buf, 0, sizeof buf); }
  void drawPixel(int16_t x, int16_t y, uint16_t c) override {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t& b = buf[(y * W + x) >> 3]; uint8_t m = 0x80 >> (x & 7);
    if (c == GxEPD_BLACK) b |= m; else b &= ~m;
  }
  void fillScreen(uint16_t c) { memset(buf, c == GxEPD_BLACK ? 0xFF : 0x00, sizeof buf); }
  // e-paper style calls: windows don't matter here, every frame is sent whole and shows instantly
  void setFullWindow() {}
  void setPartialWindow(int, int, int, int) {}
  void firstPage() {}
  bool nextPage() { flush(); return false; }
  void powerOff() {}
  void hibernate() {}
#ifdef SIM_HOST
  void begin(int, int, int) {}
  void flush() {}
  void save(const char* fn) {
    FILE* f = fopen(fn, "w"); fprintf(f, "P1\n400 300\n");
    for (int i = 0; i < W * H; i++) { fputc((buf[i >> 3] & (0x80 >> (i & 7))) ? '1' : '0', f); fputc(i % W == W - 1 ? '\n' : ' ', f); }
    fclose(f);
  }
#else
  U8G2* u8g2 = nullptr;
  void begin(int cs, int dc, int rst) {
    u8g2 = new U8G2_ST7305_300X400_F_4W_HW_SPI(U8G2_R1, cs, dc, rst);   // R1 = 400x300 landscape
    u8g2->begin();
    u8g2->setBusClock(24000000);   // Waveshare's example rate; the ST7305 allows ~33 MHz
  }
  void flush() {
    if (!u8g2) return;
    u8g2->setDrawColor(RLCD_DARK_IS_1 ? 0 : 1); u8g2->drawBox(0, 0, W, H);   // background
    u8g2->setDrawColor(RLCD_DARK_IS_1 ? 1 : 0);
    for (int y = 0; y < H; y++)
      for (int xb = 0; xb < W / 8; xb++) {
        uint8_t v = buf[y * (W / 8) + xb]; if (!v) continue;
        for (int k = 0; k < 8; k++) if (v & (0x80 >> k)) u8g2->drawPixel(xb * 8 + k, y);
      }
    u8g2->sendBuffer();
  }
#endif
};
