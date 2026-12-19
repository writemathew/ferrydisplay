// Style A pages. Coordinates match the PIL mockups (400x300 panel px); text y = top of the ascender line.

const int MAP_DY = -44;     // the ferry map bitmap is drawn this far up so the route sits mid-screen

#ifdef FERRY_A_ROLLBACK   // earlier outline map: move rollback/map_outline.* back into this folder and #define FERRY_A_ROLLBACK to use it
// ---------- Ferry map ----------
void drawFerryA() {
  display.drawBitmap(0, MAP_DY, MAP_OUTLINE, 400, 300, BLK);
  display.fillRect(0, 0, 400, 22, WHT); display.fillRect(0, 188, 400, 112, WHT);
  hdrA("SEATTLE  -  BAINBRIDGE", nowStr());
  // route: dashed hairline, 3 on / 3 off, continuous along the polyline
  float carry = 0;
  for (int i = 0; i + 1 < ROUTE_N; i++) {
    float x0 = ROUTE[i][0], y0 = ROUTE[i][1] + MAP_DY, x1 = ROUTE[i + 1][0], y1 = ROUTE[i + 1][1] + MAP_DY;
    float L = hypotf(x1 - x0, y1 - y0);
    for (float t = 0; t < L; t += 1) if (fmodf(carry + t, 6) < 3) display.drawPixel(x0 + (x1 - x0) * t / L, y0 + (y1 - y0) * t / L, BLK);
    carry += L;
  }
  int sx = ROUTE[0][0], sy = ROUTE[0][1] + MAP_DY, bx = ROUTE[ROUTE_N - 1][0], by = ROUTE[ROUTE_N - 1][1] + MAP_DY;
  for (int k = 0; k < 2; k++) { int x = k ? bx : sx, y = k ? by : sy; display.fillCircle(x, y, 4, WHT); display.drawCircle(x, y, 3, BLK); display.drawCircle(x, y, 2, BLK); }
  tx(sx - 9, sy - 9, "SEATTLE", F_LAB, 'r', 1); tx(bx + 9, by - 9, "BAINBRIDGE", F_LAB, 'l', 1);
  for (int i = 0; i < nBoats; i++) {
    const Boat& v = boats[i];
    float cx = projX(v.lon), cy = projY(v.lat) + MAP_DY;
    if (cy < 28 || cy > 182) continue;
    float a = (v.heading - 90) * PI / 180, ca = cosf(a), sa = sinf(a);
    display.fillCircle(cx, cy, 6, WHT); display.drawCircle(cx, cy, 6, BLK);
    if (v.estimated) { display.fillCircle(cx, cy, 1, BLK); continue; }            // dot only = estimated position
    float P[3][2] = {{5, 0}, {-4, -3.4f}, {-4, 3.4f}}; int X[3], Y[3];
    for (int j = 0; j < 3; j++) { X[j] = roundf(cx + P[j][0] * ca - P[j][1] * sa); Y[j] = roundf(cy + P[j][0] * sa + P[j][1] * ca); }
    display.drawTriangle(X[0], Y[0], X[1], Y[1], X[2], Y[2], BLK);
  }
  hline(12, 388, 190); vline(200, 198, 292);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 212 : 12; Sailing* s = c ? fromBbi : fromSea; int n = c ? nBbi : nSea;
    tx(x0, 197, c ? "FROM BAINBRIDGE" : "FROM SEATTLE", F_LAB, 'l', 1);
    if (n == 0) { tx(x0, 215, dataOk ? "NO MORE SAILINGS" : "WAITING FOR DATA", F_BODY); continue; }
    tx(x0 - 2, 205, hm(s[0].time), F_T40);
    String sub;
    long dm = minutesFromIso(s[0].time) - nowMinutes();
    if (s[0].cancelled) sub = "CANCELLED";
    else { sub = dm <= 0 ? String("boarding") : String("in ") + (int)dm + " min"; sub += String("  ") + DOT + "  " + (s[0].cars < 0 ? String("-") : String(s[0].cars)) + " spaces"; }
    tx(x0, 251, sub, F_BODY);
    for (int i = 1; i < n; i++) tx(x0 + (i - 1) * 46, 268, hm(s[i].time), F_T11);
  }
}
#endif

