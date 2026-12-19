// (named z... so the IDE puts it after the files whose globals it uses)
// Native colour pages for the 800x480 P4 screen (BOARD_NATIVE), following Mat's approved mockups
// ("Next Boat — P4 colour pages", 2026-12-07): dark navy, page tabs along the bottom, touch buttons.
// Ferry, Sailings, Weather, Tides, Today (on-device horoscope) and Quote are drawn here at full resolution.
// Every other screen (Rain, Calendar, older pages, page manager, setup) is the 400x300 page enlarged 1.4x
// into the space above the tabs.
#if BOARD_NATIVE
NCanvas NC;
// declared up here: a hand-written prototype stops the IDE generating one, so it must come before the first use (2026-12-08)
static String fitN(const String& s, const AAFont& f, int w);
HitArea hits[40]; int nHits = 0;
static int16_t nameBox[12][4]; static int nNames = 0;              // map labels placed this frame: boat names avoid them (2026-12-08)
static void nameReserve(float cx, float baseY, int w) { if (nNames < 12) { nameBox[nNames][0] = cx; nameBox[nNames][1] = baseY; nameBox[nNames][2] = w; nNames++; } }

static void hit(int x, int y, int w, int h, int act) { if (nHits < 40) hits[nHits++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (uint8_t)act}; }
int hitAt(int x, int y) {
  for (int i = nHits - 1; i >= 0; i--) if (x >= hits[i].x && x < hits[i].x + hits[i].w && y >= hits[i].y && y < hits[i].y + hits[i].h) return hits[i].act;
  return HA_NONE;
}
// (no default arguments in .ino files: the IDE's generated prototypes repeat them and the build fails)
static int labelC(int x, int y, const String& s, uint16_t c, char al) { return NC.text(x, y, s, NF_L12, c, al, 1); }
static int label(int x, int y, const String& s) { return labelC(x, y, s, C_DIM, 'l'); }
static String dateStr() { struct tm lt; if (!getLocalTime(&lt, 50)) return ""; char b[20]; strftime(b, sizeof b, "%a %d %b", &lt); String s = b; s.toUpperCase(); if (s.charAt(4) == '0') s.remove(4, 1); return s; }
static String hm12(int mins) { mins = ((mins % 1440) + 1440) % 1440; int h = mins / 60, m = mins % 60; char b[12]; snprintf(b, sizeof b, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM"); return b; }
static String hm12t(time_t t) { struct tm lt; localtime_r(&t, &lt); return hm12(lt.tm_hour * 60 + lt.tm_min); }

// Wi-Fi icon about 22 x 17, x = left edge, y = top; crossed out when down (2026-12-18)
static void wifiIconN(float x, float y, bool up, uint16_t c) {
  float cx = x + 11, cy = y + 16;
  for (int k = 0; k < 3; k++) { float r = 5 + k * 5.5f; float px = 0, py = 0;
    for (int a = -48; a <= 48; a += 6) { float t = a * 0.01745f, qx = cx + sinf(t) * r, qy = cy - cosf(t) * r; if (a > -48) NC.line(px, py, qx, qy, 2.0f, c); px = qx; py = qy; } }
  NC.disc(cx, cy - 1, 2.2f, c);
  if (!up) NC.line(x, y, x + 22, y + 18, 2.4f, c);
}
static void drawWifiWarnN() {                                      // over any page; tap anywhere to dismiss
  int x = 190, y = 130, w = 420, h = 178;
  NC.rrect(x - 2, y - 2, w + 4, h + 4, 14, C_LATE); NC.rrect(x, y, w, h, 12, C_CHIP);
  wifiIconN(x + 26, y + 26, false, C_LATE);
  NC.text(x + 62, y + 44, "Wi-Fi is down", NF_S24, C_TEXT);
  struct tm lt; localtime_r((time_t*)&wifiLostAt, &lt);
  NC.text(x + 26, y + 84, wifiEverUp && wifiLostAt ? String("Showing what it had at ") + hm12(lt.tm_hour * 60 + lt.tm_min) + "." : String("No data yet: it hasn\xE2\x80\x99t connected."), NF_R16, C_SOFT);
  NC.text(x + 26, y + 108, "It reconnects by itself, and this goes away when it\xE2\x80\x99s back.", NF_R13, C_DIM);
  NC.text(x + w - 22, y + h - 20, "TAP TO DISMISS", NF_L12, C_DIM, 'r', 1);
}
static void drawUpdPromptN() {                                     // over any page: Install / Later
  int x = 190, y = 116, w = 420, h = 222;
  hit(0, 0, 800, 480, HA_UPDGO + 1);                                 // anywhere else = later
  NC.rrect(x - 2, y - 2, w + 4, h + 4, 14, C_ACCENT); NC.rrect(x, y, w, h, 12, C_CHIP);
  NC.text(x + 26, y + 44, "Update available", NF_S24, C_TEXT);
  NC.text(x + 26, y + 78, String("Version ") + updLatest, NF_M18, C_ACCENT);
  NC.text(x + 26, y + 104, String("This display has ") + FW_VERSION + ".", NF_R13, C_DIM);
  NC.text(x + 26, y + 122, "Keep it plugged in. Settings stay.", NF_R13, C_DIM);
  NC.rrect(x + 26, y + 146, 170, 48, 24, C_ACCENT); NC.text(x + 111, y + 177, "Install", NF_S17, C_BG, 'm');
  NC.rrectLine(x + w - 196, y + 146, 170, 48, 24, C_RULE, C_CHIP); NC.text(x + w - 111, y + 177, "Later", NF_S17, C_TEXT, 'm');
  hit(x + 26, y + 146, 170, 48, HA_UPDGO);
  hit(x + w - 196, y + 146, 170, 48, HA_UPDGO + 1);
}
static void header(const String& left) {
  const bool withDate = true;
  NC.fill(0, 0, 800, HDR_H, C_BG); NC.hline(0, 800, HDR_H - 1, C_RULE);
  NC.text(20, 26, left, NF_S14, C_TEXT, 'l', 2);
  String t = nowStr();
  int w = NC.text(780, 26, t, NF_S14, C_TEXT, 'r', 1);
  int dw = withDate ? NC.text(780 - w - 8, 26, dateStr() + " \xC2\xB7", NF_S14, C_DIM, 'r', 1) : 0;
  if (!noWifiIcon) wifiIconN(780 - w - 8 - dw - 32, 12, wifiUpUI, wifiUpUI ? C_DIM : C_LATE);
}
static const char* TAB_NAME[NPG] = {"FERRY", "SAILINGS", "FORECAST", "WEATHER",   // Mat 2026-12-08: Weather -> Forecast, Rain -> Weather (map + layers)
                                      "CALENDAR", "TODAY", "TIDES", "SKY", "WEEK", "DETAIL", "QUOTE"};
static void gearIcon(float cx, float cy, uint16_t c, uint16_t hole) {   // 8 teeth, drawn as one polygon
  float xs[32], ys[32];
  for (int i = 0; i < 32; i++) { float a = 6.2831853f * i / 32 - 1.5707963f, r = (i % 4 == 1 || i % 4 == 2) ? 11.0f : 8.5f; xs[i] = cx + r * cosf(a); ys[i] = cy + r * sinf(a); }
  NC.poly(xs, ys, 32, c); NC.disc(cx, cy, 3.6f, hole);
}
static void tabBar() {
  NC.fill(0, TAB_Y, 800, 480 - TAB_Y, C_BAR); NC.hline(0, 800, TAB_Y, C_RULE);
  const int GW = 58, TW = 800 - GW;                             // settings gear after the last tab (Mat, 2026-12-08)
  NC.vline(TW, TAB_Y + 1, 480, C_RULE); gearIcon(TW + GW / 2, TAB_Y + 23, C_TAB, C_BAR); hit(TW, TAB_Y, GW, 480 - TAB_Y, HA_GEAR);
  int n = 0, list[NPG]; for (int i = 0; i < NPG; i++) if (pageOn(pgOrder[i])) list[n++] = pgOrder[i];
  for (int i = 0; i < n; i++) {
    int x0 = i * TW / n, x1 = (i + 1) * TW / n, pg = list[i];
    if (pg == page) { NC.fill(x0, TAB_Y + 1, x1 - x0, 480 - TAB_Y - 1, C_SEL); NC.fill(x0, TAB_Y + 1, x1 - x0, 3, C_ACCENT); }
    NC.text((x0 + x1) / 2, TAB_Y + 28, TAB_NAME[pg], NF_L12, pg == page ? C_TEXT : C_TAB, 'm', 1);
    hit(x0, TAB_Y, x1 - x0, 480 - TAB_Y, HA_TAB0 + pg);
  }
}
static void managerBar() {               // page manager: buttons in place of the tabs
  NC.fill(0, TAB_Y, 800, 480 - TAB_Y, C_BAR); NC.hline(0, 800, TAB_Y, C_RULE);
  const char* nm[5] = {"UP", "DOWN", mgrGrab ? "DROP" : "SHOW / HIDE", mgrGrab ? "CANCEL MOVE" : "MOVE", "SAVE"};
  const int act[5] = {HA_MGR_UP, HA_MGR_DOWN, HA_MGR_SHOW, HA_MGR_MOVE, HA_MGR_SAVE};
  for (int i = 0; i < 5; i++) {
    int x0 = i * 160 + 6;
    NC.rrect(x0, TAB_Y + 5, 148, 36, 18, i == 4 ? C_ACCENT : C_CHIP);
    NC.text(x0 + 74, TAB_Y + 28, nm[i], NF_L12, i == 4 ? C_BAR : C_TEXT, 'm', 1);
    hit(x0, TAB_Y, 148, 46, act[i]);
  }
}
void nativePush() { display.pushFrame(NC.fb); }
static bool ncReady() { if (!NC.fb) NC.fb = display.frame(); return NC.fb != nullptr; }

// ---------- older pages: 400x300 mono enlarged 1.4x (560x420) above the tabs, light ink on navy ----------
void nativeMonoFlush() {
  if (!ncReady()) return;
  NC.clear(C_BG); nHits = 0;
  const int OX = 120, OY = 7;
  for (int oy = 0; oy < 420; oy++) {
    float fy = (oy + 0.5f) * 300 / 420 - 0.5f; int y0 = (int)floorf(fy); float wy = fy - y0;
    uint16_t* row = NC.fb + (OY + oy) * 800 + OX;
    for (int ox = 0; ox < 560; ox++) {
      float fx = (ox + 0.5f) * 400 / 560 - 0.5f; int x0 = (int)floorf(fx); float wx = fx - x0;
      float v = (display.pageBit(x0, y0) * (1 - wx) + display.pageBit(x0 + 1, y0) * wx) * (1 - wy)
              + (display.pageBit(x0, y0 + 1) * (1 - wx) + display.pageBit(x0 + 1, y0 + 1) * wx) * wy;
      row[ox] = v <= 0 ? C_BG : NCanvas::mix(C_TEXT, C_BG, (int)(v * 256));
    }
  }
  if (inSetup) {} else if (managerOn) managerBar(); else tabBar();
  nativePush();
}

// ---------- shared drawing ----------
static void carIconN(int x, int y, uint16_t c) {          // 16 x 10
  NC.rrect(x, y + 3, 16, 5, 2, c); NC.line(x + 3, y + 3.5f, x + 5.5f, y + 0.5f, 1.4f, c); NC.line(x + 5.5f, y + 0.5f, x + 10.5f, y + 0.5f, 1.4f, c);
  NC.line(x + 10.5f, y + 0.5f, x + 13, y + 3.5f, 1.4f, c); NC.disc(x + 4, y + 8.5f, 1.6f, c); NC.disc(x + 12, y + 8.5f, 1.6f, c);
}
static void cloudN(float x, float y, float s, uint16_t c) {   // cloud about 0.84s x 0.46s, top-left x,y
  NC.disc(x + .30f * s, y + .30f * s, .17f * s, c); NC.disc(x + .52f * s, y + .22f * s, .22f * s, c); NC.disc(x + .70f * s, y + .32f * s, .15f * s, c);
  NC.rrect(x + .13f * s, y + .30f * s, .72f * s, .17f * s, .085f * s, c);
}
static void sunN(float cx, float cy, float r, uint16_t c) {
  NC.disc(cx, cy, r, c);
  for (int i = 0; i < 8; i++) { float a = i * PI / 4; NC.line(cx + cosf(a) * r * 1.45f, cy + sinf(a) * r * 1.45f, cx + cosf(a) * r * 1.9f, cy + sinf(a) * r * 1.9f, max(1.5f, r * 0.18f), c); }
}
static void iconN(int kind, float cx, float cy, float s) {     // weather icon in an s x s box
  float x = cx - s / 2, y = cy - s / 2;
  switch (kind) {
    case IC_SUN: sunN(cx, cy, s * .2f, C_SUN); break;
    case IC_MOON: NC.disc(cx, cy, s * .3f, C_MOON); NC.disc(cx + s * .14f, cy - s * .1f, s * .27f, C_BG); break;
    case IC_CLOUD: cloudN(x + .08f * s, y + .25f * s, s, C_CLOUD); break;
    case IC_PART: case IC_PCRAIN:
      sunN(x + .34f * s, y + .32f * s, s * .13f, C_SUN); cloudN(x + .12f * s, y + .30f * s, s * .9f, C_CLOUD);
      if (kind == IC_PCRAIN) for (int i = 0; i < 3; i++) NC.line(x + (.42f + i * .15f) * s, y + .78f * s, x + (.38f + i * .15f) * s, y + .92f * s, max(1.6f, s / 22), C_RAIN);
      break;
    case IC_RAIN: case IC_SNOW: case IC_BOLT:
      cloudN(x + .08f * s, y + .14f * s, s, C_CLOUD);
      for (int i = 0; i < 3; i++) {
        float rx = x + (.36f + i * .15f) * s;
        if (kind == IC_SNOW) NC.disc(rx, y + .82f * s, max(1.6f, s / 24), C_TEXT);
        else if (kind == IC_RAIN) NC.line(rx + .03f * s, y + .70f * s, rx - .02f * s, y + .90f * s, max(1.6f, s / 22), C_RAIN);
      }
      if (kind == IC_BOLT) { float xs[4] = {x + .55f * s, x + .40f * s, x + .52f * s, x + .46f * s}, ys[4] = {y + .58f * s, y + .80f * s, y + .78f * s, y + .98f * s}; NC.poly(xs, ys, 4, C_SUN); }
      break;
    case IC_FOG: for (int i = 0; i < 4; i++) NC.line(x + (.15f + (i % 2) * .08f) * s, y + (.3f + i * .13f) * s, x + (.77f + (i % 2) * .08f) * s, y + (.3f + i * .13f) * s, max(1.6f, s / 20), C_CLOUD); break;
  }
}
// moon disc, lit part light (age 0 new .. 0.5 full .. 1 new), 4x4 supersampled
static void moonN(float cx, float cy, float r, float age) {
  NC.disc(cx, cy, r, C_LAND);
  float k = cosf(2 * PI * age);
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++) for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
    int n = 0;
    for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
      float px_ = x + .125f + sx * .25f - cx, py_ = y + .125f + sy * .25f - cy;
      if (px_ * px_ + py_ * py_ > r * r) continue;
      float half = sqrtf(r * r - py_ * py_), term = k * half;
      if (age < 0.5f ? px_ >= term : px_ <= -term) n++;
    }
    if (n) NC.blend(x, y, C_MOON, n * 16);
  }
}

