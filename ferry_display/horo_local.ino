// Horoscope page (2026-12-03). Everything here is worked out on the display, no key or service needed:
// the owner's sun sign from their birthday, today's sky from the ephemeris in astro.ino, and a daily reading
// picked from readings.h by the Moon's sign (at local noon) and the owner's sign, in one of four voices.
// With a FreeAstroAPI key set (phone settings) and today's text fetched, the richer API page is shown instead.

const char* const SIGN_NAME[12] = {"Aries", "Taurus", "Gemini", "Cancer", "Leo", "Virgo", "Libra", "Scorpio", "Sagittarius", "Capricorn", "Aquarius", "Pisces"};
const char* const SIGN_RANGE[12] = {"MAR 21 - APR 19", "APR 20 - MAY 20", "MAY 21 - JUN 20", "JUN 21 - JUL 22", "JUL 23 - AUG 22", "AUG 23 - SEP 22",
                                    "SEP 23 - OCT 22", "OCT 23 - NOV 21", "NOV 22 - DEC 21", "DEC 22 - JAN 19", "JAN 20 - FEB 18", "FEB 19 - MAR 20"};

// Sun sign from the saved birthday (birth time optional, taken as Pacific time; noon if blank), else the chosen sign.
int ownerSign() {
  if (cfgBday.length() != 10) return cfgSign;
  int y = cfgBday.substring(0, 4).toInt(), m = cfgBday.substring(5, 7).toInt(), d = cfgBday.substring(8, 10).toInt();
  if (y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return cfgSign;
  int hh = 12, mm = 0;
  if (cfgBtime.length() >= 5) { hh = cfgBtime.substring(0, 2).toInt(); mm = cfgBtime.substring(3, 5).toInt(); }
  time_t t = (time_t)(daysFromCivil(y, m, d) * 86400L + hh * 3600L + mm * 60L + 8 * 3600L);
  return ((int)(bodyLon(B_SUN, dayNumber(t)) / 30)) % 12;
}
// Voice for today: fixed in settings, or a different one each day; OK on the page steps to the next (today only).
int todayVoice() {
  long day = localDayNumber();
  int base = cfgVoice > 0 ? cfgVoice - 1 : (int)(day % NVOICE);
  int bump = day == voiceBumpDay ? voiceBump : 0;
  return (base + bump) % NVOICE;
}
time_t localNoon() {
  time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
  lt.tm_hour = 12; lt.tm_min = 0; lt.tm_sec = 0; return mktime(&lt);
}
// Next time after 'from' that the Sun-Moon elongation passes 'target' (0 = new moon, 180 = full), or 0.
time_t nextMoonPhase(time_t from, double target) {
  auto off = [&](time_t t) { return rev(bodyLon(B_MOON, dayNumber(t)) - bodyLon(B_SUN, dayNumber(t)) - target); };
  double prev = off(from);
  for (time_t t = from + 7200; t < from + 32L * 86400; t += 7200) {
    double o = off(t);
    if (prev > 300 && o < 60) {                         // wrapped past the target
      time_t a = t - 7200, b = t;
      for (int k = 0; k < 10; k++) { time_t c = (a + b) / 2; if (off(c) > 300) a = c; else b = c; }
      return b;
    }
    prev = o;
  }
  return 0;
}

// Sign marks, style A. Cancer keeps its drawn symbol; the other signs use the element/modality system
// (2026-11-29): fire/air triangle up, earth/water down, air/earth with a bar; cardinal = ring at the apex,
// fixed = line through, mutable = double base line.
void signGlyphA(int sn, int cx, int cy, int sz) {
  if (sn == 3) { cancerGlyph(cx, cy, sz, 1); return; }
  int el = sn % 4, mode = sn % 3;                     // element: fire, earth, air, water; mode: cardinal, fixed, mutable
  bool up = el == 0 || el == 2;
  float hw = sz * 0.36f, h = sz * 0.62f;
  int ax = cx, ay = up ? cy - h / 2 : cy + h / 2;      // apex
  int by = up ? cy + h / 2 : cy - h / 2;               // base line y
  for (int o = 0; o < 2; o++) {
    display.drawLine(ax, ay + (up ? o : -o), cx - hw + o, by, BLK);
    display.drawLine(ax, ay + (up ? o : -o), cx + hw - o, by, BLK);
    display.drawFastHLine(cx - hw, by + (up ? -o : o), 2 * hw + 1, BLK);
  }
  if (el == 1 || el == 2) for (int o = 0; o < 2; o++) display.drawFastHLine(cx - hw * 0.75f, cy + (up ? -sz * 0.04f : sz * 0.04f) + o, 1.5f * hw + 1, BLK);
  if (mode == 0) { int r = sz * 0.07f, oy = up ? ay - r - 3 : ay + r + 3; display.drawCircle(ax, oy, r, BLK); display.drawCircle(ax, oy, r - 1, BLK); }
  if (mode == 1) for (int o = 0; o < 2; o++) display.drawFastVLine(cx + o, min(ay, by) - sz * 0.12f, h + sz * 0.24f, BLK);
  if (mode == 2) for (int o = 0; o < 2; o++) display.drawFastHLine(cx - hw, by + (up ? 6 + o : -6 - o), 2 * hw + 1, BLK);
}

void drawHoroscopeLocal() {
  struct tm lt; getLocalTime(&lt, 100); char db[20]; strftime(db, sizeof db, "%a %d %b", &lt);
  int sn = ownerSign(), v = todayVoice();
  hdrA(String("TODAY  ") + DOT + "  " + upper(String(SIGN_NAME[sn])), upper(String(db)));
  // sign block, left
  signGlyphA(sn, 70, 58, 66);
  tx(70, 92, fitText(upper(String(SIGN_NAME[sn])), F_T17, 128), F_T17, 'm', 1);
  tx(70, 112, SIGN_RANGE[sn], F_LAB, 'm', 1);
  // today's sky, right: where the Moon and planets are, R = retrograde
  double d = dayNumber(time(nullptr));
  const char* bn[6] = {"MOON", "MERCURY", "VENUS", "MARS", "JUPITER", "SATURN"};
  const int bb[6] = {B_MOON, B_MERCURY, B_VENUS, B_MARS, B_JUPITER, B_SATURN};
  for (int i = 0; i < 6; i++) {
    int x = 150 + (i % 2) * 122, y = 30 + (i / 2) * 31;
    tx(x, y, bn[i], F_LAB, 'l', 1);
    String val = upper(String(SIGN_NAME[(int)(bodyLon(bb[i], d) / 30) % 12]));
    int w = tx(x, y + 12, val, F_T14);
    if (bodyRetro(bb[i], d)) tx(x + w + 4, y + 14, "R", F_LAB, 'l', 0);
  }
  hline(12, 388, 126);
  // reading: moon sign at local noon x owner sign, largest type that fits
  int moonSn = (int)(bodyLon(B_MOON, dayNumber(localNoon())) / 30) % 12;
  String r = READINGS[v][moonSn * 12 + sn];
  const Fnt* tiers[4] = {&F_T30, &F_T20, &F_T17, &F_SERIF}; const int lhs[4] = {34, 25, 22, 17};
  String lines[10]; int n = -1, t = 0;
  const int TOP = 134, BOT = 264, W = 376;              // text block plus the credit line, centred in this band
  for (t = 0; t < 4; t++) { int m = wrapQuote(r, *tiers[t], W, lines, 10); if (m > 0 && m <= (t == 0 ? 3 : 10) && m * lhs[t] + 18 <= BOT - TOP) { n = m; break; } }
  if (n < 0) { t = 3; n = max(0, wrapQuote(r, F_SERIF, W, lines, 10)); }
  int y = TOP + (BOT - TOP - (n * lhs[t] + 18)) / 2;
  for (int i = 0; i < n; i++) { tx(12, y + (lhs[t] - tiers[t]->px) / 2, lines[i], *tiers[t]); y += lhs[t]; }
  tx(12, y + 6, String("AFTER ") + VOICE_NAME[v], F_LAB, 'l', 1);
  // footer: moon phase and next full moon, voice hint
  hline(12, 388, 270);
  double el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d));
  String ft = moonPhaseName(el);
  bool waxing = el < 180;
  time_t nx = nextMoonPhase(time(nullptr), waxing ? 180 : 0);   // waxing: next full moon; waning: next new moon
  if (nx) { struct tm ftm; localtime_r(&nx, &ftm); char b2[12]; strftime(b2, sizeof b2, "%b %d", &ftm); ft += String("  ") + DOT + (waxing ? "  FULL " : "  NEW ") + b2; }
  tx(12, 278, upper(ft), F_LAB, 'l', 1);
  if (!BOARD_NATIVE && KEY_PREV >= 0) { if (!navInside) tx(388, 278, BTN_MENU "  VOICES", F_LAB, 'r', 1); }   // 2026-12-14: inside the page, UP / DOWN
  else if (VOICE_ARROW) { tx(380, 278, VOICE_HINT, F_LAB, 'r', 1); arrowRight(384, 283); }   // EXIT (or OK) = next voice
  else tx(388, 278, VOICE_HINT, F_LAB, 'r', 1);
}

