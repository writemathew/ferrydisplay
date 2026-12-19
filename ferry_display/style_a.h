// Style A ("Gallery") drawing helpers: thin type, hairlines, outline icons. Header-only so the
// Arduino prototype generator never touches it. Included from ferry_display.ino after `display` exists.
#pragma once
#define BLK GxEPD_BLACK
#define WHT GxEPD_WHITE
#define DEG "\xB0"       // Latin-1 degree sign (fonts_a.h covers 32..183)
#define DOT "\xB7"       // middle dot

static inline int fAdv(const Fnt& F, char c) {
  uint8_t u = (uint8_t)c;
  if (u < F.f->first || u > F.f->last) return 0;
  return F.f->glyph[u - F.f->first].xAdvance;
}
static inline int tw(const Fnt& F, const String& s, int track = 0) {
  int w = 0; unsigned n = s.length();
  for (unsigned i = 0; i < n; i++) w += fAdv(F, s.charAt(i)) + track;
  return n ? w - track : 0;
}
// Draw text with its baseline at 'base'. al: 'l','m','r'. track = extra px between letters.
static inline int txb(int x, int base, const String& s, const Fnt& F, char al = 'l', int track = 0, uint16_t col = BLK) {
  display.setFont(F.f); display.setTextColor(col);
  int w = tw(F, s, track);
  if (al == 'r') x -= w; else if (al == 'm') x -= w / 2;
  if (track == 0) { display.setCursor(x, base); display.print(s); }
  else for (unsigned i = 0; i < s.length(); i++) { display.setCursor(x, base); display.write((uint8_t)s.charAt(i)); x += fAdv(F, s.charAt(i)) + track; }
  return w;
}
// Same, but y is the top of the ascender line (matches the PIL mockups).
static inline int tx(int x, int top, const String& s, const Fnt& F, char al = 'l', int track = 0, uint16_t col = BLK) {
  return txb(x, top + F.asc, s, F, al, track, col);
}
static inline String upper(String s) { s.toUpperCase(); return s; }
// Text that fits in maxW, with ".." if shortened.
static inline String fitText(const String& s, const Fnt& F, int maxW) {
  if (tw(F, s) <= maxW) return s;
  String t = s;
  while (t.length() > 1 && tw(F, t + "..") > maxW) t.remove(t.length() - 1);
  return t + "..";
}
static inline void hline(int x0, int x1, int y) { display.drawFastHLine(x0, y, x1 - x0, BLK); }
static inline void vline(int x, int y0, int y1) { display.drawFastVLine(x, y0, y1 - y0, BLK); }
static inline void dashLine(int x0, int y0, int x1, int y1, int on, int off) {
  float L = hypotf(x1 - x0, y1 - y0); if (L < 1) return;
  for (float t = 0; t < L; t += on + off) {
    float a = t / L, b = min(t + on, L) / L;
    display.drawLine(x0 + (x1 - x0) * a, y0 + (y1 - y0) * a, x0 + (x1 - x0) * b, y0 + (y1 - y0) * b, BLK);
  }
}
// Inside a page (MENU, 2026-12-14): the header turns black and its right side lists the keys.
extern bool navInside; String navHint();
extern bool wifiUpUI; extern bool noWifiIcon;   // no icon on the welcome and setup screens
// Wi-Fi icon 15 x 11, x = left edge, y = top; crossed out when down (2026-12-18)
static inline void wifiIconA(int x, int y, bool up, uint16_t c) {
  int cx = x + 7, cy = y + 10;
  for (int r = 3; r <= 10; r += 3.5f)
    for (int a = -50; a <= 50; a += 4) { float t = a * 0.01745f; display.drawPixel(cx + lroundf(sinf(t) * r), cy - lroundf(cosf(t) * r), c); }
  display.fillRect(cx - 1, cy - 1, 3, 2, c);
  if (!up) { display.drawLine(x, y, x + 14, y + 11, c); display.drawLine(x + 1, y, x + 15, y + 11, c); }
}
static inline void udArrows(int x, int y, uint16_t c) {            // small up and down triangles, x = left edge
  display.fillTriangle(x, y + 4, x + 6, y + 4, x + 3, y, c); display.fillTriangle(x + 9, y, x + 15, y, x + 12, y + 4, c);
}
static inline void hdrA(const String& left, const String& right) {
  if (!navInside) { tx(12, 7, left, F_LAB, 'l', 1); int rw = tx(388, 7, right, F_LAB, 'r', 1); if (!noWifiIcon) wifiIconA(388 - rw - 22, 5, wifiUpUI, BLK); hline(12, 388, 19); return; }
  String h = navHint(); int hw = tw(F_LAB, h, 1), ax = 388 - hw - 22;
  display.fillRect(0, 0, 400, 20, BLK);
  String l = left; while (l.length() > 1 && tw(F_LAB, l, 1) > ax - 22) l.remove(l.length() - 1);
  tx(12, 7, l, F_LAB, 'l', 1, WHT); udArrows(ax, 8, WHT); tx(388, 7, h, F_LAB, 'r', 1, WHT);
}
static inline void ring(int cx, int cy, int r) { display.drawCircle(cx, cy, r, BLK); }
// Degree ring placed after digits that end at x (for numbers drawn with the big fonts).
static inline void degRing(int x, int top, const Fnt& F) {
  int r = max(2, F.px / 9), capTop = top + F.asc - (int)(F.px * 0.73f);
  for (int k = 0; k < (F.px > 60 ? 2 : 1); k++) display.drawCircle(x + r + 1, capTop + r + 1, r - k, BLK);
}
// "47" + degree ring, left/mid/right aligned on x.
static inline void tempText(int x, int top, int v, const Fnt& F, char al) {
  String s = String(v); int w = tw(F, s) + max(2, F.px / 9) * 2 + 3;
  int x0 = al == 'r' ? x - w : al == 'm' ? x - w / 2 : x;
  tx(x0, top, s, F, 'l'); degRing(x0 + tw(F, s), top, F);
}
static inline void triDown(int cx, int cy, int s) { display.fillTriangle(cx - s, cy - s / 2, cx + s, cy - s / 2, cx, cy + s, BLK); }
static inline void triUp(int cx, int cy, int s) { display.fillTriangle(cx - s, cy + s / 2, cx + s, cy + s / 2, cx, cy - s, BLK); }