// ---------- Sailings (route picker: OK) ----------
// Four-ferry layout (Mat 2026-12-18, option A): per direction, the one that just left, the next one big on a black
// card with its countdown and car spaces, then the two after. Replaces the 7-row table; rollback = git 1.11.0-beta.4.
void drawScheduleA() {
  const RouteDef& R = ROUTES[routeSel];
  hdrA(String("SAILINGS  ") + DOT + "  " + upper(R.title), nowStr());
  long now = nowMinutes();
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 206 : 12, x1 = x0 + 182; Sailing* s = c ? schedB : schedA; int n = c ? nSchedB : nSchedA;
    const Sailing& pv = c ? prevB : prevA;
    tx(x0, 26, upper(String("To ") + (c ? R.a : R.b)), F_LAB, 'l', 1);
    if (pv.time.length()) {                                           // just left
      int w = tx(x0, 41, String("LEFT ") + hm(pv.time), F_LAB, 'l', 1);
      tx(x0 + w + 6, 41, upper(fitText(pv.vessel, F_LAB, x1 - x0 - w - 8)), F_LAB, 'l', 0);
    }
    if (n == 0) { tx(x0 + 2, 80, schedOk ? "No more sailings" : "Waiting for data...", F_T14); continue; }
    const Sailing& b0 = s[0];
    display.fillRoundRect(x0 - 3, 55, x1 - x0 + 6, 96, 4, BLK);       // the next one
    int w = tx(x0 + 4, 60, hm(b0.time), F_T40, 'l', 0, WHT);
    tx(x0 + 10 + w, 64, isPM(b0.time) ? "PM" : "AM", F_T14M, 'l', 0, WHT);
    if (b0.cancelled) display.fillRect(x0 + 4, 80, w, 3, WHT);
    tx(x0 + 4, 108, upper(fitText(b0.vessel, F_LAB, 170)), F_LAB, 'l', 1, WHT);
    int dm = now >= 0 ? (int)(minutesFromIso(b0.time) - now) : -1;
    String sub = b0.cancelled ? String("CANCELLED") : dm < 0 ? String("") : dm == 0 ? String("Leaving now") : dm < 60 ? String("in ") + dm + " min" : String("in ") + dm / 60 + " h " + dm % 60 + " m";
    tx(x0 + 4, 126, sub, F_T14M, 'l', 0, WHT);
    if (!b0.cancelled) tx(x1 - 4, 128, (b0.cars < 0 ? String("-") : String(b0.cars)) + " cars", F_BODY, 'r', 0, WHT);
    for (int i = 1; i < 3 && i < n; i++) {                            // the two after
      int y = 158 + (i - 1) * 36;
      String t = isPM(s[i].time) != isPM(b0.time) ? hmAP(s[i].time) : hm(s[i].time);
      int tw2 = tx(x0, y, t, F_T30);
      if (s[i].cancelled) display.fillRect(x0, y + 15, tw2, 3, BLK);
      tx(x0 + max(tw2, 74) + 8, y + 11, upper(fitText(s[i].vessel, F_LAB, 64)), F_LAB, 'l', 0);
      tx(x1, y + 10, s[i].cancelled ? String("CXL") : s[i].cars < 0 ? String("-") : String(s[i].cars), F_BODY, 'r');
    }
    if (n == 1) tx(x0, 162, "Last one today", F_BODY);
    else if (n == 2) tx(x0, 200, "Last one today", F_BODY);
  }
  vline(200, 24, 228);
  hline(12, 388, 234);
  int x = 12 + tx(12, 242, "ROUTE", F_LAB, 'l', 1) + 8;
  for (int i = 0; i < NROUTES; i++) {
    int w = tw(F_LAB, ROUTES[i].code, 1) + 12;
    if (i == routeSel) { display.fillRoundRect(x, 239, w, 15, 7, BLK); tx(x + w / 2, 242, ROUTES[i].code, F_LAB, 'm', 1, WHT); }
    else tx(x + w / 2, 242, ROUTES[i].code, F_LAB, 'm', 1);
    x += w + 3;
  }
  hline(12, 388, 260);
  if (!navInside) tx(12, 270, BTN_MENU "  ROUTES", F_LAB, 'l', 1);
}

// ---------- Weather ----------
const char* compass(int deg) { const char* n[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}; return n[((deg + 22) / 45) % 8]; }
static const char* aqiWordA(float a);
void drawForecast3A();
void drawWeatherA() {
  if (fcView == 1) { drawForecast3A(); return; }                     // OK: 3 days + days 4-10 (2026-12-09)
  WeatherData& w = wx;
  hdrA(String("WEATHER  ") + DOT + "  " + LOC_NAME, nowStr());
  if (w.nowTime.length() == 0 || isnan(w.temp)) { tx(14, 120, "Waiting for weather...", F_T20); return; }
  struct tm lt; getLocalTime(&lt, 100); bool night = lt.tm_hour < 6 || lt.tm_hour >= 18;
  String big = String((int)roundf(w.temp));
  int bw = tx(10, 18, big, F_HUGE);
  for (int k = 0; k < 2; k++) display.drawCircle(10 + bw + 12, 18 + F_HUGE.asc - 76 + 8, 9 - k, BLK);
  iconA(wmoKind(w.code, night), 318, 64, 76);
  String feels = isnan(w.feels) ? String("") : String("  ") + DOT + "  FEELS " + (int)roundf(w.feels) + DEG;
  tx(14, 126, String(wmoText(w.code)) + feels + "  " + DOT + "  H " + (int)roundf(w.hi) + "  L " + (int)roundf(w.lo), F_LAB, 'l', 1);
  if (indoorText().length()) tx(388, 126, indoorText(), F_LAB, 'r', 1);   // boards with a temperature sensor
  hline(12, 388, 142);
  for (int i = 0; i < 6 && i < w.nH; i++) {
    int x = 12 + i * 62.7f + 31;
    tx(x, 150, i == 0 ? String("NOW") : upper(hourLabel(w.hTime[i])), F_LAB, 'm', 1);
    int h = w.hTime[i].substring(11, 13).toInt();
    iconA(wmoKind(w.hCode[i], h < 6 || h >= 18), x, 176, 30);
    tempText(x, 196, (int)roundf(w.hTemp[i]), F_T14, 'm');
  }
  hline(12, 388, 228);
  // bottom row (2026-12-09): wind in kt with mph under it, air quality added; small second lines carry the units
  const char* lab[4] = {"HUMIDITY", "WIND", "PRESSURE", "AIR"};
  int cx[4] = {12, 104, 204, 306};
  String val[4] = {isnan(w.humidity) ? String("-") : String((int)roundf(w.humidity)) + "%",
                   isnan(w.wind) ? String("-") : String((int)roundf(w.wind * 0.869f)) + " kt " + compass(w.windDir),
                   String(w.pressHpa * 0.02953f, 2),
                   isnan(w.aqiNow) ? String("-") : String((int)roundf(w.aqiNow))};
  String sub[4] = {"", isnan(w.wind) ? String("") : String((int)roundf(w.wind)) + " MPH", "INHG", isnan(w.aqiNow) ? String("") : upper(aqiWordA(w.aqiNow))};
  for (int i = 0; i < 4; i++) {
    tx(cx[i], 234, lab[i], F_LAB, 'l', 1);
    int vw = tx(cx[i], 245, val[i], F_T17);
    if (i == 2 && !isnan(w.pressTrend) && fabsf(w.pressTrend) >= 1.0f) { if (w.pressTrend < 0) triDown(cx[i] + vw + 8, 254, 4); else triUp(cx[i] + vw + 8, 254, 4); }
    if (sub[i].length()) tx(cx[i], 266, sub[i], F_LAB, 'l', 1);
  }
  String rs = upper(rainSummary(w)); if (!isnan(w.rainToday)) rs += String("  ") + DOT + "  " + String(w.rainToday, 2) + " IN TODAY";
  tx(12, 284, fitText(rs, F_LAB, 290), F_LAB, 'l', 1);
  if (wx.nD >= 3 && !navInside) tx(388, 284, BTN_MENU "  3 DAYS", F_LAB, 'r', 1);
}

