// Astrology pages computed on the device (no API, no key): Sky now (wheel) and Week ahead.
// Positions: Paul Schlyter's low-precision method, geocentric ecliptic longitude, equinox of date.
// Checked on PC against J2000 positions and the Nov 25 - Dec 15 2024 Mercury retrograde.
// Layout follows Mat's approved SVG pages (sky-wheel.svg, week-ahead.svg), 1-bit.

enum Body { B_SUN, B_MOON, B_MERCURY, B_VENUS, B_MARS, B_JUPITER, B_SATURN, NBODY };
const char* SIGN_ABBR[12] = {"Ari", "Tau", "Gem", "Can", "Leo", "Vir", "Lib", "Sco", "Sag", "Cap", "Aqu", "Pis"};
const uint8_t SIGN_ELEMENT[12] = {G_FIRE, G_EARTH, G_AIR, G_WATER, G_FIRE, G_EARTH, G_AIR, G_WATER, G_FIRE, G_EARTH, G_AIR, G_WATER};

// ---------- ephemeris ----------
double rev(double x) { x = fmod(x, 360.0); return x < 0 ? x + 360.0 : x; }
double wrap180(double x) { x = rev(x); return x > 180 ? x - 360 : x; }
#define DR (PI / 180.0)

// Days since 2000 Jan 0.0 UT, from a Unix time.
double dayNumber(time_t t) { return (double)(t - 946598400L) / 86400.0; }

void elements(int b, double d, double& N, double& i, double& w, double& a, double& e, double& M) {
  switch (b) {
    case B_SUN:     N = 0; i = 0; w = 282.9404 + 4.70935E-5 * d; a = 1.0; e = 0.016709 - 1.151E-9 * d; M = 356.0470 + 0.9856002585 * d; break;
    case B_MOON:    N = 125.1228 - 0.0529538083 * d; i = 5.1454; w = 318.0634 + 0.1643573223 * d; a = 60.2666; e = 0.054900; M = 115.3654 + 13.0649929509 * d; break;
    case B_MERCURY: N = 48.3313 + 3.24587E-5 * d; i = 7.0047 + 5.00E-8 * d; w = 29.1241 + 1.01444E-5 * d; a = 0.387098; e = 0.205635 + 5.59E-10 * d; M = 168.6562 + 4.0923344368 * d; break;
    case B_VENUS:   N = 76.6799 + 2.46590E-5 * d; i = 3.3946 + 2.75E-8 * d; w = 54.8910 + 1.38374E-5 * d; a = 0.723330; e = 0.006773 - 1.302E-9 * d; M = 48.0052 + 1.6021302244 * d; break;
    case B_MARS:    N = 49.5574 + 2.11081E-5 * d; i = 1.8497 - 1.78E-8 * d; w = 286.5016 + 2.92961E-5 * d; a = 1.523688; e = 0.093405 + 2.516E-9 * d; M = 18.6021 + 0.5240207766 * d; break;
    case B_JUPITER: N = 100.4542 + 2.76854E-5 * d; i = 1.3030 - 1.557E-7 * d; w = 273.8777 + 1.64505E-5 * d; a = 5.20256; e = 0.048498 + 4.469E-9 * d; M = 19.8950 + 0.0830853001 * d; break;
    default:        N = 113.6634 + 2.38980E-5 * d; i = 2.4886 - 1.081E-7 * d; w = 339.3939 + 2.97661E-5 * d; a = 9.55475; e = 0.055546 - 9.499E-9 * d; M = 316.9670 + 0.0334442282 * d; break;
  }
}

// Heliocentric (or geocentric, for the Moon) ecliptic x, y and distance; v = true anomaly.
void orbit(double N, double i, double w, double a, double e, double M, double& xh, double& yh, double& r, double& v) {
  M = rev(M);
  double E = M + (e * sin(M * DR) * (1 + e * cos(M * DR))) / DR;
  for (int k = 0; k < 8; k++) E = E - (E - e / DR * sin(E * DR) - M) / (1 - e * cos(E * DR));
  double xv = a * (cos(E * DR) - e), yv = a * sqrt(1 - e * e) * sin(E * DR);
  v = atan2(yv, xv) / DR; r = sqrt(xv * xv + yv * yv);
  xh = r * (cos(N * DR) * cos((v + w) * DR) - sin(N * DR) * sin((v + w) * DR) * cos(i * DR));
  yh = r * (sin(N * DR) * cos((v + w) * DR) + cos(N * DR) * sin((v + w) * DR) * cos(i * DR));
}