// ---------- weather icons: outline union of circles, same shapes as the mockups ----------
enum { IC_SUN, IC_CLOUD, IC_RAIN, IC_BOLT, IC_PART, IC_PCRAIN, IC_MOON, IC_FOG, IC_SNOW };
static inline void cloudU(int x, int y, float s, float dx, float dy, float k, float grow, uint16_t col) {
  // unit-square cloud centred about the icon box at (x,y) size s; k scales about the centre
  auto C = [&](float cx, float cy, float r) {
    display.fillCircle(x + ((cx - .5f) * k + .5f + dx) * s, y + ((cy - .5f) * k + .5f + dy) * s, max(1.0f, r * k * s + grow), col);
  };
  C(.28f, .60f, .12f); C(.72f, .60f, .12f); C(.48f, .46f, .20f); C(.67f, .52f, .13f);
  float x0 = ((.28f - .5f) * k + .5f + dx) * s, x1 = ((.72f - .5f) * k + .5f + dx) * s;
  float y0 = ((.48f - .5f) * k + .5f + dy) * s, y1 = ((.72f - .5f) * k + .5f + dy) * s;
  display.fillRect(x + x0, y + y0 - grow, x1 - x0, (y1 - y0) + 2 * grow, col);
}
static inline void cloudOutline(int x, int y, float s, float dx, float dy, float k, float t) {
  cloudU(x, y, s, dx, dy, k, t / 2, BLK); cloudU(x, y, s, dx, dy, k, -t / 2, WHT);
}
static inline void sunRays(int cx, int cy, float r0, float r1, int t) {
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    for (int o = 0; o < t; o++)
      display.drawLine(cx + cosf(a) * r0 + o, cy + sinf(a) * r0, cx + cosf(a) * r1 + o, cy + sinf(a) * r1, BLK);
  }
}
static inline void iconA(int kind, int cx, int cy, int sz) {
  int x = cx - sz / 2, y = cy - sz / 2; float s = sz; float t = sz >= 60 ? 2 : 1;
  int ti = (int)t;
  switch (kind) {
    case IC_SUN:
      display.fillCircle(cx, cy, .2f * s + t / 2, BLK); display.fillCircle(cx, cy, .2f * s - t / 2, WHT);
      sunRays(cx, cy, .31f * s, .46f * s, ti); break;
    case IC_CLOUD: cloudOutline(x, y, s, 0, .02f, 1, t); break;
    case IC_RAIN: case IC_BOLT: case IC_SNOW:
      cloudOutline(x, y, s, 0, -.14f, 1, t);
      if (kind == IC_RAIN) for (int i = 0; i < 3; i++) { float rx = x + (.36f + i * .14f) * s; for (int o = 0; o < ti; o++) display.drawLine(rx + .04f * s + o, y + .74f * s, rx - .03f * s + o, y + .92f * s, BLK); }
      else if (kind == IC_SNOW) for (int i = 0; i < 3; i++) display.fillCircle(x + (.36f + i * .14f) * s, y + .84f * s, max(1.0f, s / 28), BLK);
      else { float bx[6] = {.54f, .40f, .50f, .44f, .64f, .53f}, by[6] = {.62f, .84f, .84f, .99f, .74f, .74f};
        for (int i = 0; i < 6; i++) { int j = (i + 1) % 6; display.drawLine(x + bx[i] * s, y + by[i] * s, x + bx[j] * s, y + by[j] * s, BLK); } }
      break;
    case IC_PART: case IC_PCRAIN: {
      int sx = x + .36f * s, sy = y + (kind == IC_PART ? .34f : .30f) * s;
      display.fillCircle(sx, sy, .15f * s + t / 2, BLK); display.fillCircle(sx, sy, .15f * s - t / 2, WHT);
      sunRays(sx, sy, .23f * s, .33f * s, ti);
      float dy = kind == IC_PART ? .10f : .02f;
      cloudU(x, y, s, .04f, dy, .9f, 2 + t / 2, WHT);                // halo hides the sun behind the cloud
      cloudOutline(x, y, s, .04f, dy, .9f, t);
      if (kind == IC_PCRAIN) for (int i = 0; i < 3; i++) { float rx = x + (.42f + i * .14f) * s; display.drawLine(rx + .04f * s, y + .80f * s, rx - .02f * s, y + .94f * s, BLK); }
      break; }
    case IC_MOON: {
      float R = .30f * s, R2 = .26f * s, ox = .14f * s, oy = -.08f * s;
      for (int a = 0; a < 720; a++) {                                  // crescent outline = outer arc + inner arc
        float an = a * PI / 360, px = cosf(an) * R, py = sinf(an) * R;
        if (hypotf(px - ox, py - oy) > R2) display.drawPixel(cx + px, cy + py, BLK);
        float qx = ox + cosf(an) * R2, qy = oy + sinf(an) * R2;
        if (hypotf(qx, qy) < R) display.drawPixel(cx + qx, cy + qy, BLK);
      }
      break; }
    case IC_FOG:
      for (int i = 0; i < 4; i++) display.drawFastHLine(x + .15f * s + (i % 2) * .08f * s, y + (.3f + i * .13f) * s, .62f * s, BLK);
      break;
  }
}
static inline int wmoKind(int c, bool night) {
  if (c == 0) return night ? IC_MOON : IC_SUN;
  if (c <= 2) return night ? IC_CLOUD : IC_PART;
  if (c == 3) return IC_CLOUD;
  if (c == 45 || c == 48) return IC_FOG;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return IC_SNOW;
  if (c >= 95) return IC_BOLT;
  if (!night && (c == 80 || c == 81 || c == 61)) return IC_PCRAIN;
  return IC_RAIN;
}

