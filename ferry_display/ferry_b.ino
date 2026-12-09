// Ferry map, version B (Mat, 2026-11-30): stylized coastline with main roads, fine-dot route, top-down boats
// snapped to the route with a chevron wake, compass rose, and three sailings per terminal with car spaces.
// Dark mode (default): white land, black water. Light mode (setting "Light water"): the inverse.
// The earlier outline map (drawFerryA in zpages_a.ino) is kept as a rollback.

const int FB_DY = -44;                     // route.h and the projection are for the unshifted map
float routeX(int i) { return ROUTE[i][0]; }
float routeY(int i) { return ROUTE[i][1] + FB_DY; }

// Scanline fill of a polygon given as float points (no Adafruit equivalent).
void fillPolyF(const float* xs, const float* ys, int n, uint16_t col) {
  float y0 = 1e9, y1 = -1e9;
  for (int i = 0; i < n; i++) { y0 = min(y0, ys[i]); y1 = max(y1, ys[i]); }
  for (int y = (int)floorf(y0); y <= (int)ceilf(y1); y++) {
    float sy = y + 0.5f, xi[16]; int k = 0;
    for (int i = 0, j = n - 1; i < n; j = i++) {
      if ((ys[i] > sy) != (ys[j] > sy) && k < 16) xi[k++] = xs[i] + (sy - ys[i]) * (xs[j] - xs[i]) / (ys[j] - ys[i]);
    }
    for (int a = 1; a < k; a++) for (int b = a; b > 0 && xi[b - 1] > xi[b]; b--) { float t = xi[b]; xi[b] = xi[b - 1]; xi[b - 1] = t; }
    for (int a = 0; a + 1 < k; a += 2) {
      int xa = (int)lroundf(xi[a]), xb = (int)lroundf(xi[a + 1]) - 1;
      if (xb >= xa) display.drawFastHLine(xa, y, xb - xa + 1, col);
    }
  }
}

// Rotate local shape points (x forward, y to starboard) by angle a (radians, screen coords) around (cx, cy).
void rpoly(const Rot& r, const float (*pts)[2], int n, uint16_t col) {
  float xs[12], ys[12];
  for (int i = 0; i < n; i++) r.p(pts[i][0], pts[i][1], xs[i], ys[i]);
  fillPolyF(xs, ys, n, col);
}
void rline(const Rot& r, float x0, float y0, float x1, float y1, uint16_t col) {
  float a, b, c, d; r.p(x0, y0, a, b); r.p(x1, y1, c, d);
  display.drawLine(lroundf(a), lroundf(b), lroundf(c), lroundf(d), col);
}

// Top-down boat "B": pointed bow, rounded square stern, octagon cabin cut out, bow line; chevron wake (W5).
void drawBoatB(float cx, float cy, float ang, bool est, uint16_t fg, uint16_t bg) {
  Rot r{cx, cy, cosf(ang), sinf(ang)};
  static const float HULL[9][2] = {{14, 0}, {9, -3.8f}, {3, -5}, {-10, -5}, {-11.5f, -3.8f}, {-11.5f, 3.8f}, {-10, 5}, {3, 5}, {9, 3.8f}};
  const float c = 0.45f, ox = -2, rx = 5, w = 3.2f;
  const float CAB[8][2] = {{ox + rx, -w * c}, {ox + rx * c, -w}, {ox - rx * c, -w}, {ox - rx, -w * c}, {ox - rx, w * c}, {ox - rx * c, w}, {ox + rx * c, w}, {ox + rx, w * c}};
  rpoly(r, HULL, 9, fg);
  rpoly(r, CAB, 8, bg);
  if (est) return;                                       // estimated position: no bow line, no wake
  rline(r, 4.5f, 0, 10, 0, bg);
  for (int k = 0; k < 2; k++) {                          // two chevrons behind the stern
    float a = -14 - k * 5;
    rline(r, a - 3, -3.5f, a, 0, fg); rline(r, a, 0, a - 3, 3.5f, fg);
  }
}