// ---------- ferry ----------
static const int MAP_SY0 = 44;            // panel rows MAP_SY0 .. +125 fill screen rows 40..290 at 2x
static inline float mapX(float px) { return px * 2; }
static inline float mapY(float py) { return (py - MAP_SY0) * 2 + HDR_H; }
static inline int mapWater(int x, int y) {                   // 1 = water, from the 1-bit map (panel coordinates)
  x = constrain(x, 0, 399); int r = constrain(y, MAP_B_Y0, MAP_B_Y0 + MAP_B_H - 1) - MAP_B_Y0;
  return (pgm_read_byte(&MAP_B[r * 50 + (x >> 3)]) >> (7 - (x & 7))) & 1;
}
static void boatN(float cx, float cy, float ang, uint16_t c, bool est) {
  static const float HULL[9][2] = {{14, 0}, {9, -3.8f}, {3, -5}, {-10, -5}, {-11.5f, -3.8f}, {-11.5f, 3.8f}, {-10, 5}, {3, 5}, {9, 3.8f}};
  const float K = 1.9f, ca = cosf(ang), sa = sinf(ang);
  float xs[9], ys[9];
  for (int i = 0; i < 9; i++) { float x = HULL[i][0] * K, y = HULL[i][1] * K; xs[i] = cx + x * ca - y * sa; ys[i] = cy + x * sa + y * ca; }
  NC.poly(xs, ys, 9, c);
  float cxs[4], cys[4]; const float CB[4][2] = {{3, -3}, {3, 3}, {-7, 3}, {-7, -3}};
  for (int i = 0; i < 4; i++) { float x = CB[i][0] * K, y = CB[i][1] * K; cxs[i] = cx + x * ca - y * sa; cys[i] = cy + x * sa + y * ca; }
  NC.poly(cxs, cys, 4, C_WATER);
  if (est) return;
  for (int k = 0; k < 2; k++) {                              // wake chevrons
    float a = (-14 - k * 5) * K, p[3][2] = {{a - 3 * K, -3.5f * K}, {a, 0}, {a - 3 * K, 3.5f * K}};
    float q[3][2]; for (int i = 0; i < 3; i++) { q[i][0] = cx + p[i][0] * ca - p[i][1] * sa; q[i][1] = cy + p[i][0] * sa + p[i][1] * ca; }
    NC.line(q[0][0], q[0][1], q[1][0], q[1][1], 1.6f, c); NC.line(q[1][0], q[1][1], q[2][0], q[2][1], 1.6f, c);
  }
}
static void compassN(float x, float y) {
  NC.ring(x, y, 40, 1.5f, C_EDGE); NC.ring(x, y, 30, 1, C_RULE);
  NC.tri(x, y - 36, x + 7, y, x - 7, y, C_TEXT); NC.tri(x, y + 6, x + 7, y, x - 7, y, C_TEXT);
  NC.tri(x, y + 36, x + 7, y, x - 7, y, C_EDGE);
  NC.tri(x - 36, y, x, y - 5, x, y + 5, C_EDGE); NC.tri(x + 36, y, x, y - 5, x, y + 5, C_EDGE);
  NC.fill(x - 8, y - 58, 16, 16, C_WATER);
  NC.text(x, y - 45, "N", NF_S14, C_TEXT, 'm');
}
static void drawFerryN() {
  header("BAINBRIDGE \xE2\x80\x93 SEATTLE");
  // map: 1-bit coastline enlarged 2x with smooth edges (drawn once, then copied)
  if (!layerRestore(1)) {
  for (int oy = HDR_H; oy < 290; oy++) {
    float fy = (oy - HDR_H + 0.5f) / 2 - 0.5f + MAP_SY0; int y0 = (int)floorf(fy); float wy = fy - y0;
    uint16_t* row = NC.fb + oy * 800;
    for (int ox = 0; ox < 800; ox++) {
      float fx = (ox + 0.5f) / 2 - 0.5f; int x0 = (int)floorf(fx); float wx = fx - x0;
      float w = (mapWater(x0, y0) * (1 - wx) + mapWater(x0 + 1, y0) * wx) * (1 - wy) + (mapWater(x0, y0 + 1) * (1 - wx) + mapWater(x0 + 1, y0 + 1) * wx) * wy;
      uint16_t c = NCanvas::mix(C_WATER, C_LAND, (int)(w * 256));
      float edge = 4 * w * (1 - w);                            // shoreline highlight
      row[ox] = edge > 0.05f ? NCanvas::mix(C_SHORE, c, (int)(edge * 200)) : c;
    }
  }
  layerSave(1, 0, HDR_H, 800, 290 - HDR_H);
  }
  NC.clip(0, HDR_H, 800, 290);
  // boats on the route
  float bx[4], by[4], ba[4]; int bi[4], nb = 0;
  for (int i = 0; i < nBoats && nb < 4; i++) {
    float px = projX(boats[i].lon), py = projY(boats[i].lat) + FB_DY;
    if (py < MAP_SY0 - 4 || py > MAP_SY0 + 129) continue;
    snapToRoute(px, py, boats[i].heading, bx[nb], by[nb], ba[nb]); bi[nb] = i; nb++;
  }
  // route dots
  float s = 0;
  for (int i = 0; i + 1 < ROUTE_N; i++) {
    float x0 = mapX(routeX(i)), y0 = mapY(routeY(i)), x1 = mapX(routeX(i + 1)), y1 = mapY(routeY(i + 1)), L = hypotf(x1 - x0, y1 - y0);
    for (float t = fmodf(9 - fmodf(s, 9), 9); t < L; t += 9) {
      float px = x0 + (x1 - x0) * t / L, py = y0 + (y1 - y0) * t / L; bool near = false;
      for (int b = 0; b < nb; b++) if (fabsf(px - mapX(bx[b])) < 30 && fabsf(py - mapY(by[b])) < 18) near = true;
      if (!near) NC.disc(px, py, 1.3f, C_ROUTE);
    }
    s += L;
  }
  for (int k = 0; k < 2; k++) {                                // terminals and names
    int i = k ? ROUTE_N - 1 : 0; float x = mapX(routeX(i)), y = mapY(routeY(i));
    NC.disc(x, y, 6, C_TEXT); NC.disc(x, y, 2.2f, C_WATER);
    if (k) { label(x + 54, y - 4, "BAINBRIDGE"); nameReserve(x + 54 + NC.width(NF_L12, "BAINBRIDGE", 1) / 2, y - 4, NC.width(NF_L12, "BAINBRIDGE", 1)); }
    else { labelC(x - 18, y + 26, "SEATTLE", C_DIM, 'r'); nameReserve(x - 18 - NC.width(NF_L12, "SEATTLE", 1) / 2, y + 26, NC.width(NF_L12, "SEATTLE", 1)); }
  }
  for (int b = 0; b < nb; b++) {
    const Boat& B = boats[bi[b]]; bool late = !B.estimated && B.late >= LATE_MIN;
    float x = mapX(bx[b]), y = mapY(by[b]);
    boatN(x, y, ba[b], B.estimated ? C_FAINT : late ? C_LATE : C_TEXT, B.estimated);
    // name under the boat (tap = boat card), then status; "+7 MIN" chip above when late (Mat, 2026-12-08)
    bool below = y + 66 < 290;                                 // room under the boat, else the name goes above
    float ny = below ? y + 32 : y - 22;
    float sh = boatName(x, ny, B.name, late ? C_LATE2 : C_TEXT); float sy = below ? y + sh : y;
    if (late) {
      String top = String("+") + B.late + " MIN"; int w = NC.width(NF_S14, top, 1) + 18;
      int ty = below ? (int)y - 50 : (int)y - 76;
      if (ty < HDR_H + 4) ty = HDR_H + 4;
      NC.rrect(x - w / 2, ty, w, 24, 6, C_LATE); NC.text(x, ty + 17, top, NF_S14, C_DARKTX, 'm', 1);
      if (B.eta.length()) NC.text(x, below ? sy + 52 : y + 32, String("ARR ") + B.eta, NF_S14, C_LATE2, 'm', 1);
    } else if (!B.estimated && B.late >= 0) NC.text(x, below ? sy + 52 : y + 32, "ON TIME", NF_R13, C_DIM, 'm', 1);
  }
  compassN(700, HDR_H + 64);
  NC.noClip();
  // departures
  NC.fill(0, 290, 800, TAB_Y - 290, C_BG); NC.hline(0, 800, 290, C_RULE); NC.vline(400, 291, TAB_Y, C_RULE);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 420 : 20; Sailing* sl = c ? fromSea : fromBbi; int n = c ? nSea : nBbi;   // Seattle departures on the right
    label(x0, 314, c ? "TO BAINBRIDGE" : "TO SEATTLE");
    if (n == 0) { NC.text(x0, 368, dataOk ? "No more sailings today" : "Waiting for data\xE2\x80\xA6", NF_M22, C_SOFT); continue; }
    long dm = minutesFromIso(sl[0].time) - nowMinutes();
    String when = sl[0].cancelled ? String("CANCELLED") : dm <= 0 ? String("BOARDING") : dm < 60 ? String("IN ") + (int)dm + " MIN" : String("IN ") + (int)(dm / 60) + " H " + (int)(dm % 60) + " M";
    labelC(x0 + 360, 314, when, sl[0].cancelled ? C_LATE : C_ACCENT, 'r');
    for (int i = 0; i < n && i < 3; i++) {
      int x = i == 0 ? x0 : x0 + 160 + (i - 1) * 100;
      String t = hm(sl[i].time);
      int w = NC.text(x, 372, t, i == 0 ? NF_D52 : NF_D26, sl[i].cancelled ? C_FAINT : i == 0 ? C_TEXT : C_SOFT);
      if (sl[i].cancelled) NC.fill(x, i == 0 ? 352 : 362, w, 2, C_LATE);
      carIconN(x, 392, C_DIM);
      NC.text(x + 22, 402, sl[i].cancelled ? String("CXL") : sl[i].cars < 0 ? String("\xE2\x80\x93") : String(sl[i].cars), NF_S13, sl[i].cancelled ? C_LATE : C_DIM);
    }
  }
}

// ---------- sailings ----------
// Four-ferry layout (Mat 2026-12-18, option A): per direction, the one that just left (dim), the next one big
// with its countdown and car spaces, then the two after. Replaces the 7-row table; rollback = git 1.11.0-beta.4.
static String carsTxt(const Sailing& s) { return s.cancelled ? String("CXL") : s.cars < 0 ? String("\xE2\x80\x93") : String(s.cars); }
static void drawSailingsN() {
  const RouteDef& R = ROUTES[routeSel];
  header(String("SAILINGS  \xC2\xB7  ") + upper(R.title));
  NC.vline(400, HDR_H, 340, C_RULE);
  long now = nowMinutes();
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 414 : 14, x1 = x0 + 372; Sailing* s = c ? schedA : schedB; int n = c ? nSchedA : nSchedB;   // left: to R.a, right: to R.b
    const Sailing& pv = c ? prevA : prevB;
    label(x0 + 10, 62, upper(String("To ") + (c ? R.b : R.a)));
    if (pv.time.length()) {                                        // just left
      int w = NC.text(x0 + 10, 92, String("LEFT ") + hm(pv.time), NF_S14, C_FAINT, 'l', 1);
      String v = pv.vessel; v.toUpperCase(); NC.text(x0 + 22 + w, 92, v, NF_L12, C_FAINT, 'l', 1);
      long ago = now >= 0 ? now - minutesFromIso(pv.time) : -1;
      if (ago >= 0 && ago < 180) NC.text(x1 - 10, 92, String((int)ago) + " MIN AGO", NF_L12, C_FAINT, 'r', 1);
    }
    if (n == 0) { NC.text(x0 + 10, 150, schedOk ? "No more sailings today" : "Waiting for data\xE2\x80\xA6", NF_M18, C_SOFT); continue; }
    // the next one, big
    NC.rrect(x0, 104, 372, 152, 10, C_SEL);
    const Sailing& b0 = s[0];
    uint16_t tc = b0.cancelled ? C_FAINT : C_TEXT;
    int w = NC.text(x0 + 16, 196, hm(b0.time), NF_D112, tc);
    NC.text(x0 + 24 + w, 150, isPM(b0.time) ? "PM" : "AM", NF_S24, tc);
    if (b0.cancelled) NC.fill(x0 + 16, 160, w, 4, C_LATE);
    String v = b0.vessel; v.toUpperCase();
    NC.text(x0 + 18, 222, v, NF_S14, b0.cancelled ? C_FAINT : C_ACCENT, 'l', 1);
    int dm = now >= 0 ? (int)(minutesFromIso(b0.time) - now) : -1;
    String sub = b0.cancelled ? String("Cancelled") : dm < 0 ? String("") : dm == 0 ? String("Leaving now") : dm < 60 ? String("in ") + dm + " min" : String("in ") + dm / 60 + " h " + dm % 60 + " min";
    NC.text(x0 + 18, 246, sub, NF_M18, b0.cancelled ? C_LATE : C_TEXT);
    if (!b0.cancelled) {
      int cw = NC.text(x1 - 16, 246, b0.cars < 0 ? String("\xE2\x80\x93") : String(b0.cars), NF_M18, C_TEXT, 'r');
      NC.text(x1 - 22 - cw, 246, "CAR SPACES", NF_L12, C_DIM, 'r', 1);
    }
    // the two after
    for (int i = 1; i < 3 && i < n; i++) {
      int y = 272 + (i - 1) * 52;
      uint16_t c2 = s[i].cancelled ? C_FAINT : C_TEXT;
      String t = isPM(s[i].time) != isPM(b0.time) ? hmAP(s[i].time) : hm(s[i].time);
      int tw2 = NC.text(x0 + 14, y + 34, t, NF_D40, c2);
      if (s[i].cancelled) NC.fill(x0 + 14, y + 20, tw2, 3, C_FAINT);
      String v2 = s[i].vessel; v2.toUpperCase();
      NC.text(x0 + 30 + max(tw2, 96), y + 30, v2, NF_L12, C_DIM, 'l', 1);
      NC.text(x1 - 14, y + 31, carsTxt(s[i]), s[i].cancelled ? NF_S14 : NF_R16, s[i].cancelled ? C_LATE : C_DIM, 'r');
    }
    if (n == 1) NC.text(x0 + 14, 306, "Last sailing today", NF_M18, C_DIM);
    else if (n == 2) NC.text(x0 + 14, 358, "Last sailing today", NF_R16, C_FAINT);
  }
  NC.hline(0, 800, 380, C_RULE);
  int x = 20 + label(20, 412, "ROUTE") + 14;
  for (int i = 0; i < NROUTES; i++) {
    String code = ROUTES[i].code; code.replace("-", "\xE2\x80\x93");
    int w = NC.width(NF_S13, code, 1) + 32;
    NC.rrect(x, 389, w, 36, 18, i == routeSel ? C_ACCENT : C_CHIP);
    NC.text(x + w / 2, 412, code, NF_S13, i == routeSel ? C_BAR : C_SOFT, 'm', 1);
    hit(x, 384, w, 46, HA_ROUTE0 + i);
    x += w + 10;
  }
}