// ---------- 3 days + days 4-10 (OK on the Weather page; Mat 2026-12-09: legibility first) ----------
static const char* aqiWordA(float a) { return a <= 50 ? "Good" : a <= 100 ? "Moderate" : a <= 150 ? "Unhealthy-S" : a <= 200 ? "Unhealthy" : "Very unhealthy"; }
static const char* aqiShortA(float a) { return a <= 50 ? "GOOD" : a <= 100 ? "MOD" : a <= 150 ? "USG" : a <= 200 ? "UNHLTHY" : "V UNHLTHY"; }
static const char* uvWordA(float u) { return u < 3 ? "LOW" : u < 6 ? "MOD" : u < 8 ? "HIGH" : u < 11 ? "V HIGH" : "EXTREME"; }
static String dayNameA(const String& iso, int i, bool shortForm) {
  if (i == 0) return "TODAY";
  if (i == 1 && !shortForm) return "TOMORROW";
  const char* wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  long d = daysFromCivil(iso.substring(0, 4).toInt(), iso.substring(5, 7).toInt(), iso.substring(8, 10).toInt());
  return shortForm ? String(wd[weekdayFromDays(d)]) : String(wd[weekdayFromDays(d)]) + " " + String((int)iso.substring(8, 10).toInt());
}
void drawForecast3A() {
  WeatherData& w = wx;
  hdrA(String("FORECAST  ") + DOT + "  3 DAYS  " + DOT + "  DAYS 4-10", BTN_OK "  TODAY");
  if (w.nD < 3) { tx(14, 120, "Waiting for the forecast...", F_T20); return; }
  for (int k = 0; k < 3; k++) {
    int x = 12 + k * 130, cw = 118, m = x + cw / 2;
    if (k) vline(x - 7, 26, 206);
    tx(x, 26, dayNameA(w.dDate[k], k, false), F_LAB, 'l', 1);
    iconA(wmoKind(w.dCode[k], false), x + 18, 58, 34);
    tempText(x + cw, 40, (int)roundf(w.dHi[k]), F_T20, 'r');
    tempText(x + cw, 64, (int)roundf(w.dLo[k]), F_T14, 'r');
    tx(x, 86, fitText(upper(wmoText(w.dCode[k])), F_LAB, cw), F_LAB, 'l', 1);
    hline(x, x + cw, 99);
    String rows[6][2] = {
      {"RAIN", String((int)roundf(w.dPop[k])) + "%  " + String(w.dRain[k], 2) + "\""},
      {"WIND", String((int)roundf(w.dWind[k])) + " kt " + compass(w.dWdir[k])},
      {"GUSTS", String((int)roundf(w.dGust[k])) + " kt"},
      {"AIR", isnan(w.dAqi[k]) ? String("-") : String((int)roundf(w.dAqi[k])) + " " + aqiShortA(w.dAqi[k])},
      {"UV", isnan(w.dUv[k]) ? String("-") : String((int)roundf(w.dUv[k])) + " " + uvWordA(w.dUv[k])},
      {"SUN", w.dRise[k].length() ? w.dRise[k] + "-" + w.dSet[k] : String("-")}};
    for (int r = 0; r < 6; r++) {
      int yy = 106 + r * 17;
      tx(x, yy + 2, rows[r][0], F_LAB, 'l', 1);
      tx(x + cw, yy, fitText(rows[r][1], F_BODY, cw - 36), F_BODY, 'r');
    }
  }
  // days 4-10: day, icon, high, low, and rain chance on its own line when it's 30% or more
  hline(12, 388, 212);
  int n = min(10, w.nD) - 3; if (n <= 0) return;
  float cwid = 376.0f / n;
  for (int i = 0; i < n; i++) {
    int k = i + 3, m = 12 + (int)(cwid * i + cwid / 2);
    if (i) vline(12 + (int)(cwid * i), 218, 296);
    tx(m, 218, dayNameA(w.dDate[k], k, true), F_LAB, 'm', 1);
    iconA(wmoKind(w.dCode[k], false), m, 240, 22);
    tempText(m, 254, (int)roundf(w.dHi[k]), F_T14, 'm');
    tx(m, 271, String((int)roundf(w.dLo[k])), F_BODY, 'm');
    if (w.dPop[k] >= 30) tx(m, 285, String((int)roundf(w.dPop[k])) + "%", F_LAB, 'm', 1);
  }
}

