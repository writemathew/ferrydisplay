// CrowPanel Advanced 10.1 ESP32-P4: 1024x600 colour frame. Native pages draw the whole frame (native_ui.h);
// the older 400x300 pages are drawn 1-bit here and enlarged by nativeMonoFlush() (flushHook).
// Hardware path NOT WRITTEN YET (2026-12-13): the panel is MIPI-DSI (EK79007 reported for board V1.2), backlight
// PWM on a GPIO, not the 5"'s STC8 helper chip. To write from Elecrow's V1.2 Arduino example once the unit is here.
#pragma once
#include "../../nb_gfx.h"
#ifndef GxEPD_BLACK
#define GxEPD_BLACK 0x0000
#define GxEPD_WHITE 0xFFFF
#endif
#ifndef SIM_HOST
#error "p4_10: the 10.1in hardware driver is not written yet (sim builds only). See BOARDS.md."
#endif

class P4Panel10 : public Adafruit_GFX {
 public:
  static const int OW = 1024, OH = 600;
  uint8_t buf[400 * 300 / 8];                   // older pages, 1 = black
  void (*stripPainter)() = nullptr;
  void (*flushHook)() = nullptr;                // native UI takes the finished 400x300 page
  inline int pageBit(int x, int y) const { if (x < 0 || y < 0 || x >= 400 || y >= 300) return 0; return (buf[(y * 400 + x) >> 3] >> (7 - (x & 7))) & 1; }
  P4Panel10() : Adafruit_GFX(400, 300) { memset(buf, 0, sizeof buf); }
  void drawPixel(int16_t x, int16_t y, uint16_t c) override {
    if (x < 0 || y < 0 || x >= 400 || y >= 300) return;
    uint8_t& b = buf[(y * 400 + x) >> 3]; uint8_t m = 0x80 >> (x & 7);
    if (c == GxEPD_BLACK) b |= m; else b &= ~m;
  }
  void fillScreen(uint16_t c) { memset(buf, c == GxEPD_BLACK ? 0xFF : 0, sizeof buf); }
  void setFullWindow() {}
  void setPartialWindow(int, int, int, int) {}
  void firstPage() {}
  bool nextPage() { if (flushHook) flushHook(); return false; }
  void powerOff() {}
  void hibernate() {}
  uint16_t* fb = nullptr;
  uint16_t* frame() { if (!fb) fb = new uint16_t[OW * OH]; return fb; }
  void pushFrame(const uint16_t*) {}
  void savePPM(const char* fn) {
    FILE* f = fopen(fn, "wb"); fprintf(f, "P6\n%d %d\n255\n", OW, OH);
    for (int i = 0; i < OW * OH; i++) { uint16_t c = fb[i]; fputc((c >> 11) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); }
    fclose(f);
  }
  void save(const char* fn) {                   // older page as a 400x300 PBM (sim checks)
    FILE* f = fopen(fn, "wb"); fprintf(f, "P4\n400 300\n"); fwrite(buf, 1, sizeof buf, f); fclose(f);
  }
  void begin() {}
  void flush() {}
  void backlight(int) {}
  int touchRead(int&, int&, int&, int&) { return 0; }
};