// Snap a boat onto the route: nearest point and the route direction there, flipped to match the boat's heading.
void snapToRoute(float bx, float by, float headingDeg, float& sx, float& sy, float& ang) {
  float best = 1e9; sx = bx; sy = by; float tx = -1, ty = 0;
  for (int i = 0; i + 1 < ROUTE_N; i++) {
    float x0 = routeX(i), y0 = routeY(i), x1 = routeX(i + 1), y1 = routeY(i + 1);
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy; if (L2 < 0.01f) continue;
    float t = constrain(((bx - x0) * dx + (by - y0) * dy) / L2, 0.0f, 1.0f);
    float qx = x0 + t * dx, qy = y0 + t * dy, d = (bx - qx) * (bx - qx) + (by - qy) * (by - qy);
    if (d < best) { best = d; sx = qx; sy = qy; tx = dx; ty = dy; }
  }
  // route runs Seattle (index 0) -> Bainbridge; heading 0 = north, clockwise; screen y points down
  float hx = sinf(headingDeg * PI / 180), hy = -cosf(headingDeg * PI / 180);
  ang = atan2f(ty, tx);
  if (tx * hx + ty * hy < 0) ang += PI;
}

void carIcon(int x, int y, uint16_t col) {   // 12 x 8
  display.drawRoundRect(x, y + 2, 12, 4, 1, col);
  display.drawLine(x + 2, y + 2, x + 4, y, col); display.drawFastHLine(x + 4, y, 4, col); display.drawLine(x + 8, y, x + 10, y + 2, col);
  display.fillCircle(x + 3, y + 6, 1, col); display.fillCircle(x + 9, y + 6, 1, col);
}

void compassRose(int x, int y) {
  const int r = 24;                                      // was 17 (rollback)
  display.fillCircle(x, y, r + 2, WHT);
  display.drawCircle(x, y, r, BLK);
  display.drawFastVLine(x, y + r - 4, 4, BLK);           // S tick
  display.drawFastHLine(x - r, y, 4, BLK); display.drawFastHLine(x + r - 3, y, 4, BLK);   // W, E ticks
  display.fillTriangle(x, y - r + 4, x - 7, y + 11, x, y + 6, BLK);   // half-filled needle
  display.drawLine(x, y - r + 4, x + 7, y + 11, BLK); display.drawLine(x + 7, y + 11, x, y + 6, BLK);
  display.fillRect(x - 5, y - r - 12, 11, 11, WHT);
  tx(x, y - r - 11, "N", F_LAB, 'm', 0);
}

const int LATE_MIN = 3;   // tag a boat only when at least this many minutes behind

