// Native colour drawing for the 800x480 P4 screen (BOARD_NATIVE): an RGB565 frame in PSRAM, anti-aliased text
// (native_fonts.h), anti-aliased circles, round rects, thick lines and polygons. Pages draw into NC, then
// nativePush() sends the frame to the panel.
#pragma once
#include <Arduino.h>
#include "native_fonts.h"
#include "wsf_maps.h"

#define NB_RGB(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
// palette (from the approved mockups, 2026-12-07)
#define C_BG     NB_RGB(0x0B, 0x17, 0x24)
#define C_BAR    NB_RGB(0x08, 0x11, 0x1B)
#define C_RULE   NB_RGB(0x22, 0x36, 0x4A)
#define C_TEXT   NB_RGB(0xEA, 0xF1, 0xF7)
#define C_SOFT   NB_RGB(0xC6, 0xD4, 0xE1)
#define C_DIM    NB_RGB(0x9F, 0xB3, 0xC6)
#define C_FAINT  NB_RGB(0x5F, 0x74, 0x88)
#define C_TAB    NB_RGB(0x8D, 0xA2, 0xB6)
#define C_SEL    NB_RGB(0x16, 0x32, 0x4D)
#define C_CHIP   NB_RGB(0x13, 0x26, 0x3A)
#define C_EDGE   NB_RGB(0x3B, 0x56, 0x70)
#define C_ACCENT NB_RGB(0x7F, 0xD1, 0xFF)
#define C_RAIN   NB_RGB(0x5D, 0xB8, 0xFF)
#define C_LATE   NB_RGB(0xFF, 0x9F, 0x43)
#define C_LATE2  NB_RGB(0xFF, 0xC5, 0x8C)
#define C_SUN    NB_RGB(0xFF, 0xC8, 0x57)
#define C_MOON   NB_RGB(0xE8, 0xE2, 0xC8)
#define C_LAND   NB_RGB(0x1C, 0x2C, 0x3C)
#define C_WATER  NB_RGB(0x0E, 0x22, 0x36)
#define C_SHORE  NB_RGB(0x2D, 0x43, 0x57)
#define C_ROUTE  NB_RGB(0x5F, 0x7F, 0x9C)
#define C_TIDE   NB_RGB(0x13, 0x40, 0x6A)
#define C_CLOUD  NB_RGB(0xC9, 0xD6, 0xE3)
#define C_VIOLET NB_RGB(0xC9, 0xB6, 0xFF)
#define C_DARKTX NB_RGB(0x1A, 0x0E, 0x02)

#ifndef NB_W
#define NB_W 800                                    // native screen size, set by the board file (10.1": 1024x600)
#define NB_H 480
#endif
const int SW = NB_W, SH = NB_H;
const int DX = SW - 800, DY = SH - 480;             // extra room over the 5" layout (0 on the 5")
const int TAB_Y = SH - 46, HDR_H = 40;              // page tabs along the bottom, header strip at the top

struct NCanvas {
  static const int W = SW, H = SH;
  uint16_t* fb = nullptr;
  int cx0 = 0, cy0 = 0, cx1 = W, cy1 = H;            // clip