// ---------- weather ----------
// ---------- forecast helpers (P4, Mat 2026-12-08) ----------
static uint16_t aqiCol(float a) { return a <= 50 ? NB_RGB(0x3C, 0xC4, 0x8A) : a <= 100 ? NB_RGB(0xF5, 0xD5, 0x47) : a <= 150 ? NB_RGB(0xF5, 0x9A, 0x3B) : a <= 200 ? NB_RGB(0xE2, 0x45, 0x6B) : NB_RGB(0xA6, 0x4A, 0xE0); }
static const char* aqiWord(float a) { return a <= 50 ? "Good" : a <= 100 ? "Moderate" : a <= 150 ? "Unhealthy for some" : a <= 200 ? "Unhealthy" : "Very unhealthy"; }
static const char* uvWord(float u) { return u < 3 ? "low" : u < 6 ? "moderate" : u < 8 ? "high" : u < 11 ? "very high" : "extreme"; }
static void fcRail(int cur) {                                     // two dots, like the ferry routes: swipe up / down
  NC.rrect(776, HDR_H + 150, 18, 40, 9, C_BAR);
  for (int i = 0; i < 2; i++) NC.disc(785, HDR_H + 161 + i * 18, i == cur ? 5 : 3, i == cur ? C_ACCENT : C_FAINT);
}
static String dayName(const String& iso, int i) {                 // "2026-12-09" -> TODAY / TOMORROW / WED 9
  if (i == 0) return "TODAY"; if (i == 1) return "TOMORROW";
  int y = iso.substring(0, 4).toInt(), m = iso.substring(5, 7).toInt(), d = iso.substring(8, 10).toInt();
  const char* wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  return String(wd[weekdayFromDays(daysFromCivil(y, m, d))]) + " " + d;
}
static void drawForecast3N() {
  WeatherData& w = wx;
  header(String("FORECAST  \xC2\xB7  3 DAYS  \xC2\xB7  ") + LOC_NAME);
  if (w.nD < 3) { NC.text(400, 240, "Waiting for the daily forecast\xE2\x80\xA6", NF_M22, C_SOFT, 'm'); fcRail(1); return; }
  const int CW = 248;
  for (int k = 0; k < 3; k++) {
    int x0 = 24 + k * CW, iw = CW - 22;
    if (k) NC.vline(x0 - 11, HDR_H + 14, 290, C_RULE);
    labelC(x0, 66, dayName(w.dDate[k], k), k == 0 ? C_ACCENT : C_DIM, 'l');
    iconN(wmoKind(w.dCode[k], false), x0 + 26, 102, 52);
    int hw = NC.text(x0 + 62, 116, String((int)roundf(w.dHi[k])) + "\xC2\xB0", NF_D40, C_TEXT);
    NC.text(x0 + 62 + hw + 6, 116, String("/ ") + (int)roundf(w.dLo[k]) + "\xC2\xB0", NF_M22, C_DIM);
    String cond = wmoText(w.dCode[k]); cond.toLowerCase(); if (cond.length()) cond.setCharAt(0, toupper(cond.charAt(0)));
    NC.text(x0, 148, fitN(cond, NF_R16, iw), NF_R16, C_SOFT);
    infoRow(x0, iw, 178, "Rain", String((int)roundf(w.dPop[k])) + "%  \xC2\xB7  " + String(w.dRain[k], 2) + " in");
    infoRow(x0, iw, 200, "Wind", String((int)roundf(w.dWind[k])) + " kt " + compass(w.dWdir[k]) + "  \xC2\xB7  " + (int)roundf(w.dWind[k] * 1.151f) + " mph");
    infoRow(x0, iw, 222, "Gusts", String((int)roundf(w.dGust[k])) + " kt  \xC2\xB7  " + (int)roundf(w.dGust[k] * 1.151f) + " mph");
    if (isnan(w.dAqi[k])) infoRow(x0, iw, 244, "Air", "\xE2\x80\x93");
    else { String av = String((int)roundf(w.dAqi[k])) + " " + aqiWord(w.dAqi[k]); int vw = NC.width(NF_S13, av);
      infoRow(x0, iw, 244, "Air", av); NC.disc(x0 + iw - vw - 10, 239, 4, aqiCol(w.dAqi[k])); }
    infoRow(x0, iw, 266, "UV", isnan(w.dUv[k]) ? String("\xE2\x80\x93") : String((int)roundf(w.dUv[k])) + "  " + uvWord(w.dUv[k]));
    infoRow(x0, iw, 288, "Sun", w.dRise[k] + " \xE2\x80\x93 " + w.dSet[k]);
  }
  // the nod to 10 days: days 4-10, a range bar each on a shared scale
  NC.hline(24, 768, 304, C_RULE);
  label(24, 326, "DAYS 4\xE2\x80\x9310");
  float mn = 1e9, mx = -1e9; for (int i = 3; i < w.nD; i++) { mn = min(mn, w.dLo[i]); mx = max(mx, w.dHi[i]); }
  int nd = w.nD - 3, colW = (744 - 120) / max(1, nd);
  for (int i = 3; i < w.nD; i++) {
    int cx = 24 + 120 + (i - 3) * colW + colW / 2;
    labelC(cx, 326, dayName(w.dDate[i], i).substring(0, 3), C_DIM, 'm');
    iconN(wmoKind(w.dCode[i], false), cx, 352, 26);
    const int BY0 = 372, BH = 34;                                  // vertical range bar: low to high on the shared scale
    float t0 = (w.dLo[i] - mn) / max(1.0f, mx - mn), t1 = (w.dHi[i] - mn) / max(1.0f, mx - mn);
    NC.rrect(cx - 3, BY0, 6, BH, 3, C_RULE);
    int ya = BY0 + BH - (int)(t1 * BH), yb = BY0 + BH - (int)(t0 * BH); NC.rrect(cx - 3, ya, 6, max(6, yb - ya), 3, C_ACCENT);
    NC.text(cx + 10, ya + 8, String((int)roundf(w.dHi[i])) + "\xC2\xB0", NF_L12, C_TEXT, 'l');
    NC.text(cx + 10, yb + 2, String((int)roundf(w.dLo[i])) + "\xC2\xB0", NF_L12, C_DIM, 'l');
    if (w.dPop[i] >= 30) NC.text(cx, 424, String((int)roundf(w.dPop[i])) + "%", NF_L12, C_RAIN, 'm');
  }
  NC.rrect(24, 396, 96, 22, 11, C_BAR); NC.text(36, 411, "\xE2\x86\x91 Today", NF_R13, C_DIM);
  hit(20, 390, 104, 34, HA_FCVIEW0);
  fcRail(1);
}
static void drawWeatherN() {
  if (fcView == 1) { drawForecast3N(); return; }
  WeatherData& w = wx;
  header(String("FORECAST  \xC2\xB7  ") + LOC_NAME);
  if (w.nowTime.length() == 0 || isnan(w.temp)) { NC.text(400, 240, "Waiting for weather\xE2\x80\xA6", NF_M22, C_SOFT, 'm'); return; }
  struct tm lt; getLocalTime(&lt, 50); bool night = lt.tm_hour < 6 || lt.tm_hour >= 18;
  int tw_ = NC.text(24, 150, String((int)roundf(w.temp)) + "\xC2\xB0", NF_D112, C_TEXT);
  int x = 24 + tw_ + 30;
  String cond = wmoText(w.code); cond.toLowerCase(); if (cond.length()) cond.setCharAt(0, toupper(cond.charAt(0)));
  NC.text(x, 92, cond.length() ? cond : String("\xE2\x80\x93"), NF_S24, C_TEXT);
  String det = (isnan(w.feels) ? String("") : String("Feels ") + (int)roundf(w.feels) + "\xC2\xB0  \xC2\xB7  ") + "High " + (int)roundf(w.hi) + "\xC2\xB0  \xC2\xB7  Low " + (int)roundf(w.lo) + "\xC2\xB0";
  NC.text(x, 120, det, NF_R16, C_DIM);
  String rn = rainSummary(w); if (!isnan(w.rainToday) && w.rainToday > 0.004f) rn = String(w.rainToday, 2) + " in so far today  \xC2\xB7  " + rn;
  NC.text(x, 146, rn, NF_R16, C_RAIN);
  if (indoorText().length()) NC.text(x, 170, indoorText(), NF_R16, C_DIM);
  iconN(wmoKind(w.code, night), 712, 108, 104);
  NC.hline(24, 776, 186, C_RULE); NC.hline(24, 776, 318, C_RULE);
  for (int i = 0; i < 6 && i < w.nH; i++) {
    int cx = 24 + 63 + i * 125;
    labelC(cx, 212, i == 0 ? String("NOW") : upper(hourLabel(w.hTime[i])), C_DIM, 'm');
    int h = w.hTime[i].substring(11, 13).toInt();
    iconN(wmoKind(w.hCode[i], h < 6 || h >= 18), cx, 242, 40);
    NC.text(cx, 290, String((int)roundf(w.hTemp[i])) + "\xC2\xB0", NF_M22, C_TEXT, 'm');
    if (!isnan(w.hPop[i])) NC.text(cx, 309, String((int)roundf(w.hPop[i])) + "%", NF_L12, C_RAIN, 'm');
  }
  // bottom row: humidity, wind, pressure, air quality (AQI moved here from the map, Mat 2026-12-08)
  const char* lab[4] = {"HUMIDITY", "WIND", "PRESSURE", "AIR QUALITY"};
  String val[4] = {isnan(w.humidity) ? String("\xE2\x80\x93") : String((int)roundf(w.humidity)) + "%",
                   isnan(w.wind) ? String("\xE2\x80\x93") : String((int)roundf(w.wind * 0.869f)) + " kt " + compass(w.windDir),
                   String(w.pressHpa * 0.02953f, 2) + " in",
                   isnan(w.aqiNow) ? String("\xE2\x80\x93") : String((int)roundf(w.aqiNow))};
  for (int i = 0; i < 4; i++) {
    int x0 = 24 + i * 192;
    label(x0, 344, lab[i]);
    int vw = NC.text(x0, 374, val[i], NF_M22, C_TEXT);
    if (i == 1 && !isnan(w.wind)) NC.text(x0, 396, String((int)roundf(w.wind)) + " mph", NF_R13, C_DIM);
    if (i == 2 && !isnan(w.pressTrend) && fabsf(w.pressTrend) >= 1.0f)
      NC.text(x0 + vw + 8, 374, w.pressTrend < 0 ? "\xE2\x86\x93" : "\xE2\x86\x91", NF_M22, C_LATE);
    if (i == 3 && !isnan(w.aqiNow)) { NC.disc(x0 + vw + 14, 366, 6, aqiCol(w.aqiNow)); NC.text(x0, 396, aqiWord(w.aqiNow), NF_R13, C_DIM); }
  }
  fcRail(0);
  NC.rrect(560, 408, 212, 22, 11, C_BAR); NC.text(572, 423, "\xE2\x86\x93 3 days \xC2\xB7 10-day outlook", NF_R13, C_DIM);
  hit(556, 402, 220, 32, HA_FCVIEW0 + 1);
}

// ---------- sun and moon (rise/set by altitude, about +-2 min) ----------
static double jdOf(time_t t) { return t / 86400.0 + 2440587.5; }
static void raDec(double lonDeg, double latDeg, double& ra, double& dec) {
  double eps = 23.4393 * DR, l = lonDeg * DR, b = latDeg * DR;
  ra = atan2(sin(l) * cos(eps) - tan(b) * sin(eps), cos(l)); dec = asin(sin(b) * cos(eps) + cos(b) * sin(eps) * sin(l));
}
static double moonLat(double d) {
  double N, i, w, a, e, M, xh, yh, r, v;
  elements(B_MOON, d, N, i, w, a, e, M); orbit(N, i, w, a, e, M, xh, yh, r, v);
  double zh = r * sin((v + w) * DR) * sin(i * DR);
  return asin(zh / r) / DR;
}
double altitudeOf(int body, time_t t) {                     // degrees above the horizon at home
  double d = dayNumber(t), ra, dec;
  raDec(bodyLon(body, d), body == B_MOON ? moonLat(d) : 0, ra, dec);
  double gmst = rev(280.46061837 + 360.98564736629 * (jdOf(t) - 2451545.0));
  double H = (gmst + HOME_LON) * DR - ra, la = HOME_LAT * DR;
  return asin(sin(la) * sin(dec) + cos(la) * cos(dec) * cos(H)) / DR;
}
// first time in [t0, t1) the body crosses h0 going up (rise) or down; 0 if none
time_t crossing(int body, double h0, time_t t0, time_t t1, bool up) {
  double prev = altitudeOf(body, t0) - h0;
  for (time_t t = t0 + 600; t <= t1; t += 600) {
    double cur = altitudeOf(body, t) - h0;
    if ((up && prev < 0 && cur >= 0) || (!up && prev >= 0 && cur < 0)) {
      time_t a = t - 600, b = t;
      for (int k = 0; k < 10; k++) { time_t m = (a + b) / 2; double v = altitudeOf(body, m) - h0; if ((v >= 0) == up) b = m; else a = m; }
      return b;
    }
    prev = cur;
  }
  return 0;
}
static time_t localMidnight() { time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt); lt.tm_hour = lt.tm_min = lt.tm_sec = 0; return mktime(&lt); }
static String hmShort(time_t t) { return t ? hm12t(t) : String("\xE2\x80\x93"); }
static void infoRow(int x, int w, int y, const String& k, const String& v) {   // value never runs into the label (2026-12-08)
  int kw = NC.text(x, y, k, NF_R13, C_DIM);
  NC.text(x + w, y, fitN(v, NF_S13, w - kw - 10), NF_S13, C_TEXT, 'r');
}

// ---------- tides ----------
static void drawTidesN() {
  header("TIDES  \xC2\xB7  BAINBRIDGE ISLAND");
  struct tm lt; getLocalTime(&lt, 50);
  long dayStart = daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400L, nowW = dayStart + lt.tm_hour * 3600L + lt.tm_min * 60;
  const int X0 = 24, X1 = 776, YT = 64, YB = 202;
  if (nTides >= 2) {
    float lo = 99, hi = -99;
    for (int x = X0; x <= X1; x += 4) { float v = tideAt(dayStart + (long)((x - X0) * 86400L / (X1 - X0))); lo = min(lo, v); hi = max(hi, v); }
    lo -= 1.0f; hi += 1.5f;
    auto Y = [&](float v) { return YB - (YB - YT) * (v - lo) / (hi - lo); };
    float py = 0;
    for (int x = X0; x <= X1; x++) {
      float y = Y(tideAt(dayStart + (long)((x - X0) * 86400L / (X1 - X0))));
      NC.fill(x, (int)ceilf(y), 1, YB - (int)ceilf(y), C_TIDE);
      NC.blend(x, (int)floorf(y), C_TIDE, (int)((ceilf(y) - y) * 256));
      if (x > X0) NC.line(x - 1, py, x, y, 2.5f, C_RAIN);
      py = y;
    }
    float nx = X0 + (float)(nowW - dayStart) * (X1 - X0) / 86400.0f, nv = tideAt(nowW), ny = Y(nv);
    for (int y = YT - 16; y < YB; y += 8) NC.line(nx, y, nx, y + 3, 1.5f, C_LATE);
    NC.disc(nx, ny, 7, C_LATE); NC.disc(nx, ny, 4.5f, C_BG);
    bool rising = tideAt(nowW + 600) > nv;
    String nowS = String("NOW ") + String(nv, 1) + " ft " + (rising ? "\xE2\x86\x91" : "\xE2\x86\x93");
    int lrx[8], lry[8], lrw[8], nLab = 0;                           // tide label boxes, so the NOW label can dodge them
    bool nextDone = false;
    for (int i = 0; i < nTides; i++) {
      long tt = (long)tides[i].t - dayStart; if (tt < 0 || tt >= 86400L) continue;
      float ex = X0 + (float)tt * (X1 - X0) / 86400.0f, ey = Y(tides[i].v);
      int hh = tt / 3600, mi = (tt % 3600) / 60; char b[24]; snprintf(b, sizeof b, "%d:%02d%c", hh % 12 ? hh % 12 : 12, mi, hh < 12 ? 'a' : 'p');
      String vs = String(tides[i].v, 1) + " ft"; bool next = !nextDone && (long)tides[i].t > nowW; if (next) nextDone = true;
      int ly = (int)ey - (tides[i].type == 'H' ? 10 : 14);
      int w = NC.width(NF_S14, b) + 6 + NC.width(NF_S14, vs) + (next ? 8 + NC.width(NF_R13, "next") : 0);
      int lx = constrain((int)ex - w / 2, X0, X1 - w);
      if (nLab < 8) { lrx[nLab] = lx; lry[nLab] = ly; lrw[nLab] = w; nLab++; }
      lx += NC.text(lx, ly, b, NF_S14, C_TEXT) + 6; lx += NC.text(lx, ly, vs, NF_S14, C_ACCENT);
      if (next) NC.text(lx + 8, ly, "next", NF_R13, C_DIM);
    }
    {  // NOW label: beside the marker, else at the top of the dashed line, else just above the marker (photo 2026-12-08)
      int nw = NC.width(NF_S13, nowS, 1); bool right = nx <= 600;
      int cx[3] = {right ? (int)nx + 12 : (int)nx - 12 - nw, right ? (int)nx + 8 : (int)nx - 8 - nw, right ? (int)nx + 12 : (int)nx - 12 - nw};
      int cy[3] = {(int)ny + 5, YT - 6, (int)ny - 16};
      int pick = 0;
      for (int c = 0; c < 3; c++) {
        bool hitL = false;
        for (int k = 0; k < nLab; k++) if (cx[c] < lrx[k] + lrw[k] + 6 && cx[c] + nw + 6 > lrx[k] && abs(cy[c] - lry[k]) < 20) hitL = true;
        if (!hitL) { pick = c; break; } pick = 1;
      }
      NC.rrect(cx[pick] - 4, cy[pick] - 15, nw + 8, 20, 4, C_BG);
      NC.text(cx[pick], cy[pick], nowS, NF_S13, C_LATE, 'l', 1);
    }
  } else NC.text(400, 140, tideOk ? "No tide data" : "Loading tides\xE2\x80\xA6", NF_M18, C_SOFT, 'm');
  const char* ax[5] = {"12A", "6A", "12P", "6P", "12A"};
  for (int i = 0; i < 5; i++) NC.text(X0 + i * (X1 - X0) / 4, YB + 18, ax[i], NF_L12, C_DIM, i == 0 ? 'l' : i == 4 ? 'r' : 'm');
  // sun and moon
  const int TOPY = 252; NC.hline(24, 776, TOPY, C_RULE);
  time_t m0 = localMidnight(), m1 = m0 + 86400;
  time_t rise = crossing(B_SUN, -0.833, m0, m1, true), set = crossing(B_SUN, -0.833, m0, m1, false);
  time_t dawn = crossing(B_SUN, -6, m0, m1, true), dusk = crossing(B_SUN, -6, m0, m1, false);
  time_t gEnd = crossing(B_SUN, 6, m0, m1, true), gStart = crossing(B_SUN, 6, m0, m1, false);
  time_t rY = crossing(B_SUN, -0.833, m0 - 86400, m0, true), sY = crossing(B_SUN, -0.833, m0 - 86400, m0, false);
  const int CW = 224, C0 = 24, C1 = 288, C2 = 552;
  label(C0, TOPY + 24, "SUNRISE"); label(C1, TOPY + 24, "SUNSET"); label(C2, TOPY + 24, "MOON");
  auto bigTime = [&](int x, time_t t, uint16_t c) {
    if (!t) { NC.text(x, TOPY + 70, "\xE2\x80\x93", NF_D40, c); return; }
    struct tm a; localtime_r(&t, &a); char b[8]; snprintf(b, sizeof b, "%d:%02d", a.tm_hour % 12 ? a.tm_hour % 12 : 12, a.tm_min);
    int w = NC.text(x, TOPY + 70, b, NF_D40, c); NC.text(x + w + 6, TOPY + 70, a.tm_hour < 12 ? "AM" : "PM", NF_R16, C_DIM);
  };
  bigTime(C0, rise, C_SUN); bigTime(C1, set, C_LATE);
  int ry = TOPY + 98;
  infoRow(C0, CW, ry, "First light", hmShort(dawn)); infoRow(C0, CW, ry + 22, "Golden hour ends", hmShort(gEnd));
  infoRow(C0, CW, ry + 44, "Solar noon", rise && set ? hm12t((rise + set) / 2) : String("\xE2\x80\x93"));
  infoRow(C1, CW, ry, "Golden hour from", hmShort(gStart)); infoRow(C1, CW, ry + 22, "Last light", hmShort(dusk));
  if (rise && set) {
    long dl = set - rise, dd = (rY && sY) ? dl - (long)(sY - rY) : 0;
    char b[40]; snprintf(b, sizeof b, "%ld h %ld m", dl / 3600, (dl % 3600) / 60);
    NC.text(C1, ry + 44, "Daylight", NF_R13, C_DIM);
    char c2[24]; snprintf(c2, sizeof c2, "%s%ld m %02ld s", dd < 0 ? "\xE2\x88\x92" : "+", labs(dd) / 60, labs(dd) % 60);
    int w2 = NC.text(C1 + CW, ry + 44, c2, NF_S13, dd < 0 ? C_LATE : C_SUN, 'r');
    NC.text(C1 + CW - w2 - 8, ry + 44, b, NF_S13, C_TEXT, 'r');
  }
  double d = dayNumber(time(nullptr)), el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d));
  int lit = (int)roundf((1 - cosf(el * DR)) * 50);
  moonN(C2 + 22, TOPY + 52, 20, el / 360.0f);
  String pn = moonPhaseName(el); pn.toLowerCase(); pn.setCharAt(0, toupper(pn.charAt(0)));
  NC.text(C2 + 54, TOPY + 50, pn, NF_S17, C_TEXT); NC.text(C2 + 54, TOPY + 70, String(lit) + "% lit", NF_R13, C_DIM);
  time_t mr = crossing(B_MOON, 0.13, m0, m1, true), ms = crossing(B_MOON, 0.13, m0, m1, false);
  infoRow(C2, CW, ry, "Rises \xC2\xB7 sets", hmShort(mr) + " \xC2\xB7 " + hmShort(ms));
  time_t nn = nextMoonPhase(time(nullptr), 0), nf = nextMoonPhase(time(nullptr), 180);
  auto dshort = [](time_t t) { if (!t) return String("\xE2\x80\x93"); struct tm a; localtime_r(&t, &a); char b[16]; strftime(b, sizeof b, "%a %d", &a); String s = b; if (s.charAt(4) == '0') s.remove(4, 1); return s; };
  infoRow(C2, CW, ry + 22, "New \xC2\xB7 full", dshort(nn) + " \xC2\xB7 " + dshort(nf));
  // solstice line: the shortest or longest day while it is coming up, else days since
  int y = lt.tm_year + 1900; long today = daysFromCivil(y, lt.tm_mon + 1, lt.tm_mday);
  long dec21 = daysFromCivil(y, 12, 21), jun21 = daysFromCivil(y, 6, 21);
  String k = "Moon age", v = String((int)(el / 360.0 * 29.53)) + " days";
  if (today <= dec21 && dec21 - today <= 45) { k = "Shortest day"; v = dec21 == today ? String("Today") : dshort((time_t)(dec21 * 86400L + 20 * 3600)) + " Dec"; }
  else if (today <= jun21 && jun21 - today <= 45) { k = "Longest day"; v = jun21 == today ? String("Today") : dshort((time_t)(jun21 * 86400L + 20 * 3600)) + " Jun"; }
  infoRow(C2, CW, ry + 44, k, v);
  // next highs and lows, over the next day or so (Mat, 2026-12-07)
  NC.hline(24, 776, 404, C_RULE);
  labelC(24, 425, "NEXT TIDES", C_DIM, 'l');
  int cx = 132, shown = 0;
  for (int i = 0; i < nTides && shown < 4; i++) {
    if ((long)tides[i].t <= nowW) continue;
    long tt = (long)tides[i].t; long dd = tt / 86400L - today; int sod = tt % 86400L;
    String w = String(dd == 0 ? "" : dd == 1 ? "Tmrw " : "") + hm12(sod / 60);
    bool hiT = tides[i].type == 'H';
    NC.text(cx, 425, hiT ? "\xE2\x86\x91" : "\xE2\x86\x93", NF_S14, hiT ? C_RAIN : C_DIM);
    int ww = NC.text(cx + 16, 425, w, NF_S13, C_TEXT);
    NC.text(cx + 16 + ww + 6, 425, String(tides[i].v, 1) + " ft", NF_R13, C_ACCENT);
    cx += 162; shown++;
  }
  if (!shown) NC.text(cx, 425, tideOk ? "No tide data" : "Loading\xE2\x80\xA6", NF_R13, C_DIM);
}