void drawHoroscopeA() {
  if (cfgAstro.length() && hsOk) drawHoroscopeApi(); else drawHoroscopeLocal();
}

// FreeAstroAPI layout (when a key is set and today's text arrived): theme, scores, lucky items.
void drawHoroscopeApi() {
  struct tm lt; getLocalTime(&lt, 100); char db[20]; strftime(db, sizeof db, "%a %d %b", &lt);
  int sn = ownerSign();
  hdrA(String("TODAY  ") + DOT + "  " + upper(String(SIGN_NAME[sn])), upper(String(db)));
  signGlyphA(sn, 76, 100, 110);
  tx(76, 160, upper(String(SIGN_NAME[sn])), F_T17, 'm', 2); tx(76, 190, SIGN_RANGE[sn], F_LAB, 'm', 1);
  if (!hsOk) {
    tx(150, 40, cfgAstro.length() ? "Waiting for horoscope..." : "Add a horoscope key in settings", F_T14);
  } else {
    int y = 32;
    String body = hs.theme; if (hs.keywords.length()) body += ". " + hs.keywords + ".";
    String ln = ""; int lines = 0;
    // wrap into 236 px lines, serif
    String word = ""; String text = body + " ";
    for (unsigned i = 0; i < text.length(); i++) {
      char c = text.charAt(i);
      if (c != ' ') { word += c; continue; }
      String t = ln.length() ? ln + " " + word : word;
      if (tw(F_SERIF, t) <= 236) ln = t; else { tx(150, y, ln, F_SERIF); y += 17; lines++; ln = word; }
      word = "";
      if (lines >= 5) break;
    }
    if (ln.length() && lines < 6) tx(150, y, ln, F_SERIF);
    hline(150, 388, 128);
    const char* lab[4] = {"LOVE", "CAREER", "HEALTH", "MONEY"}; int val[4] = {hs.love, hs.career, hs.health, hs.money};
    for (int i = 0; i < 4; i++) {
      int x = 150 + (i % 2) * 124, yy = 138 + (i / 2) * 22;
      tx(x, yy + 2, lab[i], F_LAB, 'l', 1);
      int dots = constrain((val[i] + 10) / 20, 0, 5);
      for (int k = 0; k < 5; k++) { if (k < dots) display.fillCircle(x + 68 + k * 10, yy + 7, 3, BLK); else display.drawCircle(x + 68 + k * 10, yy + 7, 3, BLK); }
    }
  }
  hline(12, 388, 206);
  const char* ll[3] = {"LUCKY NUMBER", "LUCKY COLOR", "LUCKY TIME"};
  String lv[3] = {hsOk ? hs.luckyNumber : String("-"), hsOk ? hs.luckyColor : String("-"), hsOk ? hs.luckyTime : String("-")};
  for (int i = 0; i < 3; i++) {
    int x = 12 + i * 126; tx(x, 214, ll[i], F_LAB, 'l', 1);
    tx(x, 228, fitText(lv[i], F_T20, 118), F_T20);
  }
  double d = dayNumber(time(nullptr)); double el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d));
  String ph = hsOk && hs.moonPhase.length() ? hs.moonPhase : String(moonPhaseName(el));
  String sg = hsOk && hs.moonSign.length() ? hs.moonSign : String(SIGN_ABBR[(int)(bodyLon(B_MOON, d) / 30)]);
  tx(12, 282, upper(String("MOON  ") + ph + "  " + DOT + "  IN " + sg), F_LAB, 'l', 1);
}

