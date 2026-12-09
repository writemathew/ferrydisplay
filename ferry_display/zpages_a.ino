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
void drawScheduleA() {
  const RouteDef& R = ROUTES[routeSel];
  hdrA(String("SAILINGS  ") + DOT + "  " + upper(R.title), nowStr());
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 206 : 12; Sailing* s = c ? schedB : schedA; int n = c ? nSchedB : nSchedA;
    tx(x0, 26, upper(String("To ") + (c ? R.a : R.b)), F_LAB, 'l', 1);
    tx(x0 + 179, 26, "CARS", F_LAB, 'r', 1);
    if (n == 0) { tx(x0 + 2, 60, schedOk ? "No more sailings today" : "Waiting for data...", F_T14); continue; }
    bool prevPM = false;
    for (int i = 0; i < n; i++) {
      int y = 40 + i * 19;
      bool pm = isPM(s[i].time);
      String t = (i == 0 || pm != prevPM) ? hmAP(s[i].time) : hm(s[i].time);
      prevPM = pm;
      txb(x0 + 2, y + 13, t, i == 0 ? F_T14M : F_T14);
      if (s[i].cancelled) { display.drawFastHLine(x0 + 2, y + 8, tw(i == 0 ? F_T14M : F_T14, t), BLK); }
      txb(x0 + 78, y + 13, upper(fitText(s[i].vessel, F_LAB, 68)), F_LAB, 'l', 0);
      txb(x0 + 179, y + 13, s[i].cancelled ? String("CXL") : s[i].cars < 0 ? String("-") : String(s[i].cars), F_BODY, 'r');
    }
    display.drawRoundRect(x0 - 4, 38, 187, 18, 2, BLK);          // next sailing
  }
  hline(12, 388, 180);
  int x = 12 + tx(12, 187, "ROUTE", F_LAB, 'l', 1) + 8;
  for (int i = 0; i < NROUTES; i++) {
    int w = tw(F_LAB, ROUTES[i].code, 1) + 12;
    if (i == routeSel) { display.fillRoundRect(x, 184, w, 15, 7, BLK); tx(x + w / 2, 187, ROUTES[i].code, F_LAB, 'm', 1, WHT); }
    else tx(x + w / 2, 187, ROUTES[i].code, F_LAB, 'm', 1);
    x += w + 3;
  }
  hline(12, 388, 206);
  tx(12, 214, BTN_OK "  NEXT ROUTE", F_LAB, 'l', 1);
  tx(12, 232, R.title, F_T30);
  tx(12, 276, "Sailings left today", F_BODY);
}

// ---------- Weather ----------
const char* compass(int deg) { const char* n[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}; return n[((deg + 22) / 45) % 8]; }
void drawWeatherA() {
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
  const char* lab[3] = {"HUMIDITY", "WIND", "PRESSURE"};
  String val[3] = {isnan(w.humidity) ? String("-") : String((int)roundf(w.humidity)) + "%",
                   isnan(w.wind) ? String("-") : String((int)roundf(w.wind)) + " mph " + compass(w.windDir),
                   String(w.pressHpa * 0.02953f, 2) + " inHg"};
  for (int i = 0; i < 3; i++) {
    int x = 12 + i * 126;
    tx(x, 236, lab[i], F_LAB, 'l', 1);
    int vw = tx(x, 247, val[i], F_T17);
    if (i == 2 && !isnan(w.pressTrend) && fabsf(w.pressTrend) >= 1.0f) { if (w.pressTrend < 0) triDown(x + vw + 8, 256, 4); else triUp(x + vw + 8, 256, 4); }
  }
  tx(12, 282, upper(rainSummary(w)), F_LAB, 'l', 1);
  if (!isnan(w.rainToday)) tx(388, 282, String(w.rainToday, 2) + " IN TODAY", F_LAB, 'r', 1);
}

// ---------- Kitsap rain & cloud (OK = hour) ----------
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
  { String t = String("KITSAP  ") + DOT + "  RAIN & CLOUD"; int bw = tw(F_LAB, t, 1) + 20;
    display.fillRect(0, 0, bw, 21, WHT); hline(0, bw, 20); vline(bw - 1, 0, 20);
    tx(10, 6, t, F_LAB, 'l', 1); }
  int hx = rProjX(HOME_LON), hy = rProjY(HOME_LAT);
  display.fillCircle(hx, hy, 5, WHT); display.drawCircle(hx, hy, 4, BLK); display.fillCircle(hx, hy, 1, BLK);
  display.fillRect(hx + 7, hy - 9, 32, 11, WHT); tx(hx + 8, hy - 8, "HOME", F_LAB, 'l', 1);
  display.fillRect(0, 266, 400, 34, WHT); hline(0, 400, 266);
  const char* steps[4] = {"NOW", "+1H", "+2H", "+3H"};
  for (int k = 0; k < 4; k++) {
    int x = 12 + k * 52;
    if (k == h) { display.fillRoundRect(x, 273, 44, 16, 8, BLK); tx(x + 22, 277, steps[k], F_LAB, 'm', 1, WHT); }
    else tx(x + 22, 277, steps[k], F_LAB, 'm', 1);
  }
  display.fillRect(334, 272, 8, 8, BLK); tx(346, 271, "RAIN", F_LAB, 'l', 1);
  display.drawRect(334, 286, 8, 8, BLK); display.drawLine(334, 293, 341, 286, BLK); display.drawLine(334, 290, 338, 286, BLK); display.drawLine(337, 293, 341, 289, BLK);
  tx(346, 285, "CLOUD", F_LAB, 'l', 1);
  if (rdOk) tx(226, 279, upper(fitText(radarSummary(r), F_BODY, 90)), F_BODY, 'l');
}