// ---------- today (on-device horoscope) ----------
static void signGlyphN(int sn, float cx, float cy, float sz, uint16_t c) {
  if (sn == 3) {                                             // Cancer: two commas with rings
    for (int sg = -1; sg <= 1; sg += 2) {
      float px = 0, py = 0;
      for (int i = 0; i <= 40; i++) {
        float t = PI * (1.20f + 0.78f * i / 40), X = cx + sg * (0.02f + .44f * cosf(t)) * sz, Y = cy + sg * (0.12f + .34f * sinf(t)) * sz;
        if (i) NC.line(px, py, X, Y, 2.6f, c); px = X; py = Y;
      }
      NC.ring(cx + sg * (-0.27f * sz), cy + sg * (0.11f * sz), .13f * sz, 2.6f, c);
    }
    return;
  }
  int el = sn % 4, mode = sn % 3; bool up = el == 0 || el == 2;
  float hw = sz * 0.36f, h = sz * 0.62f, ay = up ? cy - h / 2 : cy + h / 2, by = up ? cy + h / 2 : cy - h / 2;
  NC.line(cx, ay, cx - hw, by, 2.6f, c); NC.line(cx, ay, cx + hw, by, 2.6f, c); NC.line(cx - hw, by, cx + hw, by, 2.6f, c);
  if (el == 1 || el == 2) NC.line(cx - hw * 0.75f, cy, cx + hw * 0.75f, cy, 2.6f, c);
  if (mode == 0) NC.ring(cx, up ? ay - sz * 0.1f : ay + sz * 0.1f, sz * 0.07f, 2.2f, c);
  if (mode == 1) NC.line(cx, min(ay, by) - sz * 0.12f, cx, max(ay, by) + sz * 0.12f, 2.6f, c);
  if (mode == 2) NC.line(cx - hw, by + (up ? 7 : -7), cx + hw, by + (up ? 7 : -7), 2.6f, c);
}
static const char* const PLANET_NAME[5] = {"Mercury", "Venus", "Mars", "Jupiter", "Saturn"};
static String nextStationStr() {                             // next planet to turn retrograde or direct (cached per day)
  static long cDay = -1; static String cache;
  long day = localDayNumber(); if (day == cDay) return cache;
  double d0 = dayNumber(time(nullptr)); int best = -1; double bestD = 1e9; bool toRetro = false;
  for (int p = 0; p < 5; p++) {
    int b = B_MERCURY + p; bool r0 = bodyRetro(b, d0);
    for (int k = 1; k < 420; k++) if (bodyRetro(b, d0 + k) != r0) { if (k < bestD) { bestD = k; best = p; toRetro = !r0; } break; }
  }
  cache = "\xE2\x80\x93";
  if (best >= 0) { time_t t = time(nullptr) + (time_t)(bestD * 86400); struct tm a; localtime_r(&t, &a); char b[12]; strftime(b, sizeof b, "%d %b", &a); String ds = b; if (ds.charAt(0) == '0') ds.remove(0, 1);
    cache = String(PLANET_NAME[best]) + (toRetro ? " Rx " : " direct ") + ds; }
  cDay = day; return cache;
}
static String moonNextStr() {                                // when the Moon enters its next sign
  time_t t0 = time(nullptr); int s0 = (int)(bodyLon(B_MOON, dayNumber(t0)) / 30);
  for (time_t t = t0 + 3600; t < t0 + 4 * 86400; t += 3600) if ((int)(bodyLon(B_MOON, dayNumber(t)) / 30) != s0) {
    time_t a = t - 3600, b = t; for (int k = 0; k < 8; k++) { time_t m = (a + b) / 2; if ((int)(bodyLon(B_MOON, dayNumber(m)) / 30) != s0) b = m; else a = m; }
    struct tm lt, nt; localtime_r(&t0, &nt); localtime_r(&b, &lt);
    const char* wd[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};    // the day, not "tmrw" (Mat, 2026-12-08)
    String when = String(lt.tm_yday == nt.tm_yday ? "today" : wd[lt.tm_wday]) + " " + hm12t(b);
    when.replace(" PM", "p"); when.replace(" AM", "a");           // compact: fits the narrow column
    return String("\xE2\x86\x92 ") + SIGN_NAME[(s0 + 1) % 12] + " " + when;
  }
  return "\xE2\x80\x93";
}
static int wrapN(const String& s, const AAFont& f, int w, String* out, int maxL) {
  int n = 0; String line, word; String src = s + " ";
  for (unsigned i = 0; i < src.length(); i++) {
    char ch = src.charAt(i);
    if (ch == ' ' || ch == '\n') {
      String t = line.length() ? line + " " + word : word;
      if (NC.width(f, t) <= w || !line.length()) line = t; else { if (n >= maxL) return -1; out[n++] = line; line = word; }
      word = ""; if (ch == '\n' && line.length()) { if (n >= maxL) return -1; out[n++] = line; line = ""; }
    } else word += ch;
  }
  if (line.length()) { if (n >= maxL) return -1; out[n++] = line; }
  return n;
}
static void drawTodayN() {
  int sn = ownerSign(), v = todayVoice();
  header(String("TODAY  \xC2\xB7  ") + upper(String(SIGN_NAME[sn])));
  NC.vline(250, HDR_H, TAB_Y, C_RULE);
  NC.disc(52, 86, 30, C_SEL); signGlyphN(sn, 52, 86, 40, C_VIOLET);
  NC.text(98, 84, SIGN_NAME[sn], NF_D26, C_TEXT);
  String rg = SIGN_RANGE[sn]; rg.replace(" - ", " \xE2\x80\x93 ");
  NC.text(98, 104, rg, NF_R13, C_DIM);
  double d = dayNumber(time(nullptr));
  const char* bn[6] = {"MOON", "MERCURY", "VENUS", "MARS", "JUPITER", "SATURN"};
  const int bb[6] = {B_MOON, B_MERCURY, B_VENUS, B_MARS, B_JUPITER, B_SATURN};
  String retro = "";
  for (int i = 0; i < 6; i++) {
    int x = 20 + (i % 2) * 112, y = 140 + (i / 2) * 44;
    label(x, y, bn[i]);
    int w = NC.text(x, y + 22, SIGN_NAME[(int)(bodyLon(bb[i], d) / 30) % 12], NF_M18, C_TEXT);
    if (bodyRetro(bb[i], d)) { NC.text(x + w + 4, y + 22, "R", NF_L12, C_LATE); retro += String(retro.length() ? ", " : "") + PLANET_NAME[i - 1]; }
  }
  NC.hline(20, 230, 282, C_RULE);
  infoRow(20, 210, 306, "Season", SIGN_NAME[(int)(bodyLon(B_SUN, d) / 30) % 12]);
  infoRow(20, 210, 328, "Moon", moonNextStr());              // "Moon next" + value overlapped on the P4 (photo 2026-12-08)
  infoRow(20, 210, 350, "Retrograde", retro.length() ? retro : String("None"));
  infoRow(20, 210, 372, "Station", nextStationStr());          // was "Next station": value got cut off
  // reading
  int moonSn = (int)(bodyLon(B_MOON, dayNumber(localNoon())) / 30) % 12;
  String r = READINGS[v][moonSn * 12 + sn];
  const AAFont* tiers[3] = {&NF_Q27, &NF_Q22, &NF_S17}; const int lh[3] = {35, 29, 23};
  String lines[14]; int n = -1, t = 0;
  for (t = 0; t < 3; t++) { int m = wrapN(r, *tiers[t], 494, lines, 14); if (m > 0 && m * lh[t] <= 250) { n = m; break; } }
  if (n < 0) { t = 2; n = max(0, wrapN(r, NF_S17, 494, lines, 14)); }
  int y = 92;
  for (int i = 0; i < n; i++) { NC.text(278, y, lines[i], *tiers[t], C_TEXT); y += lh[t]; }
  (void)y;                                                     // no "after <voice>" credit: just the reading (Mat, 2026-12-07)
  // footer: phase, next new or full moon, next voice button
  double el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d)); bool waxing = el < 180;
  String ft = moonPhaseName(el); ft.toLowerCase(); ft.setCharAt(0, toupper(ft.charAt(0)));
  time_t nx = nextMoonPhase(time(nullptr), waxing ? 180 : 0);
  if (nx) { struct tm a; localtime_r(&nx, &a); char b2[20]; strftime(b2, sizeof b2, "%a %d %b", &a); String ds = b2; if (ds.charAt(4) == '0') ds.remove(4, 1); ft += String("  \xC2\xB7  ") + (waxing ? "full moon " : "new moon ") + ds; }
  NC.text(278, 414, ft, NF_R13, C_DIM);
  NC.rrect(626, 386, 152, 44, 22, C_EDGE); NC.rrect(627, 387, 150, 42, 21, C_CHIP);
  NC.text(702, 413, "NEXT VOICE \xE2\x86\x92", NF_L12, C_TEXT, 'm', 1);
  hit(616, 380, 172, 54, HA_VOICE);
}

// ---------- quote ----------
static void drawQuoteN() {
  long day = localDayNumber(); int idx = quoteToday(day); bool swapped = day == quoteSwapDay;
  header("QUOTE OF THE DAY");
  if (!swapped) {
    NC.rrect(598, 54, 182, 44, 22, C_SUN); NC.text(689, 81, "MOTIVATE ME \xE2\x86\x91", NF_L12, C_DARKTX, 'm', 1); hit(588, 48, 202, 56, HA_MOTIVATE);
    NC.rrect(578, 378, 202, 44, 22, C_EDGE); NC.rrect(579, 379, 200, 42, 21, C_CHIP);
    NC.text(679, 405, "DEMOTIVATE ME \xE2\x86\x93", NF_L12, C_SOFT, 'm', 1); hit(568, 372, 222, 58, HA_DEMOTIVATE);
  } else NC.text(780, 405, quoteSwapMood ? "MOTIVATED. ONE A DAY" : "DEMOTIVATED. ONE A DAY", NF_L12, C_DIM, 'r', 1);
  NC.text(24, 405, String("No. ") + (idx + 1) + "  \xC2\xB7  one swap a day", NF_R13, C_FAINT);
  String q = String("\xE2\x80\x9C") + QUOTES[idx] + "\xE2\x80\x9D";
  const AAFont* tiers[4] = {&NF_Q32, &NF_Q27, &NF_Q22, &NF_S17}; const int lh[4] = {42, 36, 30, 24};
  String lines[16]; int n = -1, t = 0;
  for (t = 0; t < 4; t++) { int m = wrapN(q, *tiers[t], 680, lines, 16); if (m > 0 && m * lh[t] + 40 <= 262) { n = m; break; } }
  if (n < 0) { t = 3; n = max(0, wrapN(q, NF_S17, 680, lines, 16)); }
  int blockH = n * lh[t] + 40, y = 106 + (262 - blockH) / 2 + lh[t] - 8;
  for (int i = 0; i < n; i++) { NC.text(400, y, lines[i], *tiers[t], C_TEXT, 'm'); y += lh[t]; }
  String au = String("\xE2\x80\x94  ") + QUOTE_AUTHORS[QUOTE_AUTHOR[idx]]; au.toUpperCase();
  NC.text(400, y + 14, au, NF_S13, C_DIM, 'm', 2);
}


// ---------- rain & cloud (Kitsap map, OK / chips = hour) ----------
static const int RM_W = 525, RM_H = 394;                    // map box, left of the side panel
static inline float landAt(int x, int y) { x = constrain(x, 0, 399); y = constrain(y, 0, 299); return bitAt(KITSAP_LAND, x, y) ? 1.f : 0.f; }
static inline float coastAt(int x, int y) { x = constrain(x, 0, 399); y = constrain(y, 0, 299); return bitAt(KITSAP_COAST, x, y) ? 1.f : 0.f; }
#define C_LAND2  NB_RGB(0x1E, 0x2A, 0x36)
#define C_SEA    NB_RGB(0x0A, 0x26, 0x42)
#define C_COAST  NB_RGB(0x46, 0x68, 0x86)
#define C_VEIL   NB_RGB(0xAA, 0xBA, 0xCA)
#define C_RAIN2  NB_RGB(0x40, 0x96, 0xF0)
#define C_RAIN3  NB_RGB(0x96, 0x82, 0xFF)
// ---------- colour layers for the rain map (prototype, Mat 2026-12-08: "add some color... heat, wind or other data") ----------
// More contrast (Mat, 2026-12-08: "pretty similar or washed out"): each layer's scale stretches to today's range
// on the map (temp, wind, water) and the colour is laid on more strongly. Bands with edge lines were tried and dropped.
// Air quality keeps the fixed US AQI scale, because its bands mean something (good / moderate / unhealthy).
static const uint32_t COL_TEMP[]  = {0x3B4CC0, 0x3FA9F5, 0x2EC4B6, 0x9BE15D, 0xF5D547, 0xF59A3B, 0xE8433B};
static const uint32_t COL_WIND[]  = {0x1F6F8B, 0x1F9A9A, 0x3CC48A, 0xC9D94A, 0xF5A33B, 0xE2456B, 0xA64AE0};
static const uint32_t COL_AQI[]   = {0x3CC48A, 0x3CC48A, 0xF5D547, 0xF5D547, 0xF59A3B, 0xF59A3B, 0xE2456B, 0xE2456B, 0xA64AE0};
static const uint32_t COL_WATER[] = {0x3B4CC0, 0x3FA9F5, 0x2EC4B6, 0x9BE15D, 0xF5D547};
static uint16_t colAt(const uint32_t* c, int n, float t) {          // t 0..1 along the colour list
  t = constrain(t, 0.0f, 1.0f) * (n - 1); int i = min((int)t, n - 2); float f = t - i; uint32_t a = c[i], b = c[i + 1];
  return NB_RGB((int)((a >> 16) + f * ((int)(b >> 16) - (int)(a >> 16))), (int)(((a >> 8) & 255) + f * ((int)((b >> 8) & 255) - (int)((a >> 8) & 255))), (int)((a & 255) + f * ((int)(b & 255) - (int)(a & 255))));
}
static LScale layerScale(int layer, RadarData& r, int h) {
  if (layer == 3) return {0, 200, 25, COL_AQI, 9, "AQI"};
  float mn = 1e9, mx = -1e9;
  for (int j = 0; j < RGY; j++) for (int i = 0; i < RGX; i++) {
    float v = layer == 1 ? r.temp[h][j][i] : layer == 2 ? r.wind[h][j][i] : r.sst[j][i];
    if (layer == 2 && v < 0) continue; mn = min(mn, v); mx = max(mx, v);
  }
  if (mn > mx) { mn = 0; mx = 1; }
  float round_ = layer == 4 ? 0.5f : 1, minSpan = layer == 1 ? 8 : layer == 2 ? 8 : 3;   // tight to today's range
  float lo = floorf(mn / round_) * round_, hi = ceilf(mx / round_) * round_;
  if (hi - lo < minSpan) { float c = (lo + hi) / 2; lo = floorf((c - minSpan / 2) / round_) * round_; hi = lo + minSpan; }
  if (layer == 2 && lo < 0) { hi -= lo; lo = 0; }
  if (layer == 1) { lo = floorf((mn - 4) / 5) * 5; hi = ceilf((mx + 4) / 5) * 5; return {lo, hi, 2, COL_TEMP, 7, "\xC2\xB0" "F"}; }   // a window of the fixed scale
  if (layer == 2) return {lo, hi, 2, COL_WIND, 7, "kt / mph"};
  return {lo, hi, 0.5f, COL_WATER, 5, "\xC2\xB0" "F"};
}
// Smooth gradient, no band lines (Mat, 2026-12-08: "no lines in the bands, maybe a steeper gradient").
// The S-curve pushes values away from the middle so neighbouring areas differ more in colour.
// Temperature uses one fixed scale every day, like a TV weather map (Mat, 2026-12-08: "reserve deep red for the hottest
// days on record, make the colour tone more universal"). Deep red starts at 100 F; the Seattle record is 108 F (June 2021).
struct TStop { float f; uint32_t rgb; };
static const TStop TEMP_ABS[] = {{0, 0x6B2FB3}, {15, 0x3F51E0}, {28, 0x3A8DF0}, {36, 0x2FC0E0}, {44, 0x2EC4A0}, {52, 0x6CD06A},
                                 {60, 0xC3DC4A}, {68, 0xF2D64B}, {76, 0xF5A93B}, {86, 0xEF6B32}, {96, 0xD93A2F}, {105, 0x8E1022}};