// ---------- Weather map: rain, temperature, wind; Kitsap or the whole Sound ----------
// OK = next hour, EXIT (RLCD: hold BOOT) = next map: Kitsap rain, temperature, wind, then the same for Puget Sound
// (Mat, 2026-12-09: e-paper catch-up, legibility first). The P4 draws its own colour version.
#if !BOARD_NATIVE
static uint8_t eRegLand[300][50]; static bool eRegReady = false;        // Puget Sound land, 1 bit per pixel (15 KB)
static void eRegionLoad() {
  if (eRegReady) return;
  const WsfView& v = WSF_VIEWS[WSF_EREGION]; memset(eRegLand, 0, sizeof eRegLand);
  uint32_t px = 0, total = (uint32_t)v.w * v.h;
  for (uint32_t i = 0; i + 1 < v.len && px < total; i += 2) {
    int val = v.rle[i] >> 4, n = ((v.rle[i] & 15) << 8) | v.rle[i + 1];
    if (val >= 8) for (uint32_t q = px; q < px + n && q < total; q++) { int y = q / 400, x = q % 400; eRegLand[y][x >> 3] |= 0x80 >> (x & 7); }
    px += n;
  }
  eRegReady = true;
}
static inline bool regLand(int x, int y) { x = constrain(x, 0, 399); y = constrain(y, 0, 299); return eRegLand[y][x >> 3] & (0x80 >> (x & 7)); }
static inline bool mapLandAt(bool wide, int x, int y, bool& coast) {
  if (!wide) { coast = bitAt(KITSAP_COAST, x, y); return bitAt(KITSAP_LAND, x, y); }
  bool l = regLand(x, y); coast = l && (!regLand(x - 1, y) || !regLand(x + 1, y) || !regLand(x, y - 1) || !regLand(x, y + 1)); return l;
}
static float mapX(bool wide, float lon) { return wide ? (lon - WSF_VIEWS[WSF_EREGION].lon0) * WSF_VIEWS[WSF_EREGION].kx : rProjX(lon); }
static float mapY(bool wide, float lat) { return wide ? (WSF_VIEWS[WSF_EREGION].lat1 - lat) * WSF_VIEWS[WSF_EREGION].ky : rProjY(lat); }

struct TownE { const char* n; float lat, lon; int8_t side; };      // side: 1 label right of the dot, -1 left
static const TownE TOWNS_KE[] = {{"SEATTLE", 47.606, -122.332, 1}, {"BREMERTON", 47.567, -122.633, -1}, {"EVERETT", 47.950, -122.202, 1},
  {"POULSBO", 47.736, -122.646, -1}, {"KINGSTON", 47.799, -122.498, 1}, {"SILVERDALE", 47.645, -122.695, -1},
  {"VASHON", 47.447, -122.460, -1}, {"SEATAC", 47.443, -122.302, 1}, {"GIG HARBOR", 47.329, -122.580, -1}};
static const TownE TOWNS_WE[] = {{"SEATTLE", 47.606, -122.332, 1}, {"EVERETT", 47.979, -122.202, 1}, {"TACOMA", 47.253, -122.444, 1},
  {"PT TOWNSEND", 48.117, -122.760, 1}, {"PT ANGELES", 48.118, -123.430, -1}, {"VICTORIA", 48.428, -123.365, 1},
  {"BELLINGHAM", 48.750, -122.478, 1}, {"OLYMPIA", 47.038, -122.900, -1}, {"NEAH BAY", 48.368, -124.625, 1}, {"LA PUSH", 47.909, -124.637, 1},
  {"ABERDEEN", 46.975, -123.815, 1}, {"BREMERTON", 47.567, -122.633, -1}};