double bodyLon(int b, double d) {
  double N, i, w, a, e, M, xh, yh, r, v;
  elements(B_SUN, d, N, i, w, a, e, M);
  orbit(N, i, w, a, e, M, xh, yh, r, v);
  double sunLon = rev(v + w), rs = r, Msun = M, wsun = w;
  if (b == B_SUN) return sunLon;
  elements(b, d, N, i, w, a, e, M);
  orbit(N, i, w, a, e, M, xh, yh, r, v);
  double L = rev(atan2(yh, xh) / DR);
  auto s = [](double x) { return sin(x * DR); };
  auto c = [](double x) { return cos(x * DR); };
  if (b == B_MOON) {
    double Mm = M, Ls = rev(Msun + wsun), Lm = rev(Mm + w + N), D = Lm - Ls, F = Lm - N, Ms = Msun;
    L += -1.274 * s(Mm - 2 * D) + 0.658 * s(2 * D) - 0.186 * s(Ms) - 0.059 * s(2 * Mm - 2 * D) - 0.057 * s(Mm - 2 * D + Ms)
         + 0.053 * s(Mm + 2 * D) + 0.046 * s(2 * D - Ms) + 0.041 * s(Mm - Ms) - 0.035 * s(D) - 0.031 * s(Mm + Ms)
         - 0.015 * s(2 * F - 2 * D) + 0.011 * s(Mm - 4 * D);
    return rev(L);
  }
  double Mj = 19.8950 + 0.0830853001 * d, Msa = 316.9670 + 0.0334442282 * d;
  if (b == B_JUPITER || b == B_SATURN) {
    if (b == B_JUPITER)
      L += -0.332 * s(2 * Mj - 5 * Msa - 67.6) - 0.056 * s(2 * Mj - 2 * Msa + 21) + 0.042 * s(3 * Mj - 5 * Msa + 21)
           - 0.036 * s(Mj - 2 * Msa) + 0.022 * c(Mj - Msa) + 0.023 * s(2 * Mj - 3 * Msa + 52) - 0.016 * s(Mj - 5 * Msa - 69);
    else
      L += 0.812 * s(2 * Mj - 5 * Msa - 67.6) - 0.229 * c(2 * Mj - 4 * Msa - 2) + 0.119 * s(Mj - 2 * Msa - 3)
           + 0.046 * s(2 * Mj - 6 * Msa - 69) + 0.014 * s(Mj - 3 * Msa + 32);
    xh = r * cos(L * DR); yh = r * sin(L * DR);
  }
  double xs = rs * cos(sunLon * DR), ys = rs * sin(sunLon * DR);
  return rev(atan2(yh + ys, xh + xs) / DR);
}

bool bodyRetro(int b, double d) {   // apparent motion backwards over the next day
  if (b == B_SUN || b == B_MOON) return false;
  return wrap180(bodyLon(b, d + 1) - bodyLon(b, d)) < 0;
}

// ---------- drawing helpers ----------
void drawGlyph(int g, int cx, int cy, float scale, uint16_t col) {
  int s0 = pgm_read_byte(&GLYPH_INDEX[g][0]), ns = pgm_read_byte(&GLYPH_INDEX[g][1]);
  for (int s = s0; s < s0 + ns; s++) {
    int p0 = pgm_read_word(&GLYPH_STROKES[s][0]), np = pgm_read_word(&GLYPH_STROKES[s][1]);
    for (int p = p0; p + 1 < p0 + np; p++) {
      int x0 = cx + (int16_t)pgm_read_word(&GLYPH_PTS[p][0]) * scale / 10, y0 = cy + (int16_t)pgm_read_word(&GLYPH_PTS[p][1]) * scale / 10;
      int x1 = cx + (int16_t)pgm_read_word(&GLYPH_PTS[p + 1][0]) * scale / 10, y1 = cy + (int16_t)pgm_read_word(&GLYPH_PTS[p + 1][1]) * scale / 10;
      thickLine(x0, y0, x1, y1, col);
    }
  }
  if (g == G_SUN) display.fillCircle(cx, cy, 2, col);   // centre dot
}

