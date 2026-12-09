// CrowPanel Advance 5.0 ESP32-P4: the shared 400x300 pages drawn into the middle of a 500x300 1-bit
// canvas, with 50-unit touch strips either side, then scaled 1.6x (with smoothing) to the 800x480 colour
// panel. Pages call the same functions as on the e-paper; nextPage() sends the frame.
#pragma once
#include "../../nb_gfx.h"
#ifndef GxEPD_BLACK
#define GxEPD_BLACK 0x0000
#define GxEPD_WHITE 0xFFFF
#endif
#ifndef SIM_HOST
#include "esp_display_panel.hpp"
#include "driver/i2c.h"
#include "esp_heap_caps.h"
#endif

class P4Panel : public Adafruit_GFX {
 public:
  static const int CW = 500, CH = 300;          // canvas (logical), 1.6x = 800x480
  static const int OW = 800, OH = 480;
  static const int PAGE_X = 50;                 // pages are 400x300 starting here
  uint8_t buf[CW * CH / 8];                     // 1 = black
  int ox = PAGE_X;                              // drawing offset: PAGE_X for pages, 0 for the strips
  void (*stripPainter)() = nullptr;             // set by the sketch: draws the touch strips each frame
  void (*flushHook)() = nullptr;                // native UI: takes the finished 400x300 page instead of compose()
  inline int pageBit(int x, int y) const { if (x < 0 || y < 0 || x >= 400 || y >= 300) return 0; return pxAt(x + PAGE_X, y); }
  P4Panel() : Adafruit_GFX(400, 300) { memset(buf, 0, sizeof buf); }

  void drawPixel(int16_t x, int16_t y, uint16_t c) override {
    x += ox;
    if (x < 0 || y < 0 || x >= CW || y >= CH) return;
    uint8_t& b = buf[(y * CW + x) >> 3]; uint8_t m = 0x80 >> (x & 7);
    if (c == GxEPD_BLACK) b |= m; else b &= ~m;
  }
  void fillScreen(uint16_t c) {                 // clears the page area only
    for (int y = 0; y < CH; y++) for (int x = PAGE_X; x < PAGE_X + 400; x++) drawPixel(x - ox, y, c);
  }
  void setFullWindow() {}
  void setPartialWindow(int, int, int, int) {}
  void firstPage() {}
  bool nextPage() { if (flushHook) { flushHook(); return false; } if (stripPainter) { int o = ox; ox = 0; stripPainter(); ox = o; } flush(); return false; }
  void powerOff() {}
  void hibernate() {}

  // 500x300 bits -> 800x480 RGB565, each output pixel shaded by how much of it the black source pixels cover
  void compose(uint16_t* out) {
    static int8_t sx[OW], wx[OW], sy[OH], wy[OH];
    static bool ready = false;
    if (!ready) {
      for (int o = 0; o < OW; o++) { int a = o * 5 / 8; sx[o] = 0; int w = min(o * 5 + 5, a * 8 + 8) - o * 5; wx[o] = w; }
      for (int o = 0; o < OH; o++) { int a = o * 5 / 8; int w = min(o * 5 + 5, a * 8 + 8) - o * 5; wy[o] = w; }
      ready = true;
    }
    static uint16_t grey[26];
    for (int c = 0; c <= 25; c++) { int v = 255 - c * 255 / 25; grey[c] = ((v >> 3) << 11) | ((v >> 2) << 5) | (v >> 3); }
    for (int oy = 0; oy < OH; oy++) {
      int ay = oy * 5 / 8, w0y = wy[oy], w1y = 5 - w0y;
      for (int ox2 = 0; ox2 < OW; ox2++) {
        int ax = ox2 * 5 / 8, w0x = wx[ox2], w1x = 5 - w0x;
        int c = pxAt(ax, ay) * w0x * w0y;
        if (w1x) c += pxAt(ax + 1, ay) * w1x * w0y;
        if (w1y) { c += pxAt(ax, ay + 1) * w0x * w1y; if (w1x) c += pxAt(ax + 1, ay + 1) * w1x * w1y; }
        out[oy * OW + ox2] = grey[c];
      }
    }
  }
  inline int pxAt(int x, int y) const { if (x >= CW || y >= CH) return 0; return (buf[(y * CW + x) >> 3] >> (7 - (x & 7))) & 1; }

#ifdef SIM_HOST
  uint16_t* fb = nullptr;
  uint16_t* frame() { if (!fb) fb = new uint16_t[OW * OH]; return fb; }
  void pushFrame(const uint16_t*) {}
  void savePPM(const char* fn) {                // colour frame (native pages) as a PPM
    FILE* f = fopen(fn, "wb"); fprintf(f, "P6\n%d %d\n255\n", OW, OH);
    for (int i = 0; i < OW * OH; i++) { uint16_t c = fb[i]; fputc((c >> 11) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); }
    fclose(f);
  }
  void begin() {}
  void flush() {}
  void backlight(int) {}
  bool touchRead(int&, int&, int&, int&) { return false; }
  void save(const char* fn) {                   // writes the composed 800x480 frame as a grey PGM
    frame();
    compose(fb);
    FILE* f = fopen(fn, "wb"); fprintf(f, "P5\n%d %d\n255\n", OW, OH);
    for (int i = 0; i < OW * OH; i++) fputc((fb[i] >> 11) * 255 / 31, f);
    fclose(f);
  }
#else
  esp_panel::board::Board* board = nullptr;
  uint16_t* fb = nullptr;
  void begin() {
    Serial.println("p4: panel init"); Serial.flush();
    board = new esp_panel::board::Board();
    if (!board->init()) { Serial.println("p4: panel init FAILED"); Serial.flush(); }
    Serial.println("p4: panel begin"); Serial.flush();
    if (!board->begin()) { Serial.println("p4: panel begin FAILED"); Serial.flush(); }   // RGB panel + GT911 touch + I2C bus
    fb = (uint16_t*)heap_caps_malloc(OW * OH * 2, MALLOC_CAP_SPIRAM);
    Serial.printf("p4: frame buffer %s, free PSRAM %u\n", fb ? "ok" : "FAILED", (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM)); Serial.flush();
  }
  // Backlight lives on the board's STC8 helper chip (I2C 0x2F, PWM register 0x20, 0-100).
  void backlight(int pct) { Serial.println("p4: backlight"); Serial.flush(); uint8_t b[2] = {0x20, (uint8_t)constrain(pct, 0, 100)}; i2c_master_write_to_device(I2C_NUM_0, 0x2F, b, 2, 100 / portTICK_PERIOD_MS); }
  void flush() {
    if (!board || !fb) return;
    compose(fb);
    board->getLCD()->drawBitmap(0, 0, OW, OH, (const uint8_t*)fb);
  }
  uint16_t* frame() { return fb; }
  void pushFrame(const uint16_t* buf) { if (board && buf) board->getLCD()->drawBitmap(0, 0, OW, OH, (const uint8_t*)buf); }
  // Up to two touch points in 800x480 panel coordinates; returns the number touching.
  int touchRead(int& x1, int& y1, int& x2, int& y2) {
    if (!board || !board->getTouch()) return 0;
    esp_panel::drivers::TouchPoint p[2];
    int n = board->getTouch()->readPoints(p, 2, 0);
    if (n > 0) { x1 = p[0].x; y1 = p[0].y; }
    if (n > 1) { x2 = p[1].x; y2 = p[1].y; }
    return n < 0 ? 0 : n;
  }
#endif
};