void drawRadarA() {
  bool wide = rainZoom == 1; int layer = rainLayer == 1 || rainLayer == 2 ? rainLayer : 0;
  RadarData& r = wide ? rd2 : rd; bool ok = wide ? rd2Ok : rdOk;
  int h = min(radarHour, max(0, r.nHours - 1));
  if (wide) eRegionLoad();
  nEBox = 0;
  // base map. Rain: as before (rain solid, cloud stipple, water hatched). Temperature and wind: a plain line map
  // (land white, water lightly dotted, coast black) so the numbers and lines on top stay readable.
  for (int y = 0; y < 300; y++)
    for (int x = 0; x < 400; x++) {
      bool coast; bool land = mapLandAt(wide, x, y, coast);
      bool blk;
      if (layer == 0) {
        bool rain = ok && gridAt(r.rain[h], x, y) >= RAIN_MIN, cloud = ok && gridAt(r.cloud[h], x, y) >= CLOUD_MIN;
        if (coast) blk = !rain;
        else if (rain) blk = true;
        else if (cloud) blk = ((x + y) % 5 == 0);
        else blk = !land && (y % 4 == 0) && (((x + ((y / 4) % 2) * 3) % 6) < 3);
      } else blk = coast || (!land && (x % 4 == 0) && (y % 4 == 0));
      if (blk) display.drawPixel(x, y, BLK);
    }
  float lo = 1e9, hi = -1e9;
  if (layer == 1 && ok) {                                           // temperature: town readings
    const TownE* T = wide ? TOWNS_WE : TOWNS_KE; int n = wide ? sizeof(TOWNS_WE) / sizeof(TownE) : sizeof(TOWNS_KE) / sizeof(TownE);
    int hx = mapX(wide, HOME_LON), hy = mapY(wide, HOME_LAT); eReserve(hx - 6, hy - 10, hx + 44, hy + 6);
    eReserve(0, 0, 230, 22); eReserve(240, 0, 400, 22);              // title and hint boxes
    for (int i = 0; i < n; i++) {
      int x = mapX(wide, T[i].lon), y = mapY(wide, T[i].lat);
      if (x < 4 || x > 396 || y < 26 || y > 258) continue;
      float t = gridAt(r.temp[h], x, y); lo = min(lo, t); hi = max(hi, t);
      String tv = String((int)roundf(t)); int tw0 = tw(F_T14, tv) + 10, nw = tw(F_LAB, T[i].n, 1) + 6;
      int bw = tw0 + nw + 2, bx = T[i].side > 0 ? x + 5 : x - 5 - bw, by = y - 8;
      if (bx < 2) bx = x + 5; if (bx + bw > 398) bx = x - 5 - bw;
      if (!eFree(bx, by, bx + bw, by + 17)) { by = y + 4; if (!eFree(bx, by, bx + bw, by + 17)) continue; }   // no room: leave it out
      eReserve(bx, by, bx + bw, by + 17);
      display.fillCircle(x, y, 3, BLK); display.fillCircle(x, y, 1, WHT);
      display.fillRoundRect(bx, by, tw0, 17, 3, BLK); tx(bx + 4, by + 1, tv, F_T14, 'l', 0, WHT);
      display.drawCircle(bx + tw0 - 4, by + 4, 1, WHT);             // degree mark
      display.fillRect(bx + tw0, by + 2, nw, 13, WHT); tx(bx + tw0 + 3, by + 4, T[i].n, F_LAB, 'l', 1);
    }
  }
  if (layer == 2 && ok) {                                           // wind: flowing direction lines, speed numbers
    for (int gy = 0; gy < 6; gy++) for (int gx = 0; gx < 8; gx++) {
      float px = 25 + gx * 50 + (gy % 2) * 25, py = 34 + gy * 40;
      if (py > 250) continue;
      for (int st = 0; st < 10; st++) {                             // trace downwind, 3 px a step
        float d = gridAt(r.wdir[h], px, py), a = (d + 180) * PI / 180;   // direction the wind blows toward
        float nx = px + sinf(a) * 3, ny = py - cosf(a) * 3;
        if (nx < 1 || nx > 398 || ny < 24 || ny > 262) break;
        display.drawLine(px, py, nx, ny, BLK); if (st > 5) display.drawLine(px + 1, py, nx + 1, ny, BLK);   // thickens downwind
        px = nx; py = ny;
        if (st == 9) { float b = a + PI; display.drawLine(px, py, px + sinf(b - 0.5f) * 5, py - cosf(b - 0.5f) * 5, BLK); display.drawLine(px, py, px + sinf(b + 0.5f) * 5, py - cosf(b + 0.5f) * 5, BLK); }
      }
    }
    for (int j = 0; j < RGY; j++) for (int i = 0; i < RGX; i++) { lo = min(lo, r.wind[h][j][i]); hi = max(hi, r.wind[h][j][i]); }
    for (int k = 0; k < 6; k++) {                                   // a few speed readings, in knots
      int x = 60 + (k % 3) * 140, y = k < 3 ? 70 : 190;
      float sp = gridAt(r.wind[h], x, y) * 0.869f; String sv = String((int)roundf(sp));
      int w = tw(F_T14, sv) + 8; display.fillRoundRect(x - w / 2, y - 8, w, 17, 3, BLK); tx(x - w / 2 + 4, y - 7, sv, F_T14, 'l', 0, WHT);
    }
  }
  const char* lname[3] = {"RAIN & CLOUD", "TEMPERATURE", "WIND"};
  { String t = String(wide ? "PUGET SOUND" : "KITSAP") + "  " + DOT + "  " + lname[layer]; int bw = tw(F_LAB, t, 1) + 20;
    uint16_t bgc = navInside ? BLK : WHT, fgc = navInside ? WHT : BLK;              // inside the page: black boxes
    display.fillRect(0, 0, bw, 21, bgc); hline(0, bw, 20); vline(bw - 1, 0, 20);
    tx(10, 6, t, F_LAB, 'l', 1, fgc);
    String h = navInside ? navHint() : String(BTN_MENU "  MAPS"); int hw = tw(F_LAB, h, 1) + 20 + (navInside ? 22 : 0);
    display.fillRect(400 - hw, 0, hw, 21, bgc); hline(400 - hw, 400, 20); vline(400 - hw, 0, 20);
    if (navInside) udArrows(390 - tw(F_LAB, h, 1) - 22, 7, WHT);
    tx(390, 6, h, F_LAB, 'r', 1, fgc); }
  int hx = mapX(wide, HOME_LON), hy = mapY(wide, HOME_LAT);
  display.fillCircle(hx, hy, 5, WHT); display.drawCircle(hx, hy, 4, BLK); display.fillCircle(hx, hy, 1, BLK);
  display.fillRect(hx + 7, hy - 9, 32, 11, WHT); tx(hx + 8, hy - 8, "HOME", F_LAB, 'l', 1);
  display.fillRect(0, 266, 400, 34, WHT); hline(0, 400, 266);
  const char* steps[4] = {"NOW", "+1H", "+2H", "+3H"};
  for (int k = 0; k < 4; k++) {
    int x = 12 + k * 52;
    if (k == h) { display.fillRoundRect(x, 273, 44, 16, 8, BLK); tx(x + 22, 277, steps[k], F_LAB, 'm', 1, WHT); }
    else tx(x + 22, 277, steps[k], F_LAB, 'm', 1);
  }
  if (layer == 0) {
    display.fillRect(334, 272, 8, 8, BLK); tx(346, 271, "RAIN", F_LAB, 'l', 1);
    display.drawRect(334, 286, 8, 8, BLK); display.drawLine(334, 293, 341, 286, BLK); display.drawLine(334, 290, 338, 286, BLK); display.drawLine(337, 293, 341, 289, BLK);
    tx(346, 285, "CLOUD", F_LAB, 'l', 1);
    if (ok) tx(226, 279, upper(fitText(radarSummary(r), F_BODY, 90)), F_BODY, 'l');
  } else if (ok && hi > -1e8) {
    String a = layer == 1 ? String("DEG F  ") + (int)roundf(lo) + "-" + (int)roundf(hi) : String("KNOTS  ") + (int)roundf(lo * 0.869f) + "-" + (int)roundf(hi * 0.869f);
    String b = layer == 1 ? String("NUMBERS = TEMPERATURE") : String("MPH  ") + (int)roundf(lo) + "-" + (int)roundf(hi);
    tx(388, 271, a, F_LAB, 'r', 1); tx(388, 285, b, F_LAB, 'r', 1);
  } else tx(388, 278, "WAITING FOR DATA", F_LAB, 'r', 1);
}
#else
void drawRadarA() {
  RadarData& r = rd; int h = min(radarHour, max(0, r.nHours - 1));
  for (int y = 0; y < 300; y++)
    for (int x = 0; x < 400; x++) {
      bool land = bitAt(KITSAP_LAND, x, y), coast = bitAt(KITSAP_COAST, x, y);
      bool rain = rdOk && gridAt(r.rain[h], x, y) >= RAIN_MIN, cloud = rdOk && gridAt(r.cloud[h], x, y) >= CLOUD_MIN;
      bool blk;
      if (coast) blk = !rain;
      else if (rain) blk = true;
      else if (cloud) blk = ((x + y) % 5 == 0);
      else blk = !land && (y % 4 == 0) && (((x + ((y / 4) % 2) * 3) % 6) < 3);
      if (blk) display.drawPixel(x, y, BLK);
    }
}
#endif