void headerBar(const char* title, bool withDate) {
  display.fillRect(0, 0, 400, 34, GxEPD_BLACK);
  display.setFont(&FreeSansBold9pt7b);
  display.setTextColor(GxEPD_WHITE);
  display.setCursor(12, 23); display.print(title);
  struct tm now;
  if (withDate && getLocalTime(&now, 100)) {
    char buf[24]; strftime(buf, sizeof buf, "%a %d %b", &now);
    display.setCursor(388 - textWidth(buf), 23); display.print(buf);
  }
  display.setTextColor(GxEPD_BLACK);
}

void centerText(const String& s, int cx, int baseline) {
  display.setCursor(cx - textWidth(s) / 2, baseline); display.print(s);
}

// ---------- Sky now ----------
void drawSkyPage() {
  double d = dayNumber(time(nullptr));
  double L[NBODY]; bool rx[NBODY];
  for (int b = 0; b < NBODY; b++) { L[b] = bodyLon(b, d); rx[b] = bodyRetro(b, d); }
  const int CX = 130, CY = 165;
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    headerBar("Sky now", true);
    // ring: outer 105 (3 px), inner 70, spokes on sign boundaries; Aries starts at 9 o'clock, counter-clockwise
    for (int k = 0; k < 3; k++) display.drawCircle(CX, CY, 105 - k, GxEPD_BLACK);
    display.drawCircle(CX, CY, 70, GxEPD_BLACK);
    for (int k = 0; k < 12; k++) {
      double a = (180 + 30 * k) * DR;
      display.drawLine(CX + 70 * cos(a), CY - 70 * sin(a), CX + 105 * cos(a), CY - 105 * sin(a), GxEPD_BLACK);
      double m = (180 + 30 * k + 15) * DR;
      drawGlyph(SIGN_ELEMENT[k], CX + 88 * cos(m), CY - 88 * sin(m), 0.9, GxEPD_BLACK);
    }
    // planets inside the ring; bodies within 14 degrees of the previous one step inward
    int order[NBODY]; for (int b = 0; b < NBODY; b++) order[b] = b;
    for (int a = 0; a < NBODY; a++) for (int b = a + 1; b < NBODY; b++) if (L[order[b]] < L[order[a]]) { int t = order[a]; order[a] = order[b]; order[b] = t; }
    int lane = 0;
    for (int k = 0; k < NBODY; k++) {
      int b = order[k];
      lane = (k > 0 && fabs(wrap180(L[b] - L[order[k - 1]])) < 14) ? (lane + 1) % 2 : 0;
      double a = (180 + L[b]) * DR, r = lane ? 30 : 50;
      drawGlyph(G_SUN + b, CX + r * cos(a), CY - r * sin(a), 0.8, GxEPD_BLACK);
    }
    // list: body, sign, degree bar, Rx
    display.drawLine(252, 34, 252, 300, GxEPD_BLACK);
    for (int b = 0; b < NBODY; b++) {
      int y = 60 + b * 31;
      int sign = (int)(L[b] / 30);
      drawGlyph(G_SUN + b, 272, y, 0.8, GxEPD_BLACK);
      drawGlyph(SIGN_ELEMENT[sign], 304, y, 0.8, GxEPD_BLACK);
      display.setFont(nullptr); display.setTextSize(1);
      display.setCursor(318, y - 3); display.print(SIGN_ABBR[sign]);
      int deg = (int)fmod(L[b], 30.0);
      display.drawRect(340, y - 3, 31, 7, GxEPD_BLACK);
      display.fillRect(340, y - 3, 1 + deg * 30 / 29, 7, GxEPD_BLACK);
      if (rx[b]) { display.setCursor(377, y - 3); display.print("Rx"); }
    }
  } while (display.nextPage());
  display.powerOff();
}

String skySignature() {
  double d = dayNumber(time(nullptr));
  String s = "sky";
  for (int b = 0; b < NBODY; b++) s += String((int)(bodyLon(b, d) / 2)) + (bodyRetro(b, d) ? "r" : "");   // redraw every 2 degrees of motion
  struct tm now; if (getLocalTime(&now, 100)) s += String(now.tm_yday);
  return s;
}

// ---------- Week ahead ----------
// AspectHit is declared in ferry_types.h (Arduino needs structs used in function signatures declared first).
const int ASPECT_DEG[5] = {0, 60, 90, 120, 180};