// Moon with lit part white, dark part black (age: 0 new .. 0.5 full .. 1 new).
static inline void moonDisc(int cx, int cy, int r, float age, int w) {
  float k = cosf(2 * PI * age);
  for (int y = -r; y <= r; y++) {
    int half = (int)sqrtf((float)(r * r - y * y)), term = (int)(k * half);
    for (int x = -half; x <= half; x++) {
      bool lit = age < 0.5f ? (x >= term) : (x <= -term);
      if (!lit) display.drawPixel(cx + x, cy + y, BLK);
    }
  }
  for (int i = 0; i < w; i++) display.drawCircle(cx, cy, r - i, BLK);
}
// Cancer: two comma arcs with rings, thin line (w px).
static inline void cancerGlyph(int cx, int cy, int sz, int w) {
  for (int sg = -1; sg <= 1; sg += 2) {
    float px = 0, py = 0; bool first = true;
    for (int i = 0; i <= 50; i++) {
      float t = PI * (1.20f + 0.78f * i / 50);
      float X = cx + sg * (0.02f + .44f * cosf(t)) * sz, Y = cy + sg * (0.12f + .34f * sinf(t)) * sz;
      if (!first) for (int o = 0; o < w; o++) { display.drawLine(px, py + o, X, Y + o, BLK); display.drawLine(px + o, py, X + o, Y, BLK); }
      px = X; py = Y; first = false;
    }
    int ccx = cx + sg * (-0.27f * sz), ccy = cy + sg * (0.11f * sz), r = .14f * sz;
    display.fillCircle(ccx, ccy, r, WHT);
    for (int o = 0; o < w; o++) display.drawCircle(ccx, ccy, r - o, BLK);
  }
}