// ---------- Calendar ----------
int wrap2A(const String& s, const Fnt& F, int w, String* out) {   // up to two lines, the second trimmed with ".."
  String L[12]; int n = wrapQuote(s, F, w, L, 12);
  if (n <= 0) { out[0] = fitText(s, F, w); return 1; }
  if (n <= 2) { for (int i = 0; i < n; i++) out[i] = L[i]; return n; }
  String rest = L[1]; for (int i = 2; i < n; i++) rest += " " + L[i];
  out[0] = L[0]; out[1] = fitText(rest, F, w); return 2;
}
void drawCalendarA() {
  struct tm lt; getLocalTime(&lt, 100);
  int y = lt.tm_year + 1900, m = lt.tm_mon + 1;
  long todayN = daysFromCivil(y, m, lt.tm_mday);
  if (calSel >= 0) { int sy, sm, sd; civilFromDays(calSel, sy, sm, sd); y = sy; m = sm; }   // a picked day in another month shows that month
  const char* mon[12] = {"January","February","March","April","May","June","July","August","September","October","November","December"};
  if (navInside) { display.fillRect(0, 0, 400, 13, BLK); tx(12, 3, "CALENDAR", F_LAB, 'l', 1, WHT);   // inside: a black bar with the keys
    String h = navHint(); int hw = tw(F_LAB, h, 1); udArrows(388 - hw - 22, 4, WHT); tx(388, 3, h, F_LAB, 'r', 1, WHT); }
  else { hline(12, 210, 14); hline(226, 388, 14); }
  char mm[4]; snprintf(mm, sizeof mm, "%02d", m);
  tx(10, 18, mm, F_MON);
  tx(388, 18, mon[m - 1], F_T20, 'r'); tx(388, 42, String(y), F_T14M, 'r');
  int first = weekdayFromDays(daysFromCivil(y, m, 1)), ndays = daysInMonth(y, m);
  int x0 = 12, y0 = 138, cw = 29;
  const char* dn = "SMTWTFS";
  for (int j = 0; j < 7; j++) tx(x0 + j * cw + 10, y0, String(dn[j]), F_LAB, 'm', 0);
  hline(x0, x0 + 7 * cw - 4, y0 + 11);
  long d1 = daysFromCivil(y, m, 1);
  for (int d = 1; d <= ndays; d++) {
    int idx = first + d - 1, r = idx / 7, j = idx % 7;
    int cx = x0 + j * cw + 10, cy = y0 + 22 + r * 22;
    char b[4]; snprintf(b, sizeof b, "%02d", d);
    long dn = d1 + d - 1;
    if (dn == todayN) { display.fillCircle(cx, cy, 10, BLK); txb(cx, cy + 4, b, F_T11, 'm', 0, WHT); }
    else txb(cx, cy + 4, b, F_T11L, 'm');
    if (dn == calSel) { display.drawRoundRect(cx - 13, cy - 11, 27, 23, 4, BLK); display.drawRoundRect(cx - 12, cy - 10, 25, 21, 3, BLK); }   // picked day: double box
    if (dn != todayN && calHasEvent(dn)) display.fillRect(cx - 3, cy + 7, 7, 2, BLK);       // has events: short bar under the number
  }
  // right side: "coming up", or the picked day (OK steps through the next two weeks; the "add your link" hint is gone, Mat 2026-12-09)
  int ex = 236; vline(ex - 6, 128, 292);
  long today = todayN;
  const char* wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  const char* mo3[12] = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
  bool picked = calSel >= 0;
  if (picked) { int yr, mo, dd; civilFromDays(calSel, yr, mo, dd);
    String t = calSel == today ? String("TODAY") : calSel == today + 1 ? String("TOMORROW") : String(wd[weekdayFromDays(calSel)]) + " " + dd + " " + mo3[mo - 1];
    tx(ex, 130, t, F_LAB, 'l', 1); }
  else tx(ex, 130, "COMING UP", F_LAB, 'l', 1);
  if (!navInside) { String h = BTN_MENU "  DAYS"; if (tw(F_LAB, h, 1) + tw(F_LAB, picked ? "" : "COMING UP", 1) + 10 > 152) h = BTN_MENU;
    tx(388, 130, h, F_LAB, 'r', 1); }
  CalItem it[6]; int ni = calItems(picked ? calSel : -1, it, 6);
  if (ni == 0) { tx(ex, 150, picked ? "Nothing that day" : calOk || cfgIcal.length() == 0 ? "Nothing scheduled" : "Loading calendar...", F_T14); return; }
  // each row: day / time line, then the title on up to two lines (legibility first, Mat 2026-12-09).
  // Little Things carry a LITTLE THING tag in place of a time.
  int yy = 146;
  for (int i = 0; i < ni; i++) {
    const CalEvt& e = *it[i].e; bool lit = it[i].little;
    long d = (long)(e.t / 86400L); int yr, mo, dd; civilFromDays(d, yr, mo, dd);
    String day = d == today ? String("TODAY") : d == today + 1 ? String("TOMORROW") : String(wd[weekdayFromDays(d)]) + " " + dd;
    long sod = e.t % 86400L; int hh = sod / 3600, mi = (sod % 3600) / 60, h12 = hh % 12 ? hh % 12 : 12;
    char tb[12]; snprintf(tb, sizeof tb, "%d:%02d %s", h12, mi, hh < 12 ? "AM" : "PM");
    String when = lit ? String("") : e.allDay ? String("ALL DAY") : String(tb);
    const Fnt& tf = F_T14; int lh = 16;
    String ln[2]; int nl = wrap2A(String(e.title), tf, 152, ln);
    int h = 11 + nl * lh + 5;
    if (yy + h > 298) break;
    if (picked) tx(ex, yy, lit ? String("LITTLE THING") : when, F_LAB, 'l', 1);
    else { if (lit) { when = "LITTLE THING"; if (tw(F_LAB, day, 1) + 10 + tw(F_LAB, when, 1) > 152) day = wd[weekdayFromDays(d)]; }   // TOMORROW + tag: the weekday
      tx(ex, yy, day, F_LAB, 'l', 1); tx(388, yy, when, F_LAB, 'r', 1); }
    for (int k = 0; k < nl; k++) tx(ex, yy + 10 + k * lh, ln[k], tf);
    yy += h;
  }
}