// ---------- Calendar ----------
void drawCalendarA() {
  struct tm lt; getLocalTime(&lt, 100);
  int y = lt.tm_year + 1900, m = lt.tm_mon + 1;
  const char* mon[12] = {"January","February","March","April","May","June","July","August","September","October","November","December"};
  hline(12, 210, 14); hline(226, 388, 14);
  char mm[4]; snprintf(mm, sizeof mm, "%02d", m);
  tx(10, 18, mm, F_MON);
  tx(388, 18, mon[m - 1], F_T20, 'r'); tx(388, 42, String(y), F_T14M, 'r');
  int first = weekdayFromDays(daysFromCivil(y, m, 1)), ndays = daysInMonth(y, m);
  int x0 = 12, y0 = 138, cw = 29;
  const char* dn = "SMTWTFS";
  for (int j = 0; j < 7; j++) tx(x0 + j * cw + 10, y0, String(dn[j]), F_LAB, 'm', 0);
  hline(x0, x0 + 7 * cw - 4, y0 + 11);
  for (int d = 1; d <= ndays; d++) {
    int idx = first + d - 1, r = idx / 7, j = idx % 7;
    int cx = x0 + j * cw + 10, cy = y0 + 22 + r * 22;
    char b[4]; snprintf(b, sizeof b, "%02d", d);
    if (d == lt.tm_mday) { display.fillCircle(cx, cy, 10, BLK); txb(cx, cy + 4, b, F_T11, 'm', 0, WHT); }
    else txb(cx, cy + 4, b, F_T11L, 'm');
  }
  int ex = 236; vline(ex - 6, 128, 292);
  tx(ex, 130, "COMING UP", F_LAB, 'l', 1);
  if (cfgIcal.length() == 0) { tx(ex, 150, "Add your iCal link", F_T14); tx(ex, 170, "in settings (hold " BTN_MENU, F_BODY); tx(ex, 184, "for the address and PIN)", F_BODY); return; }
  if (!calOk && nCal == 0) { tx(ex, 150, "Loading calendar...", F_T14); return; }
  if (nCal == 0) { tx(ex, 150, "Nothing scheduled", F_T14); return; }
  long today = daysFromCivil(y, m, lt.tm_mday);
  int yy = 146;
  const char* wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  for (int i = 0; i < nCal && i < 4; i++) {
    long d = (long)(cal[i].t / 86400L); int yr, mo, dd; civilFromDays(d, yr, mo, dd);
    String day = d == today ? String("TODAY") : d == today + 1 ? String("TOMORROW") : String(wd[weekdayFromDays(d)]) + " " + dd;
    long sod = cal[i].t % 86400L; int hh = sod / 3600, mi = (sod % 3600) / 60, h12 = hh % 12 ? hh % 12 : 12;
    char tb[12]; snprintf(tb, sizeof tb, "%d:%02d %s", h12, mi, hh < 12 ? "AM" : "PM");
    tx(ex, yy, day, F_LAB, 'l', 1); tx(388, yy, cal[i].allDay ? "ALL DAY" : tb, F_LAB, 'r', 1);
    tx(ex, yy + 9, fitText(cal[i].title, F_T14, 150), F_T14);
    yy += 34;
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
  for (int i = 0; i < NPG; i++) {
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
  tx(343, 28, "SETTINGS", F_LAB, 'm', 1);
  if (WiFi.status() == WL_CONNECTED) {
    int qw = drawQR(String("http://") + WiFi.localIP().toString() + "/?pin=" + cfgPin, 294, 40, 100);
    tx(343, 44 + qw, "SCAN WITH", F_LAB, 'm', 1);
    tx(343, 56 + qw, "YOUR PHONE", F_LAB, 'm', 1);
    tx(343, 74 + qw, slugName(cfgName, true) + ".local", F_BODY, 'm');
    tx(343, 88 + qw, WiFi.localIP().toString(), F_BODY, 'm');
    tx(343, 104 + qw, String("PIN ") + cfgPin, F_T14M, 'm');
    if (battPct >= 0) tx(343, 124 + qw, String("BATTERY ") + battPct + "%", F_LAB, 'm', 1);
  } else {
    tx(340, 60, "No WiFi", F_T14, 'm');
  }
  tx(12, 262, mgrGrab ? HINT_MGR_GRAB : HINT_MGR, F_LAB, 'l', 1);
  hline(12, 388, 274);
  tx(12, 281, "PHONE ON THE SAME WIFI", F_LAB, 'l', 1);
  tx(388, 281, HINT_SETUP, F_LAB, 'r', 1);
}