  void clip(int x0, int y0, int x1, int y1) { cx0 = max(0, x0); cy0 = max(0, y0); cx1 = min(W, x1); cy1 = min(H, y1); }
  void noClip() { cx0 = 0; cy0 = 0; cx1 = W; cy1 = H; }
  static inline uint16_t mix(uint16_t a, uint16_t b, int t) {          // a over b, t = 0..256
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)((((ar * t + br * (256 - t)) >> 8) << 11) | (((ag * t + bg * (256 - t)) >> 8) << 5) | ((ab * t + bb * (256 - t)) >> 8));
  }
  inline void px(int x, int y, uint16_t c) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) fb[y * W + x] = c; }
  inline void blend(int x, int y, uint16_t c, int t) {               // t 0..256
    if (t <= 0 || x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
    uint16_t& d = fb[y * W + x]; d = t >= 256 ? c : mix(c, d, t);
  }
  void fill(int x, int y, int w, int h, uint16_t c) {
    int x0 = max(x, cx0), y0 = max(y, cy0), x1 = min(x + w, cx1), y1 = min(y + h, cy1);
    for (int yy = y0; yy < y1; yy++) { uint16_t* p = fb + yy * W + x0; for (int xx = x0; xx < x1; xx++) *p++ = c; }
  }
  void clear(uint16_t c) { noClip(); fill(0, 0, W, H, c); }
  void hline(int x0, int x1, int y, uint16_t c) { fill(x0, y, x1 - x0, 1, c); }
  void vline(int x, int y0, int y1, uint16_t c) { fill(x, y0, 1, y1 - y0, c); }
  // anti-aliased filled circle (fractional centre and radius allowed)
  void disc(float cx, float cy, float r, uint16_t c) {
    for (int y = (int)floorf(cy - r - 1); y <= (int)ceilf(cy + r + 1); y++)
      for (int x = (int)floorf(cx - r - 1); x <= (int)ceilf(cx + r + 1); x++) {
        float d = r + 0.5f - hypotf(x + 0.5f - cx, y + 0.5f - cy);
        if (d > 0) blend(x, y, c, d >= 1 ? 256 : (int)(d * 256));
      }
  }
  void ring(float cx, float cy, float r, float wdt, uint16_t c) {    // circle outline, wdt px wide
    for (int y = (int)floorf(cy - r - wdt); y <= (int)ceilf(cy + r + wdt); y++)
      for (int x = (int)floorf(cx - r - wdt); x <= (int)ceilf(cx + r + wdt); x++) {
        float d = wdt / 2 + 0.5f - fabsf(hypotf(x + 0.5f - cx, y + 0.5f - cy) - r);
        if (d > 0) blend(x, y, c, d >= 1 ? 256 : (int)(d * 256));
      }
  }
  // round rect, anti-aliased corners; outline when edge > 0 (inside the box)
  void rrect(int x, int y, int w, int h, int r, uint16_t c) {
    r = min(r, min(w, h) / 2);
    fill(x + r, y, w - 2 * r, h, c); fill(x, y + r, r, h - 2 * r, c); fill(x + w - r, y + r, r, h - 2 * r, c);
    for (int k = 0; k < 4; k++) {
      float ccx = (k & 1) ? x + w - r : x + r, ccy = (k & 2) ? y + h - r : y + r;
      int bx = (k & 1) ? x + w - r : x, by = (k & 2) ? y + h - r : y;
      for (int yy = by; yy < by + r; yy++) for (int xx = bx; xx < bx + r; xx++) {
        float d = r + 0.5f - hypotf(xx + 0.5f - ccx, yy + 0.5f - ccy);
        if (d > 0) blend(xx, yy, c, d >= 1 ? 256 : (int)(d * 256));
      }
    }
  }
  void rrectLine(int x, int y, int w, int h, int r, uint16_t c, uint16_t inside) { rrect(x, y, w, h, r, c); rrect(x + 1, y + 1, w - 2, h - 2, max(0, r - 1), inside); }
  // thick anti-aliased line with round ends
  void line(float x0, float y0, float x1, float y1, float wdt, uint16_t c) {
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy, hw = wdt / 2;
    for (int y = (int)floorf(min(y0, y1) - hw - 1); y <= (int)ceilf(max(y0, y1) + hw + 1); y++)
      for (int x = (int)floorf(min(x0, x1) - hw - 1); x <= (int)ceilf(max(x0, x1) + hw + 1); x++) {
        float px_ = x + 0.5f, py_ = y + 0.5f, t = L2 > 0 ? constrain(((px_ - x0) * dx + (py_ - y0) * dy) / L2, 0.0f, 1.0f) : 0;
        float d = hw + 0.5f - hypotf(px_ - (x0 + t * dx), py_ - (y0 + t * dy));
        if (d > 0) blend(x, y, c, d >= 1 ? 256 : (int)(d * 256));
      }
  }
  // tapered, fading stroke (wind streaks): width w0->w1 and opacity a0->a1 (0..256) from (x0,y0) to (x1,y1)
  void streak(float x0, float y0, float x1, float y1, float w0, float w1, uint16_t c, int a0, int a1) {
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy, hw = max(w0, w1) / 2;
    for (int y = (int)floorf(min(y0, y1) - hw - 1); y <= (int)ceilf(max(y0, y1) + hw + 1); y++)
      for (int x = (int)floorf(min(x0, x1) - hw - 1); x <= (int)ceilf(max(x0, x1) + hw + 1); x++) {
        float px_ = x + 0.5f, py_ = y + 0.5f, t = L2 > 0 ? constrain(((px_ - x0) * dx + (py_ - y0) * dy) / L2, 0.0f, 1.0f) : 0;
        float d = (w0 + (w1 - w0) * t) / 2 + 0.5f - hypotf(px_ - (x0 + t * dx), py_ - (y0 + t * dy));
        if (d > 0) blend(x, y, c, (int)((d >= 1 ? 1.0f : d) * (a0 + (a1 - a0) * t)));
      }
  }
  // wind mark: tapered fading tail plus a small open chevron at the head (so it doesn't read as rain)
  void windMark(float x, float y, float ang, float L, uint16_t c, int hi) {
    float dx = cosf(ang), dy = sinf(ang), hx = x + dx * L / 2, hy = y + dy * L / 2;
    streak(x - dx * L / 2, y - dy * L / 2, hx, hy, 0.4f, 1.8f, c, 0, hi);
    const float k = 5.0f;                                            // chevron arm length
    streak(hx, hy, hx - dx * k - dy * k * 0.8f, hy - dy * k + dx * k * 0.8f, 1.6f, 1.6f, c, hi, hi);
    streak(hx, hy, hx - dx * k + dy * k * 0.8f, hy - dy * k - dx * k * 0.8f, 1.6f, 1.6f, c, hi, hi);
  }
  // polygon, anti-aliased by 4x4 supersampling (small shapes: boats, arrows, icons)
  void poly(const float* xs, const float* ys, int n, uint16_t c) {
    float ya = 1e9, yb = -1e9, xa = 1e9, xb = -1e9;
    for (int i = 0; i < n; i++) { ya = min(ya, ys[i]); yb = max(yb, ys[i]); xa = min(xa, xs[i]); xb = max(xb, xs[i]); }
    int X0 = (int)floorf(xa), X1 = (int)ceilf(xb), Y0 = (int)floorf(ya), Y1 = (int)ceilf(yb);
    if (X1 - X0 > SW + 100 || Y1 - Y0 > SH + 20) return;
    static uint8_t cov[SW + 100];
    for (int y = Y0; y <= Y1; y++) {
      memset(cov, 0, X1 - X0 + 2);
      for (int s = 0; s < 4; s++) {
        float sy = y + 0.125f + s * 0.25f, xi[16]; int k = 0;
        for (int i = 0, j = n - 1; i < n; j = i++)
          if ((ys[i] > sy) != (ys[j] > sy) && k < 16) xi[k++] = xs[i] + (sy - ys[i]) * (xs[j] - xs[i]) / (ys[j] - ys[i]);
        for (int a = 1; a < k; a++) for (int b = a; b > 0 && xi[b - 1] > xi[b]; b--) { float t = xi[b]; xi[b] = xi[b - 1]; xi[b - 1] = t; }
        for (int a = 0; a + 1 < k; a += 2)
          for (int q = 0; q < 4; q++) {
            float o = q * 0.25f + 0.125f;
            int xs0 = (int)ceilf(xi[a] - o), xs1 = (int)floorf(xi[a + 1] - o - 1e-4f);
            for (int x = max(xs0, X0); x <= min(xs1, X1); x++) cov[x - X0]++;
          }
      }
      for (int x = X0; x <= X1; x++) if (cov[x - X0]) blend(x, y, c, cov[x - X0] * 16);
    }
  }
  void tri(float ax, float ay, float bx, float by, float cx_, float cy_, uint16_t c) { float xs[3] = {ax, bx, cx_}, ys[3] = {ay, by, cy_}; poly(xs, ys, 3, c); }

  // ---------- text ----------
  static const AAGlyph* glyph(const AAFont& f, uint16_t cp) {
    int lo = 0, hi = f.n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (f.cp[m] == cp) return &f.g[m]; if (f.cp[m] < cp) lo = m + 1; else hi = m - 1; }
    return nullptr;
  }
  static uint16_t nextCp(const char*& s) {           // UTF-8 decode (1 to 3 bytes)
    uint8_t c = *s++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0 && *s) return ((c & 0x1F) << 6) | (*s++ & 0x3F);
    if ((c & 0xF0) == 0xE0 && s[0] && s[1]) { uint16_t v = ((c & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F); s += 2; return v; }
    return '?';
  }
  static int width(const AAFont& f, const char* s, int track = 0) {
    int w = 0, n = 0;
    while (*s) { const AAGlyph* g = glyph(f, nextCp(s)); if (!g) g = glyph(f, '?'); if (g) { w += g->adv + track; n++; } }
    return n ? w - track : 0;
  }
  static int width(const AAFont& f, const String& s, int track = 0) { return width(f, s.c_str(), track); }
  // draw at baseline y; align 'l', 'm' (centre) or 'r'; track = extra px between letters. Returns the width.
  int text(int x, int y, const char* s, const AAFont& f, uint16_t c, char align = 'l', int track = 0) {
    int w = width(f, s, track);
    if (align == 'm') x -= w / 2; else if (align == 'r') x -= w;
    int pen = x;
    while (*s) {
      uint16_t cp = nextCp(s); const AAGlyph* g = glyph(f, cp); if (!g) g = glyph(f, '?'); if (!g) continue;
      const uint8_t* b = f.bits; uint32_t o = g->off;
      for (int yy = 0; yy < g->h; yy++) for (int xx = 0; xx < g->w; xx++, o++) {
        uint8_t v = (b[o >> 1] >> ((o & 1) ? 0 : 4)) & 15;
        if (v) blend(pen + g->xo + xx, y + g->yo + yy, c, v == 15 ? 256 : v * 17);
      }
      pen += g->adv + track;
    }
    return w;
  }
  int text(int x, int y, const String& s, const AAFont& f, uint16_t c, char align = 'l', int track = 0) { return text(x, y, s.c_str(), f, c, align, track); }
};
extern NCanvas NC;