static uint16_t tempCol(float f) {
  const int n = sizeof(TEMP_ABS) / sizeof(TEMP_ABS[0]);
  if (f <= TEMP_ABS[0].f) f = TEMP_ABS[0].f; if (f >= TEMP_ABS[n - 1].f) f = TEMP_ABS[n - 1].f;
  int i = 1; while (i < n - 1 && f > TEMP_ABS[i].f) i++;
  float t = (f - TEMP_ABS[i - 1].f) / (TEMP_ABS[i].f - TEMP_ABS[i - 1].f); uint32_t c[2] = {TEMP_ABS[i - 1].rgb, TEMP_ABS[i].rgb};
  return colAt(c, 2, t);
}
static inline uint16_t layerCol(const LScale& s, float v) {
  if (s.c == COL_TEMP) return tempCol(v);
  float t = constrain((v - s.lo) / (s.hi - s.lo), 0.0f, 1.0f);
  if (s.c != COL_AQI) { t = t * t * (3 - 2 * t); t = t * t * (3 - 2 * t); }   // steeper in the middle (not AQI: fixed meaning)
  return colAt(s.c, s.n, t);
}
// ---------- wind direction on the WIND layer: streamlines (Mat picked them from four options, 2026-12-08) ----------
static void dirAt(RadarData& r, int h, float fx, float fy, float& dx, float& dy) {   // unit vector the wind blows TO, map pixels
  float s = 0, c = 0;                                              // average the direction as a vector (no 359/1 degree jump)
  float gx = fx * (RGX - 1) / 399.0f, gy = fy * (RGY - 1) / 299.0f; int x0 = min((int)gx, RGX - 2), y0 = min((int)gy, RGY - 2); float ax = gx - x0, ay = gy - y0;
  for (int k = 0; k < 4; k++) { int i = x0 + (k & 1), j = y0 + (k >> 1); float wgt = ((k & 1) ? ax : 1 - ax) * ((k >> 1) ? ay : 1 - ay);
    float a = (r.wdir[h][j][i] + 180 - 90) * DR; c += cosf(a) * wgt; s += sinf(a) * wgt; }
  float L = hypotf(c, s); dx = L > 0 ? c / L : 1; dy = L > 0 ? s / L : 0;
}
static void windDirOverlay(RadarData& r, int h, bool wide) {
  {                                                                // thin lines that follow the wind, faded tails
    for (int sj = 0; sj < 6; sj++) for (int si = 0; si < 8; si++) {
      float x = (si + 0.5f + (sj & 1) * 0.5f) * RM_W / 8.5f, y = (sj + 0.5f) * RM_H / 6.0f;
      float px[16], py[16]; int n = 0;
      for (int k = 0; k < 16; k++) {
        if (x < 2 || x > RM_W - 2 || y < 2 || y > RM_H - 2) break;
        if ((y < 54 && x < 300) || (y > RM_H - 56)) break;       // keep clear of the layer buttons and the legend row
        { float hx = wide ? (HOME_LON - WSF_VIEWS[WSF_REGION].lon0) * WSF_VIEWS[WSF_REGION].kx : rProjX(HOME_LON) * RM_W / 400;
          float hy = wide ? (WSF_VIEWS[WSF_REGION].lat1 - HOME_LAT) * WSF_VIEWS[WSF_REGION].ky : rProjY(HOME_LAT) * RM_H / 300;
          if (x > hx - (wide ? 80 : 16) && x < hx + (wide ? 16 : 80) && fabsf(y - hy) < 16) break; }   // and the HOME marker
        px[n] = x; py[n] = y + HDR_H; n++;
        float dx, dy; dirAt(r, h, x * 400 / RM_W, y * 300 / RM_H, dx, dy); x += dx * 5; y += dy * 5;
      }
      for (int k = 1; k < n; k++) NC.streak(px[k - 1], py[k - 1], px[k], py[k], 0.4f + 1.4f * (k - 1) / n, 0.4f + 1.4f * k / n, C_TEXT, 200 * (k - 1) / n, 200 * k / n);
      if (n > 2) { float ex = px[n - 1], ey = py[n - 1], dx = (px[n - 1] - px[n - 2]), dy = (py[n - 1] - py[n - 2]); float L = hypotf(dx, dy); if (L > 0) { dx /= L; dy /= L;
        NC.streak(ex, ey, ex - dx * 5 - dy * 4, ey - dy * 5 + dx * 4, 1.5f, 1.5f, C_TEXT, 200, 200); NC.streak(ex, ey, ex - dx * 5 + dy * 4, ey - dy * 5 - dx * 4, 1.5f, 1.5f, C_TEXT, 200, 200); } }
    }
  }
}
// Town temperatures on the TEMP layer (Mat, 2026-12-08: "regional locations with temps"). dx/dy: chip offset from the
// town dot so neighbours don't collide (set by hand per zoom). Temps read off the same grid as the colours.
struct TownT { const char* n; float lat, lon; int8_t dx, dy; };
static const TownT TOWNS_K[] = {{"Seattle", 47.606, -122.332, 8, -2}, {"Bremerton", 47.567, -122.633, -8, 14}, {"Everett", 47.979, -122.202, 8, 14},
  {"Tacoma", 47.253, -122.444, 8, -6}, {"Poulsbo", 47.736, -122.646, -8, -4}, {"Kingston", 47.799, -122.498, 8, -4},
  {"Gig Harbor", 47.329, -122.580, -8, -4}, {"Silverdale", 47.645, -122.695, -8, -6},
  {"Vashon", 47.447, -122.460, -8, -4}, {"SeaTac", 47.443, -122.302, 8, -4}};   // Port Orchard dropped, Vashon + SeaTac added (Mat, 2026-12-08)
static const TownT TOWNS_W[] = {{"Seattle", 47.606, -122.332, 8, -2}, {"Bremerton", 47.567, -122.633, -8, 14}, {"Everett", 47.979, -122.202, 8, -2},
  {"Tacoma", 47.253, -122.444, 8, -2}, {"Port Townsend", 48.117, -122.760, 8, -4}, {"Olympia", 47.038, -122.900, -8, -4},
  {"Port Angeles", 48.118, -123.430, -8, -4}, {"Victoria", 48.428, -123.365, 8, -4}, {"Bellingham", 48.750, -122.478, 8, 18}, {"Aberdeen", 46.975, -123.815, 8, -4},
  {"Neah Bay", 48.368, -124.625, 8, -4}, {"La Push", 47.909, -124.637, 8, 20}};   // Mt Olympus tried and dropped (Mat, 2026-12-08)