void drawFerryB() {
#if !BOARD_NATIVE
  if (ferryPageE()) return;                                  // boat card or another route (ferry_e.ino, 2026-12-09)
#endif
  bool dark = cfgDark;
  uint16_t fg = dark ? WHT : BLK, bg = dark ? BLK : WHT;
  // map
  if (dark) display.drawBitmap(0, MAP_B_Y0, MAP_B, 400, MAP_B_H, BLK);
  else { display.fillRect(0, MAP_B_Y0, 400, MAP_B_H, BLK); display.drawBitmap(0, MAP_B_Y0, MAP_B, 400, MAP_B_H, WHT); }
  hdrA("BAINBRIDGE  -  SEATTLE", nowStr());   // west to east, as on the map

  // boats: snapped positions first, so the route can leave a gap around them
  float bxs[4], bys[4], bas[4]; int nb = 0;
  for (int i = 0; i < nBoats && nb < 4; i++) {
    float px = projX(boats[i].lon), py = projY(boats[i].lat) + FB_DY;
    if (py < 26 || py > 218) continue;
    snapToRoute(px, py, boats[i].heading, bxs[nb], bys[nb], bas[nb]); nb++;
  }
  // route: 1 px dots every 3 px, snapped to whole pixels
  float s = 0; int lastX = -99, lastY = -99;
  for (int i = 0; i + 1 < ROUTE_N; i++) {
    float x0 = routeX(i), y0 = routeY(i), x1 = routeX(i + 1), y1 = routeY(i + 1), L = hypotf(x1 - x0, y1 - y0);
    for (float t = 0; t < L; t += 0.5f, s += 0.5f) {
      if (((int)(s * 2)) % 6) continue;
      int px = lroundf(x0 + (x1 - x0) * t / L), py = lroundf(y0 + (y1 - y0) * t / L);
      if (px == lastX && py == lastY) continue;
      bool nearBoat = false;
      for (int b = 0; b < nb; b++) if (fabsf(px - bxs[b]) < 15 && fabsf(py - bys[b]) < 9) nearBoat = true;
      if (!nearBoat) display.drawPixel(px, py, fg);
      lastX = px; lastY = py;
    }
  }
  // terminals; names sit out in the water in the water's text colour (no chips)
  for (int k = 0; k < 2; k++) {
    int i = k ? ROUTE_N - 1 : 0; int x = lroundf(routeX(i)), y = lroundf(routeY(i));
    display.fillCircle(x, y, 4, WHT); display.drawCircle(x, y, 4, BLK); display.fillCircle(x, y, 1, BLK);
    if (k) tx(x + 30, y - 4, "BAINBRIDGE", F_LAB, 'l', 1, fg);      // east of Eagle Harbor, clear of the route
    else   tx(x - 10, y + 6, "SEATTLE", F_LAB, 'r', 1, fg);         // Elliott Bay, just below the route
  }
  for (int b = 0; b < nb; b++) {
    bool est = false; int seen = 0;
    for (int i = 0; i < nBoats; i++) { float py = projY(boats[i].lat) + FB_DY; if (py < 26 || py > 218) continue; if (seen++ == b) { est = boats[i].estimated; break; } }
    drawBoatB(bxs[b], bys[b], bas[b], est, fg, bg);
  }
  // late boats: "+7 MIN" above, "ARR 6:09" below (E3); flipped when the top tag would hit a terminal name or the header
  // (B&W boards since 2026-12-09: placed with the boat names below instead)
  if (BOARD_NATIVE) {
    int seen = 0;
    for (int i = 0; i < nBoats; i++) {
      float py0 = projY(boats[i].lat) + FB_DY; if (py0 < 26 || py0 > 218) continue;
      int b = seen++; if (b >= nb) break;
      if (boats[i].estimated || boats[i].late < LATE_MIN) continue;
      int lx = lroundf(bxs[b]), ly = lroundf(bys[b]);
      String top = String("+") + boats[i].late + " MIN", bot = boats[i].eta.length() ? String("ARR ") + boats[i].eta : String("");
      int tw0 = tw(F_LAB, top, 1) / 2 + 2, ty = ly - 22;
      bool clash = ty < 26;
      for (int k = 0; k < 2 && !clash; k++) {               // terminal label boxes, as placed above
        int j = k ? ROUTE_N - 1 : 0; int x = lroundf(routeX(j)), y = lroundf(routeY(j));
        int x0 = k ? x + 30 : x - 10 - tw(F_LAB, "SEATTLE", 1), x1 = k ? x + 30 + tw(F_LAB, "BAINBRIDGE", 1) : x - 10, y0 = k ? y - 4 : y + 6;
        if (lx + tw0 > x0 && lx - tw0 < x1 && ty + 12 > y0 && ty < y0 + 12) clash = true;
      }
      if (!clash) { tx(lx, ty, top, F_LAB, 'm', 1, fg); if (bot.length()) tx(lx, ly + 12, bot, F_LAB, 'm', 1, fg); }
      else        { tx(lx, ly + 12, top, F_LAB, 'm', 1, fg); if (bot.length()) tx(lx, ly + 25, bot, F_LAB, 'm', 1, fg); }
    }
  }
  compassRose(360, 63);
#if !BOARD_NATIVE
  {   // boat names under the boats (2026-12-09), clear of the terminal names, late tags and each other
    nEBox = 0;
    for (int k = 0; k < 2; k++) { int j = k ? ROUTE_N - 1 : 0; int x = lroundf(routeX(j)), y = lroundf(routeY(j));
      if (k) eReserve(x + 27, y - 6, x + 33 + tw(F_LAB, "BAINBRIDGE", 1), y + 8); else eReserve(x - 13 - tw(F_LAB, "SEATTLE", 1), y + 4, x - 7, y + 18); }
    eReserve(334, 36, 388, 90);                                   // compass
    eReserve(9, 204, 9 + tw(F_LAB, String(BTN_OK "  NEXT ROUTE   ") + DOT + "   " + BTN_BACK "  BOATS", 1) + 6, 216);   // hint chip
    int seen = 0;
    for (int i = 0; i < nBoats; i++) {
      float py0 = projY(boats[i].lat) + FB_DY; if (py0 < 26 || py0 > 218) continue;
      int b = seen++; if (b >= nb) break;
      eReserve(lroundf(bxs[b]) - 15, lroundf(bys[b]) - 8, lroundf(bxs[b]) + 15, lroundf(bys[b]) + 8);
    }
    seen = 0;
    for (int i = 0; i < nBoats; i++) {
      float py0 = projY(boats[i].lat) + FB_DY; if (py0 < 26 || py0 > 218) continue;
      int b = seen++; if (b >= nb) break;
      int lx = lroundf(bxs[b]), ly = lroundf(bys[b]);
      bool late = !boats[i].estimated && boats[i].late >= LATE_MIN;
      if (late) ePlace(lx, ly, String("+") + boats[i].late + " MIN", -1, 24, 202, bg, fg, nullptr);
      int nx = lx, ny = ePlace(lx, ly, upperS(boats[i].name), 1, 24, 202, fg, bg, &nx);
      if (late && boats[i].eta.length()) ePlaceUnder(nx, ny, String("ARR ") + boats[i].eta, 202, fg, bg);
    }
    ferryHintE(fg, bg);
  }
#endif

  // bottom bar: next sailing large, then two more, car spaces under each
  display.fillRect(0, 221, 400, 79, WHT);
  hline(12, 388, 222); vline(200, 228, 292);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 212 : 12; Sailing* sl = c ? fromSea : fromBbi; int n = c ? nSea : nBbi;   // Seattle departures on the right, as on the map
    tx(x0, 229, c ? "TO BAINBRIDGE" : "TO SEATTLE", F_LAB, 'l', 1);   // column = boats leaving the other terminal
    if (n == 0) { tx(x0, 248, dataOk ? "No more sailings" : "Waiting for data", F_T14); continue; }
    long dm = minutesFromIso(sl[0].time) - nowMinutes();
    String when = sl[0].cancelled ? String("CANCELLED") : dm <= 0 ? String("BOARDING") : dm < 60 ? String("IN ") + (int)dm + " MIN" : String("IN ") + (int)(dm / 60) + " H " + (int)(dm % 60) + " M";
    tx(x0 + 176, 229, when, F_LAB, 'r', 1);
    for (int i = 0; i < n && i < 3; i++) {
      int x = i == 0 ? x0 - 1 : x0 + 78 + (i - 1) * 52;
      String t = hm(sl[i].time);
      int w = i == 0 ? tx(x, 239, t, F_T30) : tx(x, 247, t, F_T17);
      if (sl[i].cancelled) display.drawFastHLine(x, i == 0 ? 254 : 256, w, BLK);
      carIcon(x + 1, 279, BLK);
      tx(x + 16, 276, sl[i].cancelled ? String("CXL") : sl[i].cars < 0 ? String("-") : String(sl[i].cars), F_T11);
    }
  }
}