// hit areas for touch, set while a native page draws (action ids below)
struct LScale { float lo, hi, step; const uint32_t* c; int n; const char* unit; };   // rain-map colour layer scale
enum { HA_NONE, HA_ROUTE0 = 10, HA_VOICE = 30, HA_MOTIVATE, HA_DEMOTIVATE, HA_TAB0 = 40, HA_MGR_UP = 60, HA_MGR_DOWN, HA_MGR_SHOW, HA_MGR_MOVE, HA_MGR_SAVE,
       HA_HOUR0 = 70, HA_ROW0 = 80, HA_RZOOM0 = 96, HA_ALLROUTES = 99, HA_FROUTE0 = 100, HA_LAYER0 = 120, HA_BOAT0 = 130, HA_CARDX = 140, HA_GEAR = 141, HA_FCVIEW0 = 142, HA_DAY0 = 150, HA_REC0 = 190 };   // HA_REC0..+63: recipes page (znative_recipes.ino)
// screen position of a map view placed at (x0, y0)
struct VXf { const WsfView* v; int x0, y0; float x(float lon) const { return x0 + (lon - v->lon0) * v->kx; } float y(float lat) const { return y0 + (v->lat1 - lat) * v->ky; } };
struct HitArea { int16_t x, y, w, h; uint8_t act; };