// Horoscope page: see horo_local.ino

// ---------- Tides, sun & moon ----------
void drawTidesA() {
  struct tm lt; getLocalTime(&lt, 100); char db[20]; strftime(db, sizeof db, "%a %d %b", &lt);
  hdrA(String("TIDES  ") + DOT + "  BAINBRIDGE ISLAND", upper(String(db)));
  long dayStart = daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400L;
  long nowW = dayStart + lt.tm_hour * 3600L + lt.tm_min * 60;
  const int X0 = 14, X1 = 386, YT = 38, YB = 150;
  if (nTides >= 2) {
    float lo = 99, hi = -99;
    for (int x = X0; x <= X1; x += 4) { float v = tideAt(dayStart + (long)((x - X0) * 86400L / (X1 - X0))); lo = min(lo, v); hi = max(hi, v); }
    lo -= 1.0f; hi += 1.5f;
    int py = -1, px = -1;
    for (int x = X0; x <= X1; x++) {
      float v = tideAt(dayStart + (long)((x - X0) * 86400L / (X1 - X0)));
      int y = YB - (YB - YT) * (v - lo) / (hi - lo);
      for (int yy = y + 1; yy < YB + 2; yy++) if (yy % 4 == 0) display.drawPixel(x, yy, BLK);      // contour lines under the curve
      if (px >= 0) { display.drawLine(px, py, x, y, BLK); display.drawLine(px, py + 1, x, y + 1, BLK); }
      px = x; py = y;
    }
    int nx = X0 + (nowW - dayStart) * (X1 - X0) / 86400L;
    float nv = tideAt(nowW); int ny = YB - (YB - YT) * (nv - lo) / (hi - lo);
    dashLine(nx, 34, nx, YB + 2, 2, 2); display.fillCircle(nx, ny, 4, WHT); display.drawCircle(nx, ny, 3, BLK); display.drawCircle(nx, ny, 4, BLK);
    for (int i = 0; i < nTides; i++) {
      long tt = (long)tides[i].t - dayStart; if (tt < 2 * 3600L || tt > 22 * 3600L) continue;
      int ex = X0 + tt * (X1 - X0) / 86400L, ey = YB - (YB - YT) * (tides[i].v - lo) / (hi - lo);
      int hh = (tt / 3600) % 24, mi = (tt % 3600) / 60, h12 = hh % 12 ? hh % 12 : 12;
      char b[24]; snprintf(b, sizeof b, "%d:%02d%c  %.1f", h12, mi, hh < 12 ? 'a' : 'p', tides[i].v);
      int ly = tides[i].type == 'H' ? ey - 14 : min(ey + 4, YB - 15);
      int w = tw(F_BODY, b) + 4; display.fillRect(ex - w / 2, ly - 1, w, 10, WHT);
      tx(ex, ly, b, F_BODY, 'm');
    }
  } else tx(200, 90, tideOk ? "No tide data" : "Loading tides...", F_T14, 'm');
  hline(14, 386, 152);
  const char* ax[5] = {"12A", "6A", "12P", "6P", "12A"};
  for (int i = 0; i < 5; i++) tx(i == 0 ? 14 : i == 4 ? 386 : 14 + i * 93, 156, ax[i], F_LAB, i == 0 ? 'l' : i == 4 ? 'r' : 'm', 1);
  hline(12, 388, 176);
  int rise, set; sunTimes(lt, rise, set);
  tx(12, 184, "SUNRISE", F_LAB, 'l', 1); tx(142, 184, "SUNSET", F_LAB, 'l', 1);
  char sb[8]; snprintf(sb, sizeof sb, "%d:%02d", (rise / 60) % 12 ? (rise / 60) % 12 : 12, rise % 60);
  int w1 = tx(12, 196, sb, F_T30); tx(12 + w1 + 4, 214, rise / 60 < 12 ? "AM" : "PM", F_LAB, 'l', 1);
  snprintf(sb, sizeof sb, "%d:%02d", (set / 60) % 12 ? (set / 60) % 12 : 12, set % 60);
  int w2 = tx(142, 196, sb, F_T30); tx(142 + w2 + 4, 214, set / 60 < 12 ? "AM" : "PM", F_LAB, 'l', 1);
  double d = dayNumber(time(nullptr)); double el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d));
  float age = el / 360.0f; int lit = (int)roundf((1 - cosf(el * DR)) * 50);
  tx(266, 184, "MOON", F_LAB, 'l', 1);
  moonDisc(358, 236, 26, age, 2);
  String pn = moonPhaseName(el); int sp = pn.indexOf(' ');
  tx(266, 202, sp > 0 ? pn.substring(0, sp) : pn, F_LAB, 'l', 0);
  if (sp > 0) tx(266, 216, pn.substring(sp + 1), F_LAB, 'l', 0);
  tx(266, 240, String(lit) + "%", F_T14);
  tx(266, 258, "LIT", F_LAB, 'l', 1);
  int dl = set - rise;
  tx(12, 262, String("DAYLIGHT ") + dl / 60 + " H " + dl % 60 + " M", F_LAB, 'l', 1);
  String nxt = "";
  for (int i = 0; i < nTides; i++) if ((long)tides[i].t > nowW) {
    long tt = (long)tides[i].t % 86400L; int hh = tt / 3600, mi = (tt % 3600) / 60;
    char b[40]; snprintf(b, sizeof b, "NEXT %s %d:%02d %s", tides[i].type == 'H' ? "HIGH" : "LOW", hh % 12 ? hh % 12 : 12, mi, hh < 12 ? "AM" : "PM"); nxt = b; break; }
  if (nxt.length()) tx(12, 276, nxt, F_LAB, 'l', 1);
}