static void tempTowns(RadarData& r, int h, bool wide) {
  const WsfView& v = WSF_VIEWS[WSF_REGION];
  const TownT* T = wide ? TOWNS_W : TOWNS_K; int n = wide ? sizeof(TOWNS_W) / sizeof(TownT) : sizeof(TOWNS_K) / sizeof(TownT);
  for (int i = 0; i < n; i++) {
    float x, y, gx, gy;                                            // map pixel, and grid coordinate (0..399, 0..299)
    if (wide) { x = (T[i].lon - v.lon0) * v.kx; y = (v.lat1 - T[i].lat) * v.ky; gx = x * 400 / RM_W; gy = y * 300 / RM_H; }
    else { gx = rProjX(T[i].lon); gy = rProjY(T[i].lat); x = gx * RM_W / 400; y = gy * RM_H / 300; }
    if (x < 6 || x > RM_W - 6 || y < 6 || y > RM_H - 6) continue;
    y += HDR_H;
    if ((y < HDR_H + 56 && x < 300) || y > HDR_H + RM_H - 52) continue;   // under the buttons or the legend row
    float t = gridAt(r.temp[h], gx, gy);
    // chip: name, then the temperature in its map colour. No coloured dot in the chip: it read as the town's location
    // (Mat, 2026-12-08); the white dot on the map is the location.
    String nm = String(T[i].n), tv = String((int)roundf(t)) + "\xC2\xB0";
    int nw = NC.width(NF_S13, nm, 0), tw = NC.width(NF_S13, tv, 0), w = nw + tw + 24;
    int bx = T[i].dx >= 0 ? (int)x + T[i].dx : (int)x + T[i].dx - w, by = (int)y + T[i].dy - 11;
    bx = constrain(bx, 2, RM_W - w - 2);
    NC.disc(x, y, 3.5f, C_BG); NC.disc(x, y, 2.2f, C_TEXT);
    NC.rrect(bx, by, w, 20, 10, NB_RGB(0x08, 0x11, 0x1B));
    NC.text(bx + 9, by + 15, nm, NF_S13, C_TEXT);
    NC.text(bx + 9 + nw + 6, by + 15, tv, NF_S13, tempCol(t));
  }
}
static float layerVal(int layer, RadarData& r, int h, float fx, float fy) {
  return layer == 1 ? gridAt(r.temp[h], fx, fy) : layer == 2 ? gridAt(r.wind[h], fx, fy) : layer == 3 ? gridAt(r.aqi, fx, fy) : gridAt(r.sst, fx, fy);
}
static const char* LAYER_NAME[5] = {"RAIN", "TEMP", "WIND", "AIR", "WATER"};
static void layerLegend(const LScale& s) {                        // gradient bar with low / middle / high labels
  const int X = 12, Y = HDR_H + RM_H - 46, W = 330, BX = X + 12, UW = NC.width(NF_R16, s.unit), BW = W - 24 - UW - 18;
  NC.rrect(X, Y, W, 36, 6, C_BAR);
  for (int i = 0; i < BW; i++) NC.fill(BX + i, Y + 8, 1, 8, layerCol(s, s.lo + (s.hi - s.lo) * i / (BW - 1)));
  for (int k = 0; k < 3; k++) {
    float v = s.lo + (s.hi - s.lo) * k / 2, x = BX + (BW - 1) * k / 2.0f;
    String lab = String(v, s.hi - s.lo < 8 ? 1 : 0);
    if (s.c == COL_WIND) lab += String(" / ") + (int)roundf(v * 1.151f);          // wind: kt / mph (Mat, 2026-12-08)
    NC.text(x, Y + 30, lab, NF_L12, C_SOFT, k == 0 ? 'l' : k == 2 ? 'r' : 'm');
  }
  NC.text(X + W - 12, Y + 25, s.unit, NF_R16, C_TEXT, 'r');
}
static void drawRainN() {
  // Two zooms (Mat, 2026-12-08): Kitsap, or zoomed out to all of Puget Sound. Pinch or the toggle switches.
  bool wide = rainZoom == 1;
  RadarData& r = wide ? rd2 : rd; bool ok = (wide ? rd2Ok : rdOk) && (rainLayer < 3 || extrasOk);
  int h = min(radarHour, max(0, r.nHours - 1));
  { static const char* T[5] = {"RAIN & CLOUD", "TEMPERATURE", "WIND SPEED", "AIR QUALITY", "WATER TEMP"};
    header(String(T[rainLayer]) + (wide ? "  \xC2\xB7  PUGET SOUND" : "  \xC2\xB7  KITSAP")); }
  if (wide) drawCovMap(WSF_VIEWS[WSF_REGION], 0, HDR_H, C_LAND2, C_SEA, C_COAST, 2000);   // the 'region' view
  LScale sc = rainLayer > 0 ? layerScale(rainLayer, r, h) : LScale{0, 1, 1, COL_TEMP, 7, ""};
  for (int oy = 0; oy < RM_H; oy++) {
    float fy = (oy + 0.5f) * 300 / RM_H - 0.5f; int y0 = (int)floorf(fy); float wy = fy - y0;
    uint16_t* row = NC.fb + (HDR_H + oy) * 800;
    for (int ox = 0; ox < RM_W; ox++) {
      float fx = (ox + 0.5f) * 400 / RM_W - 0.5f; int x0 = (int)floorf(fx); float wx = fx - x0;
      uint16_t col; float lw = 1, shore = 0;
      if (wide) { col = row[ox]; shore = (col != C_LAND2 && col != C_SEA) ? 1 : 0; lw = col == C_SEA ? 0 : 1; }                                       // land/water already drawn (cached layer)
      else {
        float l = (landAt(x0, y0) * (1 - wx) + landAt(x0 + 1, y0) * wx) * (1 - wy) + (landAt(x0, y0 + 1) * (1 - wx) + landAt(x0 + 1, y0 + 1) * wx) * wy;
        float c = (coastAt(x0, y0) * (1 - wx) + coastAt(x0 + 1, y0) * wx) * (1 - wy) + (coastAt(x0, y0 + 1) * (1 - wx) + coastAt(x0 + 1, y0 + 1) * wx) * wy;
        col = NCanvas::mix(C_LAND2, C_SEA, (int)(l * 256)); lw = l; shore = c;
        if (c > 0) col = NCanvas::mix(C_COAST, col, (int)(c * 150));
      }
      if (ok && rainLayer > 0) {
        if (rainLayer != 4 || (!wide && lw < 0.5f)) {                    // water layer: water only
          col = NCanvas::mix(layerCol(sc, layerVal(rainLayer, r, h, fx, fy)), col, 225);
          if (rainLayer != 4 && lw < 0.5f) col = NCanvas::mix(0, col, 45);            // water a shade darker than land
          if (rainLayer != 4 && shore > 0.2f) col = NCanvas::mix(C_TEXT, col, (int)(min(1.0f, shore) * 120));   // keep the coastline
        }
      }
      else if (ok) {
        float cl = gridAt(r.cloud[h], fx, fy); if (cl > 20) col = NCanvas::mix(C_VEIL, col, (int)((cl - 20) * 0.4f));
        float v = gridAt(r.rain[h], fx, fy);
        if (v >= RAIN_MIN) col = v < 0.05f ? NCanvas::mix(C_RAIN, col, 115) : v < 0.2f ? NCanvas::mix(C_RAIN2, col, 150) : NCanvas::mix(C_RAIN3, col, 175);
      }
      row[ox] = col;
    }
  }
  if (ok && rainLayer == 2) windDirOverlay(r, h, wide);          // wind layer: streamlines
  if (ok && rainLayer == 1) tempTowns(r, h, wide);               // temperature layer: towns with their temps (mock, 2026-12-08)
  // Wind: one arrow only, in the side panel (Mat, 2026-12-08). Replaces the map-wide arrows of 1.7.2.
  float hx, hy;
  if (wide) {
    const WsfView& v = WSF_VIEWS[WSF_REGION];
    struct { const char* n; float lat, lon; } towns[] = {{"SEATTLE", 47.606, -122.332}, {"TACOMA", 47.253, -122.444}, {"EVERETT", 47.979, -122.202},
      {"PORT ANGELES", 48.118, -123.430}, {"VICTORIA", 48.428, -123.365}};
    if (rainLayer != 1) for (auto& t : towns) {                     // temperature layer: town chips with temps instead (below)
      float x = (t.lon - v.lon0) * v.kx, y = (v.lat1 - t.lat) * v.ky + HDR_H;
      NC.disc(x, y, 2.5f, C_SOFT); NC.text(x + 7, y + 4, t.n, NF_L12, C_SOFT, 'l', 1);
    }
    hx = (HOME_LON - v.lon0) * v.kx; hy = (v.lat1 - HOME_LAT) * v.ky + HDR_H;
  } else { hx = rProjX(HOME_LON) * RM_W / 400; hy = rProjY(HOME_LAT) * RM_H / 300 + HDR_H; }
  NC.disc(hx, hy, 9, C_BG); NC.disc(hx, hy, 6, C_TEXT);
  int lw = NC.width(NF_L12, "HOME", 1) + 12, lx0 = wide ? hx - 12 - lw : hx + 12;   // wide: label to the left, clear of SEATTLE
  NC.rrect(lx0, hy - 11, lw, 20, 4, C_BG); NC.text(lx0 + 6, hy + 4, "HOME", NF_L12, C_TEXT, 'l', 1);
  { // zoom toggle (pinch does the same)
    const int TW = 76, TH = 32, TX = RM_W - 12 - 2 * TW, TY = HDR_H + RM_H - 44;   // bottom right of the map
    NC.rrect(TX, TY, TW * 2, TH, TH / 2, C_BAR);
    NC.rrect(TX + (wide ? TW : 0) + 2, TY + 2, TW - 4, TH - 4, (TH - 4) / 2, C_ACCENT);
    NC.text(TX + TW / 2, TY + 21, "KITSAP", NF_L12, wide ? C_SOFT : C_BAR, 'm', 1);
    NC.text(TX + TW + TW / 2, TY + 21, "SOUND", NF_L12, wide ? C_BAR : C_SOFT, 'm', 1);
    hit(TX - 4, TY - 6, TW, TH + 12, HA_RZOOM0); hit(TX + TW, TY - 6, TW + 4, TH + 12, HA_RZOOM0 + 1);
  }
  // layer picker, top right of the map
  { static const int SHOWN[4] = {0, 1, 2, 4};                   // AIR left the map for the forecast page (Mat, 2026-12-08)
    for (int q = 0; q < 4; q++) {
      int k = SHOWN[q]; const int CW = 66, x = 12 + q * (CW + 4), y = HDR_H + 12;   // top left of the map
      NC.rrect(x, y, CW, 32, 16, k == rainLayer ? C_ACCENT : C_BAR);
      NC.text(x + CW / 2, y + 21, LAYER_NAME[k], NF_L12, k == rainLayer ? C_BAR : C_SOFT, 'm', 1);
      hit(x - 2, y - 6, CW + 4, 44, HA_LAYER0 + k);
    } }
  // legend
  if (rainLayer == 0) {
    NC.rrect(12, HDR_H + RM_H - 38, 312, 28, 6, C_BAR);
    const uint16_t lc[4] = {C_RAIN, C_RAIN2, C_RAIN3, C_VEIL}; const char* ln[4] = {"Light", "Moderate", "Heavy", "Cloud"};
    int lx = 24;
    for (int i = 0; i < 4; i++) { NC.rrect(lx, HDR_H + RM_H - 29, 14, 10, 2, lc[i]); lx += 20 + NC.text(lx + 20, HDR_H + RM_H - 19, ln[i], NF_R13, C_SOFT) + 14; }
  } else layerLegend(sc);
  if (ok && rainLayer == 1 && wide) {                              // Ocean Shores sits under the scale bar: chip above it, elbow line to the town
    const WsfView& v = WSF_VIEWS[WSF_REGION];                  // (Mat, 2026-12-08: "ocean shores with a little line to it")
    float x = (-124.157f - v.lon0) * v.kx, my = (v.lat1 - 46.973f) * v.ky, y = my + HDR_H;
    float t = gridAt(r.temp[h], x * 400 / RM_W, my * 300 / RM_H);
    String nm = "Ocean Shores", tv = String((int)roundf(t)) + "\xC2\xB0";
    int nw = NC.width(NF_S13, nm, 0), tw = NC.width(NF_S13, tv, 0), w = nw + tw + 24, bx = 8, by = HDR_H + RM_H - 76;
    uint16_t lc = C_SOFT;
    NC.line(4, by + 10, 4, y, 1.6f, lc); NC.line(4, y, x - 4, y, 1.6f, lc); NC.line(4, by + 10, bx, by + 10, 1.6f, lc);
    NC.disc(x, y, 3.5f, C_BG); NC.disc(x, y, 2.2f, C_TEXT);
    NC.rrect(bx, by, w, 20, 10, NB_RGB(0x08, 0x11, 0x1B));
    NC.text(bx + 9, by + 15, nm, NF_S13, C_TEXT); NC.text(bx + 9 + nw + 6, by + 15, tv, NF_S13, tempCol(t));
  }
  // side panel: always the Kitsap grid (finer around home)
  int hk = min(radarHour, max(0, rd.nHours - 1));
  const int PX = RM_W + 20, PW = 800 - RM_W - 40;
  NC.vline(RM_W, HDR_H, TAB_Y, C_RULE);
  float rh = rProjX(HOME_LON), rv = rProjY(HOME_LAT);
  if (rainLayer == 0) {
    label(PX, 66, "RAIN HERE");
    float v0 = rdOk ? gridAt(rd.rain[0], rh, rv) : 0;
    const char* now = !rdOk ? "Waiting for data" : v0 < RAIN_MIN ? "Dry now" : v0 < 0.05f ? "Light rain now" : v0 < 0.2f ? "Rain now" : "Heavy rain now";
    NC.text(PX, 96, now, NF_S24, C_TEXT);
    String sum = rdOk ? radarSummary(rd) : String("");
    if (sum.length()) { String lines[2]; int n = wrapN(sum, NF_R16, PW, lines, 2); for (int i = 0; i < max(0, n); i++) NC.text(PX, 120 + i * 20, lines[i], NF_R16, C_RAIN); }
  } else {                                                       // colour layer: the value at home, big, in its ramp colour
    static const char* L[5] = {"", "TEMPERATURE HERE", "WIND HERE", "AIR QUALITY HERE", "WATER NEAR HOME"};
    label(PX, 66, L[rainLayer]);
    float v = layerVal(rainLayer, rd, hk, rh, rv);
    uint16_t vc = layerCol(sc, v);
    String big = String((int)roundf(v)) + (rainLayer == 2 ? " kt" : rainLayer == 3 ? "" : "\xC2\xB0");
    int bw = NC.text(PX, 128, big, NF_D40, C_TEXT);
    NC.rrect(PX + bw + 12, 104, 14, 14, 7, vc);
    const char* sub = rainLayer == 1 ? "Warmest to the south-east" : rainLayer == 2 ? "Gusty in the north" : rainLayer == 3 ? (v <= 50 ? "Good" : v <= 100 ? "Moderate" : "Unhealthy for some") : "Sea surface temperature";
    if (rainLayer == 2) {
      NC.text(PX, 156, String((int)roundf(v * 1.151f)) + " mph", NF_S17, C_TEXT); NC.text(PX, 180, sub, NF_R16, C_SOFT);
    }
    else NC.text(PX, 156, sub, NF_R16, C_SOFT);
  }
  // next 2 hours in 15-minute steps (from the weather forecast)
  const int BY = 232, BH = 72;
  if (wx.nQ > 0) {
    float mx = 0.02f; for (int i = 0; i < wx.nQ; i++) mx = max(mx, wx.qRain[i]);
    int bw = (PW - 4 * (wx.nQ - 1)) / wx.nQ;
    for (int i = 0; i < wx.nQ; i++) {
      int bh = wx.qRain[i] > 0.001f ? max(4, (int)(wx.qRain[i] / mx * BH)) : 3;
      NC.rrect(PX + i * (bw + 4), BY - bh, bw, bh, 2, wx.qRain[i] > 0.001f ? C_RAIN : C_RULE);
    }
    NC.text(PX, BY + 17, "NOW", NF_L12, C_DIM); NC.text(PX + PW / 2, BY + 17, "+1H", NF_L12, C_DIM, 'm'); NC.text(PX + PW, BY + 17, "+2H", NF_L12, C_DIM, 'r');
  } else NC.text(PX, BY, "No 2-hour forecast", NF_R13, C_DIM);
  infoRow(PX, PW, BY + 46, "Cloud cover", rdOk ? String((int)roundf(gridAt(rd.cloud[hk], rh, rv))) + "%" : String("\xE2\x80\x93"));
  infoRow(PX, PW, BY + 68, "Rain so far today", isnan(wx.rainToday) ? String("\xE2\x80\x93") : String(wx.rainToday, 2) + " in");
  {                                                              // wind at home: knots first (water), mph too
    String wv = "\xE2\x80\x93"; int wd = -1;
    if (rdOk && gridAt(rd.wind[hk], rh, rv) >= 0) { float kt = gridAt(rd.wind[hk], rh, rv); wd = (int)gridAt(rd.wdir[hk], rh, rv);
      wv = String((int)roundf(kt)) + " kt " + compass(wd) + " \xC2\xB7 " + (int)roundf(kt * 1.151f) + " mph"; }
    else if (!isnan(wx.wind)) { wd = wx.windDir; wv = String((int)roundf(wx.wind * 0.869f)) + " kt " + compass(wd) + " \xC2\xB7 " + (int)roundf(wx.wind) + " mph"; }
    infoRow(PX, PW, BY + 90, "Wind", wv);
    if (wd >= 0) {                                                 // the one wind arrow (points where the wind blows to)
      float a = (wd + 180 - 90) * DR, cx = PX + PW - NC.width(NF_S13, wv.c_str(), 0) - 14, cy = BY + 85;
      NC.windMark(cx, cy, a, 18, C_TEXT, 230);
    }
  }
  const char* steps[4] = {"NOW", "+1H", "+2H", "+3H"};
  int cw = (PW - 24) / 4;
  for (int k = 0; k < 4; k++) {
    int x = PX + k * (cw + 8);
    NC.rrect(x, 380, cw, 40, 20, k == hk ? C_ACCENT : C_CHIP);
    NC.text(x + cw / 2, 405, steps[k], NF_S13, k == hk ? C_BAR : C_SOFT, 'm', 1);
    if (k < max(1, rd.nHours)) hit(x - 4, 374, cw + 8, 56, HA_HOUR0 + k);
  }
}