// First exact major aspects among Sun..Saturn (Moon left out: it aspects everything daily) in [d0, d0+7].
int findAspects(double d0, AspectHit* out, int maxN) {
  const int bodies[] = {B_SUN, B_MERCURY, B_VENUS, B_MARS, B_JUPITER, B_SATURN};
  const double STEP = 0.25;   // 6 h
  double prevL[6], curL[6];
  for (int k = 0; k < 6; k++) prevL[k] = bodyLon(bodies[k], d0);
  int n = 0;
  AspectHit all[24];
  for (double t = d0 + STEP; t <= d0 + 7 + 1e-6; t += STEP) {
    for (int k = 0; k < 6; k++) curL[k] = bodyLon(bodies[k], t);
    for (int p = 0; p < 6; p++)
      for (int q = p + 1; q < 6; q++) {
        double s0 = wrap180(prevL[p] - prevL[q]), s1 = wrap180(curL[p] - curL[q]);
        for (int kind = 0; kind < 5; kind++)
          for (int sgn = -1; sgn <= 1; sgn += 2) {
            if ((kind == 0 || kind == 4) && sgn == 1) continue;   // 0 and 180 only once
            double T = sgn * ASPECT_DEG[kind];
            double h0 = wrap180(s0 - T), h1 = wrap180(s1 - T);
            if ((h0 <= 0) != (h1 <= 0) && fabs(h1 - h0) < 90 && n < 24) {
              double f = h0 / (h0 - h1);
              all[n++] = {t - STEP + f * STEP, bodies[p], bodies[q], kind};
            }
          }
      }
    for (int k = 0; k < 6; k++) prevL[k] = curL[k];
  }
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) if (all[b].d < all[a].d) { AspectHit t = all[a]; all[a] = all[b]; all[b] = t; }
  int m = min(n, maxN);
  for (int k = 0; k < m; k++) out[k] = all[k];
  return m;
}

void drawWeekPage() {
  time_t nowT = time(nullptr);
  struct tm lt; localtime_r(&nowT, &lt);
  struct tm noon = lt; noon.tm_hour = 12; noon.tm_min = 0; noon.tm_sec = 0;
  time_t noonT = mktime(&noon);
  const char* DAYL = "SMTWTFS";
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    headerBar("Week ahead", true);
    display.fillRect(20, 42, 48, 104, GxEPD_BLACK);   // today
    for (int k = 0; k < 7; k++) {
      time_t t = noonT + (time_t)k * 86400;
      struct tm dt; localtime_r(&t, &dt);
      int cx = 44 + 52 * k;
      uint16_t col = k == 0 ? GxEPD_WHITE : GxEPD_BLACK;
      display.setTextColor(col);
      display.setFont(&FreeSansBold9pt7b);
      centerText(String(DAYL[dt.tm_wday]), cx, 68);
      int sign = (int)(bodyLon(B_MOON, dayNumber(t)) / 30);
      drawGlyph(SIGN_ELEMENT[sign], cx, 96, 1.0, col);
      display.setFont(&FreeSans9pt7b);
      centerText(SIGN_ABBR[sign], cx, 133);
    }
    display.setTextColor(GxEPD_BLACK);
    display.fillRect(0, 157, 400, 2, GxEPD_BLACK);

    AspectHit hits[3];
    int n = findAspects(dayNumber(nowT), hits, 3);
    display.setFont(&FreeSans9pt7b);
    if (n == 0) { display.setCursor(20, 216); display.print("No major aspects this week"); }
    const int ASPECT_GLYPH[5] = {G_CONJ, G_SEXT, G_SQUARE, G_TRINE, G_OPP};
    for (int k = 0; k < n; k++) {
      int y = 190 + 36 * k;
      drawGlyph(G_SUN + hits[k].a, 30, y, 0.8, GxEPD_BLACK);
      drawGlyph(ASPECT_GLYPH[hits[k].kind], 70, y, 1.0, GxEPD_BLACK);
      drawGlyph(G_SUN + hits[k].b, 110, y, 0.8, GxEPD_BLACK);
      // bar runs across the week and ends when the aspect is exact
      float f = constrain((hits[k].d - dayNumber(nowT)) / 7.0, 0.0, 1.0);
      display.fillRect(150, y - 3, max(4, (int)(f * 190)), 6, GxEPD_BLACK);
      time_t te = 946598400L + (time_t)(hits[k].d * 86400.0);
      struct tm et; localtime_r(&te, &et);
      char buf[12]; strftime(buf, sizeof buf, "%a", &et);
      display.setCursor(388 - textWidth(buf), y + 5); display.print(buf);
    }
  } while (display.nextPage());
  display.powerOff();
}

String weekSignature() {
  struct tm now; return getLocalTime(&now, 100) ? String("wk") + String(now.tm_yday) : String("wk?");
}
