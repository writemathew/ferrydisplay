// Today page: FreeAstroAPI daily horoscope for Cancer. Layout follows Mat's today-page1.svg.
// GET https://api.freeastroapi.com/api/v2/horoscope/daily/sign?sign=cancer&date=today&tz_str=America/Los_Angeles
// Key: FREE_ASTRO_KEY in secrets.h (Mat, 2026-11-29: key lives on the display). Free plan: 80 requests/day;
// this fetches once per local day (plus hourly retries after a failure).

#ifndef FREE_ASTRO_KEY
#define FREE_ASTRO_KEY ""
#endif

bool fetchHoroscope() {
  if (cfgAstro.length() == 0) { Serial.println("horoscope: no key set (phone setup page)"); return false; }
  String sg = SIGN_NAME[ownerSign()]; sg.toLowerCase();
  String url = "https://api.freeastroapi.com/api/v2/horoscope/daily/sign?sign=" + sg + "&date=today&tz_str=America/Los_Angeles&lang=en";
  int code = 0; String body = netGet(url, "x-api-key", cfgAstro, 15000, &code);   // runs off the main loop (netGet)
  if (code != 200) Serial.printf("horoscope HTTP %d\n", code);
  Serial.printf("GET freeastroapi -> %d, %d bytes\n", code, body.length());
  if (body.isEmpty()) return false;
  return parseHoroscope(body, hs);
}

bool parseHoroscope(const String& body, Horoscope& h) {
  String data = jsonSection(body, "data");
  if (data.isEmpty()) return false;
  h.date = jsonStr(data, "date");
  h.sign = jsonStr(data, "sign_label");
  String scores = jsonSection(data, "scores");
  h.overall = jsonNum(scores, "overall"); h.love = jsonNum(scores, "love"); h.career = jsonNum(scores, "career");
  h.money = jsonNum(scores, "money"); h.health = jsonNum(scores, "health");
  String lucky = jsonSection(data, "lucky");
  h.luckyColor = jsonStr(jsonSection(lucky, "color"), "label");
  h.luckyNumber = String((int)jsonNum(lucky, "number"));
  h.luckyTime = jsonStr(jsonSection(lucky, "time_window"), "display");   // tz of this window: to verify (may be UTC)
  String content = jsonSection(data, "content");
  h.theme = jsonStr(content, "theme");
  String kw[3]; int n = jsonArr(content, "keywords", kw, 3);
  h.keywords = "";
  for (int i = 0; i < n; i++) { if (i) h.keywords += ", "; h.keywords += kw[i]; }
  String astro = jsonSection(data, "astro");
  h.moonSign = jsonStr(jsonSection(astro, "moon_sign"), "label");
  h.moonPhase = jsonStr(jsonSection(astro, "moon_phase"), "label");
  Serial.printf("horoscope %s: %s, overall %d\n", h.date.c_str(), h.theme.c_str(), h.overall);
  return h.theme.length() > 0;
}

// Moon phase icon from the computed Sun-Moon elongation (lit side drawn black, like the SVG).
void drawMoonPhase(int cx, int cy, int r) {
  double d = dayNumber(time(nullptr));
  double el = rev(bodyLon(B_MOON, d) - bodyLon(B_SUN, d));   // 0 new, 180 full
  double k = cos(el * DR);                                   // terminator half-width, +1 new .. -1 full
  for (int y = -r; y <= r; y++) {
    int half = sqrt((double)(r * r - y * y));
    int term = k * half;
    for (int x = -half; x <= half; x++) {
      bool lit = el < 180 ? (x > term) : (x < -term);      // waxing: right side lit
      if (lit) display.drawPixel(cx + x, cy + y, GxEPD_BLACK);
    }
  }
  display.drawCircle(cx, cy, r, GxEPD_BLACK); display.drawCircle(cx, cy, r - 1, GxEPD_BLACK);
}

void drawCancerMark(int cx, int cy) {   // water triangle (point down) + cardinal circle, 3 px strokes
  int ax = cx - 35, ay = cy - 26, bx = cx + 35, by = cy - 26, px = cx, py = cy + 35;
  for (int o = -1; o <= 1; o++) {
    display.drawLine(ax, ay + o, bx, by + o, GxEPD_BLACK);
    display.drawLine(bx + o, by, px + o, py, GxEPD_BLACK);
    display.drawLine(px + o, py, ax + o, ay, GxEPD_BLACK);
  }
  for (int r = 7; r <= 9; r++) display.drawCircle(cx, cy + 48, r, GxEPD_BLACK);
}

void drawTodayPage() {
  Horoscope& h = hs;
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    headerBar("Today", true);

    drawCancerMark(80, 82);
    display.setFont(&FreeSans12pt7b);
    centerText("Cancer", 80, 175);
    drawMoonPhase(30, 206, 13);
    display.setFont(&FreeSans9pt7b);
    if (hsOk && h.moonSign.length()) { display.setCursor(52, 203); display.print("Moon in " + h.moonSign); }
    else {   // fall back to the computed Moon sign
      double d = dayNumber(time(nullptr));
      display.setCursor(52, 203); display.print(String("Moon in ") + SIGN_ABBR[(int)(bodyLon(B_MOON, d) / 30)]);
    }
    if (hsOk) { display.setCursor(52, 223); display.print(h.moonPhase); }

    display.drawLine(158, 34, 158, 240, GxEPD_BLACK);
    if (!hsOk) {
      display.setFont(&FreeSans9pt7b);
      display.setCursor(170, 70);
      display.print(cfgAstro.length() ? "Waiting for horoscope..." : "Add a horoscope key in settings");
    } else {
      display.setFont(&FreeSansBold18pt7b);
      display.setCursor(170, 69); display.print(h.theme);
      display.setFont(&FreeSans9pt7b);
      display.setCursor(170, 95); display.print(h.keywords);
      const char* labels[] = {"Overall", "Love", "Career", "Money", "Health"};
      int vals[] = {h.overall, h.love, h.career, h.money, h.health};
      for (int i = 0; i < 5; i++) {
        int y = 124 + 22 * i;
        display.setCursor(170, y + 5); display.print(labels[i]);
        display.drawRect(232, y - 5, 110, 10, GxEPD_BLACK);
        display.fillRect(232, y - 5, constrain(vals[i], 0, 100) * 110 / 100, 10, GxEPD_BLACK);
        String v = String(vals[i]);
        display.setCursor(388 - textWidth(v), y + 5); display.print(v);
      }
    }

    display.fillRect(0, 239, 400, 2, GxEPD_BLACK);
    display.setFont(&FreeSans9pt7b);
    display.setCursor(12, 261); display.print("Lucky");
    if (hsOk) {
      display.setFont(&FreeSans12pt7b);
      display.setCursor(12, 287); display.print(h.luckyColor);
      display.setCursor(130, 287); display.print(h.luckyNumber);
      display.setCursor(200, 287); display.print(h.luckyTime);
    }
  } while (display.nextPage());
  display.powerOff();
}

String todaySignature() {
  return String(hsOk ? 1 : 0) + hs.date + hs.theme + String(hs.overall) + String((int)(dayNumber(time(nullptr)) * 4));   // moon icon: every 6 h
}