// ---------- calendar ----------
static String fitN(const String& s, const AAFont& f, int w) {
  if (NC.width(f, s) <= w) return s;
  String t = s; while (t.length() > 1 && NC.width(f, t + "\xE2\x80\xA6") > w) t.remove(t.length() - 1);
  return t + "\xE2\x80\xA6";
}
static void drawCalendarN() {
  header("CALENDAR");
  struct tm lt; getLocalTime(&lt, 50);
  int y = lt.tm_year + 1900, m = lt.tm_mon + 1;
  const char* mon[12] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
  const char* wdn[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
  NC.vline(360, HDR_H, TAB_Y, C_RULE);
  int w = NC.text(24, 112, String(lt.tm_mday), NF_D52, C_TEXT);
  NC.text(24 + w + 16, 88, String(mon[m - 1]) + " " + y, NF_M22, C_TEXT);
  NC.text(24 + w + 16, 110, wdn[lt.tm_wday], NF_R16, C_DIM);
  const int GX = 24, GW = 312, CW = GW / 7, GY = 140;
  const char* dn = "SMTWTFS";
  for (int j = 0; j < 7; j++) { char b[2] = {dn[j], 0}; NC.text(GX + j * CW + CW / 2, GY, b, NF_L12, C_DIM, 'm'); }
  NC.hline(GX, GX + GW, GY + 8, C_RULE);
  long first = daysFromCivil(y, m, 1); int fw = weekdayFromDays(first), nd = daysInMonth(y, m);
  for (int d = 1; d <= nd; d++) {
    int idx = fw + d - 1, rr = idx / 7, j = idx % 7, cx = GX + j * CW + CW / 2, cy = GY + 30 + rr * 46;
    bool ev = calHasEvent(first + d - 1), sel = first + d - 1 == calSel;
    if (d == lt.tm_mday) NC.disc(cx, cy - 5, 17, C_ACCENT);
    if (sel) { NC.ring(cx, cy - 5, 19, 2.0f, C_TEXT); }
    NC.text(cx, cy + 1, String(d), NF_R16, d == lt.tm_mday ? C_BAR : d < lt.tm_mday ? C_FAINT : C_TEXT, 'm');
    if (ev) NC.disc(cx, cy + 15, 2.5f, C_LATE);
    hit(GX + j * CW, cy - 28, CW, 46, HA_DAY0 + d);                // tap a day (Mat, 2026-12-08)
  }
  // right side: "coming up" (Little Things today and tomorrow + events), or the tapped day. No "add your link" hint (Mat, 2026-12-08)
  const int EX = 380, EW = 396;
  long today = daysFromCivil(y, m, lt.tm_mday);
  const char* wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  const char* mo3[12] = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
  bool picked = calSel >= 0;
  if (picked) { int yr, mo, dd; civilFromDays(calSel, yr, mo, dd);
    labelC(EX + 14, 66, calSel == today ? String("TODAY") : calSel == today + 1 ? String("TOMORROW") : String(wd[weekdayFromDays(calSel)]) + " " + dd + " " + mo3[mo - 1], C_ACCENT, 'l');
    labelC(EX + EW - 14, 66, "TAP AGAIN FOR COMING UP", C_DIM, 'r'); }
  else labelC(EX + 14, 66, "COMING UP", C_DIM, 'l');
  CalItem it[5]; int ni = calItems(picked ? calSel : -1, it, 5);
  if (ni == 0) { NC.text(EX + 14, 104, picked ? "Nothing that day" : calOk || cfgIcal.length() == 0 ? "Nothing scheduled" : "Loading calendar\xE2\x80\xA6", NF_M22, C_SOFT); return; }
  int yy = 78;
  for (int i = 0; i < ni; i++) {
    const CalEvt& e = *it[i].e;
    long d = (long)(e.t / 86400L); int yr, mo, dd; civilFromDays(d, yr, mo, dd);
    String day = d == today ? String("TODAY") : d == today + 1 ? String("TOMORROW") : String(wd[weekdayFromDays(d)]) + " " + dd;
    long sod = e.t % 86400L;
    String tm_ = it[i].little ? String("LITTLE THING") : e.allDay ? String("ALL DAY") : hm12(sod / 60);
    if (!picked && d == today) NC.rrect(EX, yy, EW, 64, 8, C_SEL);
    if (picked) labelC(EX + 14, yy + 22, tm_, it[i].little ? C_RAIN : C_DIM, 'l');
    else { labelC(EX + 14, yy + 22, day, d == today ? C_ACCENT : C_DIM, 'l'); labelC(EX + EW - 14, yy + 22, tm_, it[i].little ? C_RAIN : C_DIM, 'r'); }
    const AAFont& tf = it[i].little ? NF_Q22 : NF_M18;
    NC.text(EX + 14, yy + 48, fitN(e.title, tf, EW - 28), tf, it[i].little ? C_SOFT : C_TEXT);
    yy += 70;
  }
}

// ---------- QR (native) ----------
static int qrN(const String& text, int x, int y, int maxPx) {
  static QR q;
  if (!q.encode(text.c_str())) { NC.text(x, y + 20, "QR too long", NF_R13, C_DIM); return 0; }
  int n = q.size + 4, s = max(1, maxPx / n);
  NC.rrect(x, y, n * s, n * s, 8, C_TEXT);
  for (int r = 0; r < q.size; r++) for (int c = 0; c < q.size; c++) if (q.get(c, r)) NC.fill(x + (c + 2) * s, y + (r + 2) * s, s, s, C_BAR);
  return n * s;
}

// ---------- page manager (hold the tabs) ----------
static void drawManagerN() {
  header("PAGES");
  NC.vline(550, HDR_H, TAB_Y, C_RULE);
  for (int i = 0; i < NPG_LIVE; i++) {
    int pg = pgOrder[i], y = HDR_H + 10 + i * 34; bool cur = i == mgrCursor, on = pageOn(pg);
    if (cur) { NC.rrect(14, y, 522, 31, 6, mgrGrab ? C_LATE : C_ACCENT); NC.rrect(15, y + 1, 520, 29, 5, C_SEL); }
    NC.rrect(26, y + 5, 38, 21, 10, on ? C_ACCENT : C_RULE); NC.disc(on ? 54 : 36, y + 15.5f, 7.5f, on ? C_BAR : C_FAINT);
    NC.text(78, y + 21, PAGES[pg].name, cur ? NF_S17 : NF_R16, on ? C_TEXT : C_TAB);
    if (PAGES[pg].legacy) labelC(520, y + 20, "OLDER", C_FAINT, 'r');
    if (cur && mgrGrab) labelC(PAGES[pg].legacy ? 460 : 520, y + 20, "MOVING", C_LATE, 'r');
    hit(14, y, 522, 32, HA_ROW0 + i);
  }
  const int CX = 675;
  labelC(CX, 66, "CHANGE SETTINGS", C_DIM, 'm');                  // wording: Mat, 2026-12-18
  if (WiFi.status() == WL_CONNECTED) {
    int qw = qrN(String("http://") + WiFi.localIP().toString() + "/?pin=" + cfgPin, CX - 64, 78, 128);
    int y = 78 + qw;
    NC.text(CX, y + 20, "Scan with your phone's camera", NF_R13, C_TEXT, 'm');
    NC.text(CX, y + 38, "Phone must be on the same Wi-Fi", NF_R13, C_DIM, 'm');
    NC.text(CX, y + 64, String("Or type ") + slugName(cfgName, true) + ".local", NF_S17, C_TEXT, 'm');
    NC.text(CX, y + 84, String("or ") + WiFi.localIP().toString(), NF_R13, C_DIM, 'm');
    NC.text(CX, y + 114, String("PIN ") + cfgPin, NF_S24, C_TEXT, 'm', 2);
    if (battPct >= 0) NC.text(CX, y + 136, String("Battery ") + battPct + "%", NF_R13, C_DIM, 'm');
  } else NC.text(CX, 140, "No Wi-Fi", NF_M18, C_SOFT, 'm');
  NC.text(CX, 420, "Two fingers 5 s: WiFi setup", NF_R13, C_FAINT, 'm');
}

// ---------- setup, done, update screens ----------
static void wrapLines(const String& s, const AAFont& f, int x, int y, int w, int lh, uint16_t c, int maxL) {
  String lines[6]; int n = wrapN(s, f, w, lines, min(6, maxL));
  if (n < 0) n = wrapN(s, f, w, lines, 6); for (int i = 0; i < max(0, n) && i < maxL; i++) NC.text(x, y + i * lh, lines[i], f, c);
}
static void stepN(int x, int y, const char* num, const String& title, const String& body) {
  NC.disc(x + 16, y + 16, 16, C_SEL); NC.text(x + 16, y + 22, num, NF_S14, C_ACCENT, 'm');
  NC.text(x + 46, y + 14, title, NF_S17, C_TEXT);
  wrapLines(body, NF_R13, x + 46, y + 36, 400, 19, C_DIM, 2);
}
static void bottomBar(const char* left, const String& right) {
  NC.fill(0, TAB_Y, 800, 480 - TAB_Y, C_BAR); NC.hline(0, 800, TAB_Y, C_RULE);
  NC.rrect(6, TAB_Y + 5, 220, 36, 18, C_CHIP); NC.text(116, TAB_Y + 28, left, NF_L12, C_TEXT, 'm', 1);
  NC.text(786, TAB_Y + 28, right, NF_R13, C_FAINT, 'r');
}

// ---------- splash and welcome (mockups, 2026-12-18) ----------
static void ferryIconN(float cx, float cy, float s, uint16_t c) {
  float L = 150 * s, H = 20 * s, x0 = cx - L / 2;
  float hx[4] = {x0, x0 + L, x0 + L - 12 * s, x0 + 12 * s}, hy[4] = {cy, cy, cy + H, cy + H};
  NC.poly(hx, hy, 4, c);
  NC.rrect(x0 + 18 * s, cy - 14 * s, L - 36 * s, 15 * s, 2 * s, c);
  NC.rrect(x0 + 32 * s, cy - 28 * s, L - 64 * s, 15 * s, 2 * s, c);
  for (int i = 0; i < 7; i++) NC.rrect(x0 + 38 * s + i * 11 * s, cy - 24 * s, 6 * s, 5 * s, 1, C_BG);
  NC.rrect(cx - 14 * s, cy - 40 * s, 28 * s, 13 * s, 2 * s, c);
  NC.rrect(cx - 3 * s, cy - 52 * s, 6 * s, 13 * s, 1, c);
  for (int k = 0; k < 3; k++) for (float x = x0 - 24; x < x0 + L + 24; x += 2)
    NC.line(x, cy + H + 9 * s + k * 8 * s + 3 * sinf((x + k * 9) * 0.09f), x + 2, cy + H + 9 * s + k * 8 * s + 3 * sinf((x + 2 + k * 9) * 0.09f), 2.0f, k ? C_EDGE : C_RAIN);
}
static void drawSplashN() {
  NC.clear(C_BG);
  ferryIconN(400, 200, 1.6f, C_ACCENT);
  NC.text(400, 320, "Next Boat", NF_D40, C_TEXT, 'm');
  NC.text(400, 360, "FERRIES  \xC2\xB7  WEATHER  \xC2\xB7  YOUR DAY", NF_L12, C_DIM, 'm', 2);
  NC.text(400, 452, String("Version ") + FW_VERSION, NF_R13, C_FAINT, 'm');
}
static void drawWelcomeN() {
  header("WELCOME  \xC2\xB7  STEP 1 OF 3");
  NC.text(28, 104, "Hello.", NF_D40, C_TEXT);
  NC.text(28, 138, "This device shows the next ferry, the weather", NF_M18, C_SOFT);
  NC.text(28, 162, "and your day at a glance.", NF_M18, C_SOFT);
  ferryIconN(640, 112, 0.9f, C_ACCENT);
  NC.hline(28, 772, 192, C_RULE);
  labelC(28, 214, "SETUP TAKES ABOUT 3 MINUTES. YOU\xE2\x80\x99LL NEED:", C_DIM, 'l');
  const char* need[3] = {"Your phone", "Your Wi-Fi password (2.4 GHz Wi-Fi)", "A free WSDOT ferry key \xE2\x80\x94 the setup page links to it"};
  for (int i = 0; i < 3; i++) { NC.disc(40, 250 + i * 44 - 6, 5, C_ACCENT); NC.text(58, 250 + i * 44, need[i], NF_M18, C_TEXT); }
  bottomBar("LATER (LEFT HALF)", "");
  NC.rrect(574, TAB_Y + 5, 220, 36, 18, C_ACCENT); NC.text(684, TAB_Y + 28, "START (RIGHT HALF)", NF_L12, C_BAR, 'm', 1);
}
static void drawSetupN() {
  header("SET UP THIS DISPLAY  \xC2\xB7  STEP 2 OF 3");
  NC.vline(500, HDR_H, TAB_Y, C_RULE);
  NC.text(28, 84, "Let\xE2\x80\x99s get it on your WiFi.", NF_S24, C_TEXT);
  stepN(28, 106, "1", "Scan with your phone\xE2\x80\x99s camera", String("It connects your phone to the display (") + setupSsid + ", password " + setupPass + ").");   // wording: Mat, 2026-12-18
  stepN(28, 180, "2", "Setup opens on your phone", "If it doesn\xE2\x80\x99t, open a browser and go to 192.168.4.1.");
  stepN(28, 254, "3", "Pick your home WiFi and save", "The display restarts and shows the ferries.");
  if (setupMsg.length()) { NC.rrect(28, 330, 450, 92, 8, C_CHIP); wrapLines(setupMsg, NF_R16, 44, 358, 418, 22, C_LATE2, 3); }
  int qw = qrN(wifiQR(setupSsid, setupPass), 540, 66, 230);
  NC.text(540 + qw / 2, 66 + qw + 26, "Point your phone camera here", NF_R13, C_DIM, 'm');
  bottomBar("CANCEL (LEFT HALF)", "Closes by itself in 15 min");
}
static void drawDoneN() {
  String nm = cfgName; nm.toUpperCase();
  header(nm + "  \xC2\xB7  CONNECTED  \xC2\xB7  STEP 3 OF 3");
  NC.text(28, 96, "All set.", NF_D40, C_TEXT);
  int y = 150;
  auto row = [&](bool ok, const String& s) {
    NC.disc(40, y - 6, 10, ok ? C_ACCENT : C_RULE);
    NC.text(40, y - 1, ok ? "\xE2\x9C\x93" : "\xE2\x80\x93", NF_S13, C_BAR, 'm');
    NC.text(62, y, fitN(s, NF_M18, 420), NF_M18, ok ? C_TEXT : C_DIM); y += 40;
  };
  row(true, String("WiFi: ") + cfgSsid);
  row(doneKeyOk, doneKeyOk ? String("WSDOT key accepted") : String("WSDOT key not accepted"));
  row(doneGeoOk, doneGeoOk ? String("Weather for ") + cfgPlace : String("Town not found, using the last one"));
  row(cfgIcal.length() > 0, cfgIcal.length() ? String("Calendar link saved") : String("Calendar not set"));
  int qw = qrN(String("http://") + WiFi.localIP().toString() + "/?pin=" + cfgPin, 560, 60, 180);
  NC.text(560 + qw / 2, 60 + qw + 24, "TO CHANGE SETTINGS LATER", NF_L12, C_DIM, 'm', 1);
  NC.text(560 + qw / 2, 60 + qw + 46, String("Scan this, or go to ") + slugName(cfgName, true) + ".local", NF_R13, C_TEXT, 'm');
  NC.text(560 + qw / 2, 60 + qw + 64, String("or ") + WiFi.localIP().toString(), NF_R13, C_DIM, 'm');
  NC.text(560 + qw / 2, 60 + qw + 94, String("PIN ") + cfgPin, NF_S24, C_TEXT, 'm', 2);
  NC.fill(0, TAB_Y, 800, 480 - TAB_Y, C_BAR); NC.hline(0, 800, TAB_Y, C_RULE);
  NC.text(20, TAB_Y + 28, "Starting in 30 s", NF_R13, C_FAINT);
  NC.rrect(574, TAB_Y + 5, 220, 36, 18, C_ACCENT); NC.text(684, TAB_Y + 28, "GO NOW (RIGHT HALF)", NF_L12, C_BAR, 'm', 1);
}
static void drawUpdateN() {
  header("UPDATING");
  NC.text(400, 200, "Updating firmware", NF_S24, C_TEXT, 'm');
  NC.text(400, 236, updMsg, NF_M18, C_ACCENT, 'm');
  NC.text(400, 270, "Keep it plugged in", NF_R16, C_DIM, 'm');
}
// render() calls this first: screens that have a colour version are drawn here
bool nativeRender(void (*fn)()) {
  if (!ncReady()) return false;
  void (*body)() = nullptr; bool tabs = false, mgr = false;
  if (fn == drawPageManager) { body = drawManagerN; mgr = true; }
  else if (fn == drawSetupScreen) body = drawSetupN;
  else if (fn == drawSplashA) body = drawSplashN;
  else if (fn == drawWelcomeA) body = drawWelcomeN;
  else if (fn == drawDoneScreen) body = drawDoneN;
  else if (fn == drawUpdateScreen) body = drawUpdateN;
  else if (fn == drawRadarA) { body = drawRainN; tabs = true; }
  else if (fn == drawCalendarA) { body = drawCalendarN; tabs = true; }
  if (!body) return false;
  NC.clear(C_BG); nHits = 0; body(); NC.noClip();
  if (mgr) managerBar(); else if (tabs) tabBar();
  nativePush();
  return true;
}


// ---------- cached map layers: maps that never change are drawn once, then copied (faster swipes) ----------
struct LayerCache { int key; int16_t x, y, w, h; uint16_t* buf; };
static LayerCache layers[12]; static int nLayers = 0;
static bool layerRestore(int key) {
  for (int i = 0; i < nLayers; i++) if (layers[i].key == key) {
    for (int r = 0; r < layers[i].h; r++) memcpy(NC.fb + (layers[i].y + r) * 800 + layers[i].x, layers[i].buf + r * layers[i].w, layers[i].w * 2);
    return true;
  }
  return false;
}
static void layerSave(int key, int x, int y, int w, int h) {
  if (nLayers >= 12) return;
#ifdef SIM_HOST
  uint16_t* b = (uint16_t*)malloc(w * h * 2);
#else
  uint16_t* b = (uint16_t*)heap_caps_malloc(w * h * 2, MALLOC_CAP_SPIRAM);
#endif
  if (!b) return;
  for (int r = 0; r < h; r++) memcpy(b + r * w, NC.fb + (y + r) * 800 + x, w * 2);
  layers[nLayers++] = {key, (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, b};
}

// ---------- all-routes map and route views (Mat, 2026-12-07; maps from tools/genwsfmaps.py) ----------
static void drawWsfMap(const WsfView& v, int x0, int y0, uint16_t land) {         // run-length land coverage -> land, water, shore
  drawCovMap(v, x0, y0, land, C_WATER, C_SHORE, 1000 + (int)(&v - WSF_VIEWS));
}
static void drawCovMap(const WsfView& v, int x0, int y0, uint16_t land, uint16_t water, uint16_t shore, int key) {
  if (layerRestore(key)) return;
  uint32_t px = 0, total = (uint32_t)v.w * v.h;
  for (uint32_t i = 0; i + 1 < v.len && px < total; i += 2) {
    uint8_t a = pgm_read_byte(&v.rle[i]), b = pgm_read_byte(&v.rle[i + 1]);
    int c = a >> 4, n = ((a & 15) << 8) | b;
    float w = c / 15.0f, edge = 4 * w * (1 - w);
    uint16_t col = NCanvas::mix(land, water, c * 17);
    if (edge > 0.05f) col = NCanvas::mix(shore, col, (int)(edge * 200));
    for (int k = 0; k < n && px < total; k++, px++) {
      int x = px % v.w, y = px / v.w;
      NC.px(x0 + x, y0 + y, col);
    }
  }
  layerSave(key, x0, y0, v.w, v.h);
}
static int routeIdx(const String& code) { for (int i = 0; i < WSF_NROUTES; i++) if (code == WSF_ROUTES[i].code) return i; return -1; }
static const WsfTerm* termById(int id) { for (int i = 0; i < WSF_NTERMS; i++) if (WSF_TERMS[i].id == id) return &WSF_TERMS[i]; return nullptr; }
static void routeLines(const VXf& m, int r, bool solid, uint16_t c) {
  for (int l = 0; l < WSF_ROUTES[r].nLeg; l++) {
    const WsfLeg& g = WSF_ROUTES[r].leg[l]; float carry = 0;
    for (int i = 0; i + 1 < g.n; i++) {
      float x0 = m.x(g.pts[i][1]), y0 = m.y(g.pts[i][0]), x1 = m.x(g.pts[i + 1][1]), y1 = m.y(g.pts[i + 1][0]);
      if (solid) { NC.line(x0, y0, x1, y1, 2.2f, c); continue; }
      float L = hypotf(x1 - x0, y1 - y0);
      for (float t = carry; t < L; t += 9) NC.disc(x0 + (x1 - x0) * t / L, y0 + (y1 - y0) * t / L, 1.3f, c);
      carry = fmodf(carry - L, 9); if (carry < 0) carry += 9;
    }
  }
}
// route nearest a point on the overview map (within 26 px), or -1
int wsfRouteAt(int x, int y) {
  if (x >= WSF_VIEWS[0].w || y < HDR_H || y >= HDR_H + WSF_VIEWS[0].h) return -1;
  VXf m{&WSF_VIEWS[0], 0, HDR_H}; int best = -1; float bd = 26;
  for (int r = 0; r < WSF_NROUTES; r++) for (int l = 0; l < WSF_ROUTES[r].nLeg; l++) {
    const WsfLeg& g = WSF_ROUTES[r].leg[l];
    for (int i = 0; i + 1 < g.n; i++) {
      float ax = m.x(g.pts[i][1]), ay = m.y(g.pts[i][0]), bx = m.x(g.pts[i + 1][1]), by = m.y(g.pts[i + 1][0]);
      float dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy, t = L2 > 0 ? constrain(((x - ax) * dx + (y - ay) * dy) / L2, 0.0f, 1.0f) : 0;
      float d = hypotf(x - (ax + t * dx), y - (ay + t * dy)); if (d < bd) { bd = d; best = r; }
    }
  }
  return best;
}
static int routeLate(int r) { int w = -1; for (int i = 0; i < nAllB; i++) if (allB[i].route == WSF_ROUTES[r].code && !allB[i].atDock) w = max(w, allB[i].late); return w; }
static String routeNext(int r) {                                 // earliest cached departure on the route
  String best = ""; long bm = 1L << 30, now = nowMinutes();
  for (int k = 0; k < WSF_ROUTES[r].nTerm; k++) { int id = WSF_ROUTES[r].term[k];
    for (int i = 0; i < ntdep[id]; i++) { long mm = minutesFromIso(tdep[id][i].time); if (mm >= now && mm < bm) { bm = mm; best = tdep[id][i].time; } } }
  return best.length() ? hmAP(best) : String("");
}
static void allRoutesBtn() { NC.rrect(12, HDR_H + 12, 142, 36, 18, C_EDGE); NC.rrect(13, HDR_H + 13, 140, 34, 17, C_BAR); NC.text(83, HDR_H + 35, "\xE2\x80\xB9 ALL ROUTES", NF_L12, C_TEXT, 'm', 1); hit(4, HDR_H + 4, 160, 52, HA_ALLROUTES); }
static void routeRail(int cur) {
  NC.rrect(776, HDR_H + 30, 18, 8 * 15 + 10, 9, C_BAR);
  for (int i = 0; i < WSF_NROUTES; i++) NC.disc(785, HDR_H + 41 + i * 15, i == cur ? 5 : 3, i == cur ? C_ACCENT : C_FAINT);
}
static String titleCase(const String& t) {
  String s = t; s.toLowerCase();
  for (unsigned k = 0; k < s.length(); k++) if (k == 0 || s.charAt(k - 1) == ' ') s.setCharAt(k, toupper(s.charAt(k)));
  return s;
}
static void swipeHint(int cur) {
  String s = "";
  if (cur > 0) s += String("\xE2\x86\x91 ") + titleCase(WSF_ROUTES[cur - 1].title);
  if (cur + 1 < WSF_NROUTES) s += String(s.length() ? "    " : "") + "\xE2\x86\x93 " + titleCase(WSF_ROUTES[cur + 1].title);
  int w = NC.width(NF_R13, s) + 20;
  NC.rrect(12, 284 - 26, w, 22, 11, C_BAR); NC.text(22, 284 - 11, s, NF_R13, C_DIM);
}
static void drawOverviewN() {
  header("WASHINGTON STATE FERRIES  \xC2\xB7  ALL ROUTES");
  const WsfView& v = WSF_VIEWS[0]; VXf m{&v, 0, HDR_H};
  drawWsfMap(v, 0, HDR_H, NB_RGB(0x2C, 0x40, 0x54));   // lighter land: small shapes need more contrast
  NC.clip(0, HDR_H, v.w, HDR_H + v.h);
  for (int r = 0; r < WSF_NROUTES; r++) routeLines(m, r, true, C_ACCENT);
  for (int i = 0; i < WSF_NTERMS; i++) { float x = m.x(WSF_TERMS[i].lon), y = m.y(WSF_TERMS[i].lat); NC.disc(x, y, 3.5f, C_TEXT); NC.disc(x, y, 1.4f, C_WATER); }
  for (int i = 0; i < nAllB; i++) {
    if (routeIdx(allB[i].route) < 0) continue;
    float x = m.x(allB[i].lon), y = m.y(allB[i].lat); bool late = !allB[i].atDock && allB[i].late >= LATE_MIN;
    NC.disc(x, y, 6, C_BG); NC.disc(x, y, 4.2f, late ? C_LATE : C_TEXT);
  }
  NC.noClip();
  NC.text(8, HDR_H + v.h - 8, "\xC2\xA9 OpenStreetMap", NF_L12, C_FAINT);
  NC.vline(v.w, HDR_H, TAB_Y, C_RULE);
  const int X = v.w + 14, RW = 800 - v.w - 28, RH = 45;
  for (int r = 0; r < WSF_NROUTES; r++) {
    int y = HDR_H + r * RH;
    if (r == fViewLast()) NC.fill(v.w + 1, y, 800 - v.w - 1, RH - 1, C_SEL);
    String tt = titleCase(WSF_ROUTES[r].title);
    NC.text(X, y + 20, fitN(tt, NF_S14, RW - 110), NF_S14, C_TEXT);
    String nx = routeNext(r); NC.text(X, y + 37, nx.length() ? String("Next ") + nx : String("\xE2\x80\x93"), NF_R13, C_DIM);
    int late = routeLate(r);
    if (late >= LATE_MIN) { String c = String("+") + late + " MIN"; int w = NC.width(NF_L12, c, 1) + 16; NC.rrect(X + RW - 22 - w, y + 13, w, 20, 5, C_LATE); NC.text(X + RW - 22 - w / 2, y + 27, c, NF_L12, C_DARKTX, 'm', 1); }
    else if (late >= 0) NC.text(X + RW - 22, y + 27, "ON TIME", NF_L12, C_DIM, 'r', 1);
    NC.text(X + RW, y + 28, "\xE2\x80\xBA", NF_M18, C_FAINT, 'r');
    NC.hline(v.w + 1, 800, y + RH - 1, C_CHIP);
    hit(v.w + 1, y, 800 - v.w - 1, RH, HA_FROUTE0 + r);
  }
  NC.text(X, TAB_Y - 12, "Tap a route \xC2\xB7 pinch to zoom", NF_R13, C_FAINT);
}
static int lastRouteView = 4;
int fViewLast() { return lastRouteView; }
static void deparCols(int r) {
  const WsfRoute& R = WSF_ROUTES[r];
  int cols[3], nc = 0;
  if (R.nTerm == 2) { cols[0] = R.term[0]; cols[1] = R.term[1]; nc = 2; }
  else if (!strcmp(R.code, "ana-sj")) { cols[0] = 1; cols[1] = 10; cols[2] = 15; nc = 3; }
  else { for (int k = 0; k < 3 && k < R.nTerm; k++) cols[k] = R.term[k]; nc = min(3, R.nTerm); }
  NC.fill(0, 290, 800, TAB_Y - 290, C_BG); NC.hline(0, 800, 290, C_RULE);
  int cw = 800 / nc; long now = nowMinutes();
  for (int c = 0; c < nc; c++) {
    int x0 = c * cw + 20, id = cols[c]; if (c) NC.vline(c * cw, 291, TAB_Y, C_RULE);
    String lab = nc == 2 ? String("FROM ") + termName(id) + "  \xE2\x86\x92  " + termName(cols[1 - c]) : String("FROM ") + termName(id);
    labelC(x0, 314, fitN(lab, NF_L12, cw - 120), C_DIM, 'l');
    if (!tdepMs[id]) { NC.text(x0, 366, "Loading\xE2\x80\xA6", NF_M18, C_SOFT); continue; }
    if (ntdep[id] == 0) { NC.text(x0, 366, "No more sailings today", NF_M18, C_SOFT); continue; }
    long dm = minutesFromIso(tdep[id][0].time) - now;
    String when = tdep[id][0].cxl ? String("CANCELLED") : dm <= 0 ? String("BOARDING") : dm < 60 ? String("IN ") + (int)dm + " MIN" : String("IN ") + (int)(dm / 60) + " H " + (int)(dm % 60) + " M";
    labelC(c * cw + cw - 20, 314, when, tdep[id][0].cxl ? C_LATE : C_ACCENT, 'r');
    bool big = nc == 2; int step = big ? 100 : 74;
    for (int i = 0; i < ntdep[id] && i < 3; i++) {
      int x = i == 0 ? x0 : x0 + (big ? 160 : 110) + (i - 1) * step;
      const TDep& d = tdep[id][i];
      int w = NC.text(x, 372, hm(d.time), i == 0 ? (big ? NF_D52 : NF_D40) : (big ? NF_D26 : NF_D20), d.cxl ? C_FAINT : i == 0 ? C_TEXT : C_SOFT);
      if (d.cxl) NC.fill(x, i == 0 ? 352 : 362, w, 2, C_LATE);
      if (nc == 2) { carIconN(x, 392, C_DIM); NC.text(x + 22, 402, d.cxl ? String("CXL") : d.cars < 0 ? String("\xE2\x80\x93") : String(d.cars), NF_S13, d.cxl ? C_LATE : C_DIM); }
      else { String ds = ""; for (unsigned k = 0; k < d.dests.length(); k++) ds += String(k ? "+" : "") + d.dests.charAt(k); NC.text(x, 402, d.cxl ? String("CXL") : ds, NF_S13, d.cxl ? C_LATE : C_DIM); }
    }
  }
}
static void drawRouteN(int r) {
  const WsfRoute& R = WSF_ROUTES[r]; const WsfView& v = WSF_VIEWS[R.view]; VXf m{&v, 0, HDR_H};
  header(R.title);
  drawWsfMap(v, 0, HDR_H, C_LAND);
  NC.clip(0, HDR_H, 800, 290);
  for (int o = 0; o < WSF_NROUTES; o++) if (o != r && WSF_ROUTES[o].view >= 0) routeLines(m, o, false, C_EDGE);   // neighbours, faint
  routeLines(m, r, false, C_ROUTE);
  for (int k = 0; k < R.nTerm; k++) {                           // terminal dots now; names reserved so boat names avoid them,
    const WsfTerm* t = termById(R.term[k]); if (!t) continue;   // and drawn after the boats on a dark backing (photo/sim 2026-12-08)
    float x = m.x(t->lon), y = m.y(t->lat);
    NC.disc(x, y, 6, C_TEXT); NC.disc(x, y, 2.2f, C_WATER);
    bool left = x > 620; int w = NC.width(NF_L12, t->name, 1);
    nameReserve(left ? x - 14 - w / 2 : x + 14 + w / 2, y + 22, w);
  }
  for (int i = 0; i < nAllB; i++) {
    const VBoat& B = allB[i]; if (B.route != R.code) continue;
    float x = m.x(B.lon), y = m.y(B.lat); if (x < -20 || x > 820 || y < HDR_H - 20 || y > 310) continue;
    bool late = !B.atDock && B.late >= LATE_MIN;
    boatN(x, y, (B.heading - 90) * DR, late ? C_LATE : C_TEXT, B.atDock);
    bool below = y + 66 < 290; float ny = below ? y + 32 : y - 22;
    float sh = boatName(x, ny, B.name, late ? C_LATE2 : C_TEXT); float sy = below ? y + sh : y;   // tap = boat card
    if (late) {
      String top = String("+") + B.late + " MIN"; int w = NC.width(NF_S14, top, 1) + 18;
      int ty = below ? (int)y - 50 : (int)y - 76; if (ty < HDR_H + 4) ty = HDR_H + 4;
      NC.rrect(x - w / 2, ty, w, 24, 6, C_LATE); NC.text(x, ty + 17, top, NF_S14, C_DARKTX, 'm', 1);
      if (B.eta.length()) NC.text(x, below ? sy + 52 : y + 32, String("ARR ") + B.eta, NF_S14, C_LATE2, 'm', 1);
    }
  }
  for (int k = 0; k < R.nTerm; k++) {
    const WsfTerm* t = termById(R.term[k]); if (!t) continue;
    float x = m.x(t->lon), y = m.y(t->lat); bool left = x > 620; int w = NC.width(NF_L12, t->name, 1);
    int lx = left ? (int)x - 14 - w : (int)x + 14;
    NC.rrect(lx - 5, (int)y + 9, w + 10, 18, 5, NB_RGB(0x08, 0x11, 0x1B));
    labelC(left ? (int)x - 14 : (int)x + 14, (int)y + 22, t->name, C_DIM, left ? 'r' : 'l');
  }
  {                                                              // compass in whichever corner is clearest of terminals
    const float cx[3] = {700, 700, 80}, cy[3] = {HDR_H + 64, HDR_H + 170, HDR_H + 120}; int bi = 0; float bd = -1;
    for (int c = 0; c < 3; c++) { float dmin = 1e9;
      for (int k = 0; k < R.nTerm; k++) { const WsfTerm* t = termById(R.term[k]); if (t) dmin = min(dmin, hypotf(m.x(t->lon) - cx[c], m.y(t->lat) - cy[c])); }
      for (int l = 0; l < R.nLeg; l++) for (int i = 0; i + 1 < R.leg[l].n; i++) for (int q = 0; q <= 4; q++) {   // and clear of the route lines
        float f = q / 4.0f, la = R.leg[l].pts[i][0] + (R.leg[l].pts[i + 1][0] - R.leg[l].pts[i][0]) * f, lo = R.leg[l].pts[i][1] + (R.leg[l].pts[i + 1][1] - R.leg[l].pts[i][1]) * f;
        dmin = min(dmin, hypotf(m.x(lo) - cx[c], m.y(la) - cy[c])); }
      if (dmin > bd + 40) { bd = dmin; bi = c; } }
    compassN(cx[bi], cy[bi]);
  }
  NC.noClip();
  allRoutesBtn(); routeRail(r); swipeHint(r);
  deparCols(r);
}
static void drawFerryPageN() {
  if (fView >= 0) lastRouteView = fView;
  if (fView < 0) drawOverviewN();
  else if (fView == 4) { drawFerryN(); allRoutesBtn(); routeRail(4); swipeHint(4); }
  else drawRouteN(fView);
}

// ---------- entry points ----------
bool nativeHas(int pg) {
  if (pg == 5) return !(cfgAstro.length() && hsOk);           // API horoscope keeps its 400x300 layout
  return pg == 0 || pg == 1 || pg == 2 || pg == 3 || pg == 4 || pg == 6 || pg == 10;
}
// ---------- boat cards (Mat, 2026-12-08): tap a boat's name on the ferry map ----------
#include "vessels.h"
static int nTapB = 0;
static bool sameName(const String& a, const char* b) { return strcasecmp(a.c_str(), b) == 0; }
static int vesselIdx(const String& name) { for (int i = 0; i < NVESSELS; i++) if (sameName(name, VESSELS[i].name)) return i; return -1; }
static float boatName(float x, float y, const String& name, uint16_t c) {   // name under a boat; tapping it opens the card. Returns how far it moved
  if (!name.length()) return 0;
  String up = name; up.toUpperCase(); int w = NC.width(NF_S14, up, 1);
  float y0 = y;                                                  // two boats side by side (both at a dock): stack the names (photo 2026-12-08)
  for (int tries = 0; tries < 4; tries++) {
    bool clash = false;
    for (int k = 0; k < nNames; k++) if (fabsf(x - nameBox[k][0]) < (w + nameBox[k][2]) / 2 + 8 && fabsf(y - nameBox[k][1]) < 20) clash = true;
    if (!clash) break; y += 20;
  }
  nameReserve(x, y, w);
  NC.text(x, y, up, NF_S14, c, 'm', 1); NC.fill(x - w / 2, y + 4, w, 1, NCanvas::mix(c, C_WATER, 110));   // faint underline: tappable
  if (nTapB < 8) { tapVessel[nTapB] = vesselIdx(name); hit(x - max(40, w / 2 + 10), y - (y == y0 ? 40 : 16), max(80, w + 20), y == y0 ? 60 : 22, HA_BOAT0 + nTapB); nTapB++; }
  return y - y0;
}
static void wrapDraw(const String& s, const AAFont& f, int x, int y, int w, int lh, uint16_t c, int maxLines) {
  String lines[3]; int n = wrapN(s, f, w, lines, min(3, maxLines)); for (int i = 0; i < max(0, n); i++) NC.text(x, y + i * lh, lines[i], f, c);
}
static void drawBoatCard(int vi) {
  const Vessel& V = VESSELS[vi];
  for (int y = HDR_H; y < TAB_Y; y++) for (int x = 0; x < 800; x++) NC.fb[y * 800 + x] = NCanvas::mix(NB_RGB(4, 10, 16), NC.fb[y * 800 + x], 190);   // dim the map
  const int X = 110, Y = 48, W = 580, H = 378;
  NC.rrect(X - 1, Y - 1, W + 2, H + 2, 14, C_EDGE); NC.rrect(X, Y, W, H, 13, NB_RGB(0x12, 0x26, 0x3A));
  int nw = NC.text(X + 22, Y + 50, V.name, NF_Q32, C_TEXT);
  int cw = NC.width(NF_L12, V.cls, 2) + 16; NC.rrect(X + 22 + nw + 12, Y + 28, cw, 22, 5, C_SEL); NC.text(X + 22 + nw + 20, Y + 44, V.cls, NF_L12, C_ACCENT, 'l', 2);
  NC.ring(X + W - 42, Y + 38, 18, 1.2f, C_EDGE);                 // close (x)
  NC.line(X + W - 48, Y + 32, X + W - 36, Y + 44, 1.6f, C_DIM); NC.line(X + W - 36, Y + 32, X + W - 48, Y + 44, 1.6f, C_DIM);
  String built = String("BUILT ") + V.built + " \xC2\xB7 " + V.builder + (V.rebuilt ? String(" \xC2\xB7 rebuilt ") + V.rebuilt : String(""));
  NC.text(X + 22, Y + 74, built, NF_R13, C_DIM);
  NC.text(X + 22, Y + 100, fitN(V.meaning, NF_Q22, W - 44), NF_Q22, C_SOFT);
  struct tm lt; getLocalTime(&lt, 20); int age = lt.tm_year + 1900 - V.built;
  String pe = V.people >= 1000 ? String(V.people / 1000) + "," + String(1000 + V.people % 1000).substring(1) : String(V.people);
  String sv[5] = {String(V.cars), pe, String(V.len) + " ft", String(V.kn) + " kn", String(age) + " yr"};
  const char* sk[5] = {"CARS", "PEOPLE", "LENGTH", "SPEED", "AGE"};
  const int SY = Y + 114, SW = (W - 44) / 5;
  NC.rrect(X + 22, SY, W - 44, 56, 8, NB_RGB(0x0E, 0x22, 0x36));
  for (int k = 0; k < 5; k++) {
    int cx = X + 22 + k * SW + SW / 2; if (k) NC.vline(X + 22 + k * SW, SY + 8, SY + 50, C_RULE);
    labelC(cx, SY + 20, sk[k], C_DIM, 'm'); NC.text(cx, SY + 46, sv[k], NF_D20, C_TEXT, 'm');
  }
  int fy = SY + 84;
  for (int k = 0; k < 3; k++) {
    String l[2]; int n = wrapN(V.facts[k], NF_R16, W - 70, l, 2);
    NC.disc(X + 28, fy - 5, 3, C_ACCENT);
    for (int i = 0; i < max(0, n); i++) NC.text(X + 40, fy + i * 20, l[i], NF_R16, C_TEXT);
    fy += max(1, n) * 20 + 8;
  }
  // where she is now
  String now;
  for (int i = 0; i < nAllB; i++) if (sameName(allB[i].name, V.name)) {
    const VBoat& B = allB[i]; int r = routeIdx(B.route);
    now = String(r >= 0 ? WSF_ROUTES[r].title : B.route.c_str()) + (B.atDock ? String("  \xC2\xB7  AT DOCK") : B.late >= LATE_MIN ? String("  \xC2\xB7  +") + B.late + " MIN" : String("  \xC2\xB7  UNDERWAY"));
    if (!B.atDock && B.eta.length()) now += String("  \xC2\xB7  ARR ") + B.eta;
  }
  NC.hline(X + 22, X + W - 22, Y + H - 38, C_RULE);
  labelC(X + 22, Y + H - 16, now.length() ? String("NOW  \xC2\xB7  ") + now : String("NOT IN SERVICE RIGHT NOW"), C_ACCENT, 'l');
  labelC(X + W - 22, Y + H - 16, "TAP TO CLOSE", C_FAINT, 'r');
  nHits = 0; hit(0, 0, 800, 480, HA_CARDX);                      // any tap closes
}
void nativeDraw(int pg) {
  if (!ncReady()) return;
  NC.clear(C_BG); nHits = 0; nTapB = 0; nNames = 0;
  if (pg != 0) boatCard = -1;
  switch (pg) {
    case 0: drawFerryPageN(); break;
    case 1: drawSailingsN(); break;
    case 2: drawWeatherN(); break;
    case 3: drawRainN(); break;
    case 4: drawCalendarN(); break;
    case 5: drawTodayN(); break;
    case 6: drawTidesN(); break;
    case 10: drawQuoteN(); break;
  }
  NC.noClip(); tabBar();
  if (pg == 0 && boatCard >= 0 && boatCard < NVESSELS) drawBoatCard(boatCard);
  if (wifiWarnOn) drawWifiWarnN();
  else if (updPromptShown()) drawUpdPromptN();
  nativePush();
}
#endif