// ---------- Page manager (hold MENU) ----------
void drawPageManager() {
  hdrA("PAGES", HINT_MGR_SAVE);
  for (int i = 0; i < NPG_LIVE; i++) {
    int pg = pgOrder[i], y = 24 + i * 20;
    bool cur = i == mgrCursor;
    if (cur && mgrGrab) display.fillRoundRect(10, y, 272, 19, 3, BLK);
    else if (cur) display.drawRoundRect(10, y, 272, 19, 3, BLK);
    uint16_t fg = (cur && mgrGrab) ? WHT : BLK;
    display.drawRect(20, y + 4, 11, 11, fg);
    if (pageOn(pg)) display.fillRect(23, y + 7, 5, 5, fg);
    tx(42, y + 2, PAGES[pg].name, F_T14, 'l', 0, fg);
    if (PAGES[pg].legacy) tx(274, y + 6, "OLDER", F_LAB, 'r', 1, fg);
  }
  // settings: QR straight into the phone settings page (PIN included), plus the address in text
  vline(292, 26, 256);
  tx(343, 24, "CHANGE", F_LAB, 'm', 1); tx(343, 34, "SETTINGS", F_LAB, 'm', 1);   // wording: Mat, 2026-12-18
  if (WiFi.status() == WL_CONNECTED) {
    int qw = drawQR(String("http://") + WiFi.localIP().toString() + "/?pin=" + cfgPin, 294, 46, 96);
    tx(343, 48 + qw, "Scan with your", F_BODY, 'm');
    tx(343, 60 + qw, "phone's camera", F_BODY, 'm');
    tx(343, 76 + qw, "Or type:", F_BODY, 'm');
    tx(343, 88 + qw, fitText(slugName(cfgName, true) + ".local", F_BODY, 100), F_BODY, 'm');
    tx(343, 100 + qw, String("or ") + WiFi.localIP().toString(), F_BODY, 'm');
    tx(343, 116 + qw, String("PIN ") + cfgPin, F_T14M, 'm');
    if (battPct >= 0) tx(343, 136 + qw, String("BATTERY ") + battPct + "%", F_LAB, 'm', 1);
  } else {
    tx(340, 60, "No Wi-Fi", F_T14, 'm');
  }
  tx(12, 262, mgrGrab ? HINT_MGR_GRAB : HINT_MGR, F_LAB, 'l', 1);
  hline(12, 388, 274);
  tx(12, 281, "PHONE MUST BE ON THE SAME WI-FI", F_LAB, 'l', 1);
  tx(388, 281, HINT_SETUP, F_LAB, 'r', 1);
}
