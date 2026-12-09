// Weather page. Data: Open-Meteo (free, no key for non-commercial use), fetched by the display.
// Future: current temp / humidity / pressure from the house weather station; forecast stays on Open-Meteo.

// Placeholder location: Winslow, Bainbridge Island. Set to the house for exact readings.

// ---------- minimal JSON helpers (Open-Meteo replies are small and flat) ----------
String jsonSection(const String& s, const char* name) {        // the {...} object after "name":
  int k = s.indexOf(String("\"") + name + "\":{");
  if (k < 0) return "";
  int a = s.indexOf('{', k), depth = 0;
  for (int i = a; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c == '{') depth++;
    else if (c == '}' && --depth == 0) return s.substring(a, i + 1);
  }
  return "";
}
float jsonNum(const String& sec, const char* key) {
  String pat = String("\"") + key + "\":";
  int k = sec.indexOf(pat);
  if (k < 0) return NAN;
  String v = sec.substring(k + pat.length(), k + pat.length() + 16);
  if (v.startsWith("null")) return NAN;
  return v.toFloat();
}
String jsonStr(const String& sec, const char* key) {
  String pat = String("\"") + key + "\":\"";
  int k = sec.indexOf(pat);
  if (k < 0) return "";
  int a = k + pat.length();
  return sec.substring(a, sec.indexOf('"', a));
}
// Fills out[] from "key":[...]; strings lose their quotes. Returns the count.
int jsonArr(const String& sec, const char* key, String* out, int maxN) {
  String pat = String("\"") + key + "\":[";
  int k = sec.indexOf(pat);
  if (k < 0) return 0;
  int p = k + pat.length(), end = sec.indexOf(']', p), n = 0;
  while (p < end && n < maxN) {
    int c = sec.indexOf(',', p);
    if (c < 0 || c > end) c = end;
    String v = sec.substring(p, c); v.trim(); v.replace("\"", "");
    out[n++] = v;
    p = c + 1;
  }
  return n;
}
float numOrNan(const String& v) { return (v.length() == 0 || v == "null") ? NAN : v.toFloat(); }

// ---------- fetch ----------
bool fetchWeather() {
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + String(HOME_LAT, 4) + "&longitude=" + String(HOME_LON, 4) +
    "&current=temperature_2m,apparent_temperature,relative_humidity_2m,pressure_msl,weather_code,wind_speed_10m,wind_direction_10m"
    "&hourly=temperature_2m,precipitation_probability,pressure_msl,weather_code"
    "&minutely_15=precipitation"
    "&daily=temperature_2m_max,temperature_2m_min,precipitation_sum,weather_code,precipitation_probability_max,wind_speed_10m_max,"
    "wind_gusts_10m_max,wind_direction_10m_dominant,uv_index_max,sunrise,sunset"
    "&timezone=America%2FLos_Angeles&temperature_unit=fahrenheit&precipitation_unit=inch&wind_speed_unit=mph"
    "&forecast_days=10&past_hours=3&forecast_hours=12&forecast_minutely_15=8";   // 10 days: P4 forecast 3-day view + outlook (2026-12-08)
  int code = 0; String body = netGet(url, "", "", 15000, &code);   // runs off the main loop (netGet)
  Serial.printf("GET open-meteo -> %d, %d bytes\n", code, body.length());
  if (body.isEmpty()) return false;
  return parseWeather(body, wx);
}

bool parseWeather(const String& body, WeatherData& w) {
  String cur = jsonSection(body, "current"), hourly = jsonSection(body, "hourly"),
         q15 = jsonSection(body, "minutely_15"), daily = jsonSection(body, "daily");
  if (cur.isEmpty() || hourly.isEmpty()) return false;
  w.source = "open-meteo";
  w.nowTime = jsonStr(cur, "time");
  w.temp = jsonNum(cur, "temperature_2m");
  w.feels = jsonNum(cur, "apparent_temperature");
  w.wind = jsonNum(cur, "wind_speed_10m");
  w.windDir = (int)jsonNum(cur, "wind_direction_10m");
  w.humidity = jsonNum(cur, "relative_humidity_2m");
  w.pressHpa = jsonNum(cur, "pressure_msl");
  w.code = (int)jsonNum(cur, "weather_code");

  // hourly: up to 3 past hours + 12 ahead. Find the current hour by matching "YYYY-MM-DDTHH".
  static String t[24], tc[24], pp[24], pr[24], wc[24];
  int n = jsonArr(hourly, "time", t, 24);
  jsonArr(hourly, "temperature_2m", tc, 24);
  jsonArr(hourly, "precipitation_probability", pp, 24);
  jsonArr(hourly, "pressure_msl", pr, 24);
  jsonArr(hourly, "weather_code", wc, 24);
  String hourNow = w.nowTime.substring(0, 13);
  int idx = 0;
  while (idx < n && t[idx].substring(0, 13) < hourNow) idx++;
  w.pressTrend = (idx >= 3) ? numOrNan(pr[idx]) - numOrNan(pr[idx - 3]) : NAN;
  w.nH = 0;
  for (int i = idx; i < n && w.nH < 12; i++, w.nH++) {
    w.hTime[w.nH] = t[i]; w.hTemp[w.nH] = numOrNan(tc[i]); w.hPop[w.nH] = numOrNan(pp[i]); w.hCode[w.nH] = isnan(numOrNan(wc[i])) ? 3 : (int)numOrNan(wc[i]);
  }

  // 15-minute rain: first slot at or after now
  static String qt[16], qr[16];
  int m = jsonArr(q15, "time", qt, 16);
  jsonArr(q15, "precipitation", qr, 16);
  int j = 0;
  while (j < m && qt[j] < w.nowTime) j++;
  w.nQ = 0;
  for (; j < m && w.nQ < 8; j++, w.nQ++) { w.qTime[w.nQ] = qt[j]; w.qRain[w.nQ] = numOrNan(qr[j]); }

  static String d1[10], d2[10], d3[10], dt[10], dc[10], dp[10], dw[10], dg[10], dd[10], du[10], sr[10], ss[10];
  int nd = jsonArr(daily, "time", dt, 10);
  jsonArr(daily, "temperature_2m_max", d1, 10); jsonArr(daily, "temperature_2m_min", d2, 10);
  jsonArr(daily, "precipitation_sum", d3, 10);
  w.hi = numOrNan(d1[0]); w.lo = numOrNan(d2[0]); w.rainToday = numOrNan(d3[0]);
  jsonArr(daily, "weather_code", dc, 10); jsonArr(daily, "precipitation_probability_max", dp, 10);
  jsonArr(daily, "wind_speed_10m_max", dw, 10); jsonArr(daily, "wind_gusts_10m_max", dg, 10);
  jsonArr(daily, "wind_direction_10m_dominant", dd, 10); jsonArr(daily, "uv_index_max", du, 10);
  jsonArr(daily, "sunrise", sr, 10); jsonArr(daily, "sunset", ss, 10);
  w.nD = nd;
  for (int i = 0; i < nd; i++) {                               // wind arrives in mph; the forecast shows kt first (x 0.869)
    w.dDate[i] = dt[i]; w.dHi[i] = numOrNan(d1[i]); w.dLo[i] = numOrNan(d2[i]); w.dRain[i] = numOrNan(d3[i]);
    w.dCode[i] = isnan(numOrNan(dc[i])) ? 3 : (int)numOrNan(dc[i]); w.dPop[i] = numOrNan(dp[i]);
    w.dWind[i] = numOrNan(dw[i]) * 0.869f; w.dGust[i] = numOrNan(dg[i]) * 0.869f; w.dWdir[i] = (int)numOrNan(dd[i]); w.dUv[i] = numOrNan(du[i]);
    if (i < 3) { w.dRise[i] = shortClock(sr[i]); w.dSet[i] = shortClock(ss[i]); }
  }
  return !isnan(w.temp);
}

// "2026-12-09T07:40" -> "7:40a"
String shortClock(const String& iso) {
  if (iso.length() < 16) return "\xE2\x80\x93";
  int h = iso.substring(11, 13).toInt(), m = iso.substring(14, 16).toInt(); char b[8];
  snprintf(b, sizeof b, "%d:%02d%c", h % 12 ? h % 12 : 12, m, h < 12 ? 'a' : 'p'); return b;
}
// ---------- text helpers ----------
const char* wmoText(int c) {
  if (c == 0) return "CLEAR";
  if (c <= 2) return "PARTLY CLOUDY";
  if (c == 3) return "OVERCAST";
  if (c == 45 || c == 48) return "FOG";
  if (c >= 51 && c <= 57) return "DRIZZLE";
  if (c == 61 || c == 80) return "LIGHT RAIN";
  if (c == 63 || c == 81) return "RAIN";
  if (c == 65 || c == 82) return "HEAVY RAIN";
  if (c == 66 || c == 67) return "FREEZING RAIN";
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return "SNOW";
  if (c >= 95) return "THUNDERSTORM";
  return "";
}
// "2026-11-29T13:00" -> "1P"
String hourLabel(const String& iso) {
  int h = iso.substring(11, 13).toInt();
  int h12 = h % 12; if (h12 == 0) h12 = 12;
  return String(h12) + (h < 12 ? "A" : "P");
}
// Prints text where '*' becomes a small degree ring sized for the current font.
void printDeg(const String& s, int r) {
  for (unsigned i = 0; i < s.length(); i++) {
    if (s.charAt(i) == '*') {
      int x = display.getCursorX(), y = display.getCursorY();
      int top = y - 3 * r - (r * 3);   // ring sits near the cap height
      display.drawCircle(x + r + 1, top + r, r, GxEPD_BLACK);
      if (r > 2) display.drawCircle(x + r + 1, top + r, r - 1, GxEPD_BLACK);
      display.setCursor(x + 2 * r + 4, y);
    } else {
      display.print(s.charAt(i));
    }
  }
}
String rainSummary(const WeatherData& w) {
  if (w.nQ == 0) return "No rain data";
  const float WET = 0.001;
  bool wetNow = w.qRain[0] > WET;
  for (int i = 1; i < w.nQ; i++) {
    bool wet = w.qRain[i] > WET;
    if (wet != wetNow) return String(wetNow ? "Easing by " : "Rain from ") + hm(w.qTime[i]);
  }
  return wetNow ? "Rain next 2 hours" : "Dry next 2 hours";
}

// ---------- icons (monoline, 3 px strokes) ----------
void cloudShape(int x, int y, int inset, uint16_t c) {   // cloud about 70 x 42 px, top-left at x,y
  display.fillCircle(x + 20, y + 28, 14 - inset, c);
  display.fillCircle(x + 40, y + 20, 20 - inset, c);
  display.fillCircle(x + 58, y + 30, 12 - inset, c);
  display.fillRect(x + 20, y + 30 + inset, 38, 12 - 2 * inset, c);
}
void drawCloud(int x, int y) { cloudShape(x, y, 0, GxEPD_BLACK); cloudShape(x, y, 3, GxEPD_WHITE); }
void drawSun(int cx, int cy, int r) {
  display.fillCircle(cx, cy, r, GxEPD_BLACK); display.fillCircle(cx, cy, r - 3, GxEPD_WHITE);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    thickLine(cx + cosf(a) * (r + 5), cy + sinf(a) * (r + 5), cx + cosf(a) * (r + 11), cy + sinf(a) * (r + 11), GxEPD_BLACK);
  }
}
void drawWeatherIcon(int x, int y, int code) {   // icon box about 76 x 64
  if (code == 0) { drawSun(x + 38, y + 30, 16); return; }
  if (code <= 2) { drawSun(x + 52, y + 18, 11); drawCloud(x, y + 14); return; }
  if (code == 45 || code == 48) {
    for (int i = 0; i < 4; i++) display.fillRect(x + 6 + (i % 2) * 8, y + 14 + i * 12, 58, 3, GxEPD_BLACK);
    return;
  }
  drawCloud(x, y);
  if (code == 3) return;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    for (int i = 0; i < 3; i++) { int cx = x + 20 + i * 18, cy = y + 54; display.fillCircle(cx, cy, 3, GxEPD_BLACK); }
    return;
  }
  if (code >= 95) {
    int bx = x + 34, by = y + 44;
    thickLine(bx + 6, by, bx, by + 10, GxEPD_BLACK); thickLine(bx, by + 10, bx + 8, by + 10, GxEPD_BLACK);
    thickLine(bx + 8, by + 10, bx + 2, by + 20, GxEPD_BLACK);
    return;
  }
  for (int i = 0; i < 3; i++) { int rx = x + 20 + i * 15; thickLine(rx + 4, y + 46, rx, y + 56, GxEPD_BLACK); }   // rain
}

// ---------- page ----------
void drawWeatherPage() {
  WeatherData& w = wx;
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    chip(8, 8, "BAINBRIDGE ISLAND", false);
    drawClockChip(wxOk);
    if (w.nowTime.length() == 0 || isnan(w.temp)) {
      display.setFont(&FreeSansBold12pt7b); display.setCursor(20, 150); display.print("Waiting for weather...");
      continue;
    }

    // current: big temperature, high/low, conditions
    display.setFont(&InterBold74);
    display.setCursor(14, 90);
    display.print(String((int)roundf(w.temp)));
    int x = display.getCursorX();
    display.fillCircle(x + 9, 45, 8, GxEPD_BLACK); display.fillCircle(x + 9, 45, 4, GxEPD_WHITE);   // degree ring
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(18, 124);
    printDeg("H " + String((int)roundf(w.hi)) + "*  L " + String((int)roundf(w.lo)) + "*   " + wmoText(w.code), 2);

    // icon + pressure (inHg) with 3-hour trend arrow
    drawWeatherIcon(282, 44, w.code);
    display.setCursor(280, 124);
    display.print(String(w.pressHpa * 0.02953f, 2) + " inHg");
    if (!isnan(w.pressTrend) && fabsf(w.pressTrend) >= 1.0f) {   // >= 1 hPa in 3 h counts as rising/falling
      int ax = display.getCursorX() + 8;
      if (w.pressTrend < 0) { thickLine(ax, 110, ax, 122, GxEPD_BLACK); display.fillTriangle(ax - 4, 118, ax + 5, 118, ax + 1, 124, GxEPD_BLACK); }
      else { thickLine(ax, 112, ax, 124, GxEPD_BLACK); display.fillTriangle(ax - 4, 114, ax + 5, 114, ax + 1, 108, GxEPD_BLACK); }
    }

    // 12-hour chart: temperature line, rain-chance bars under it
    const int X0 = 20, X1 = 380, BASE = 225;
    if (w.nH >= 2) {
      float tmin = 999, tmax = -999;
      for (int i = 0; i < w.nH; i++) if (!isnan(w.hTemp[i])) { tmin = min(tmin, w.hTemp[i]); tmax = max(tmax, w.hTemp[i]); }
      tmin -= 2; tmax += 2;
      float dx = float(X1 - X0) / (w.nH - 1);
      auto ty = [&](float t) { return 150 + (tmax - t) / (tmax - tmin) * 40; };
      display.fillRect(X0 - 10, BASE, X1 - X0 + 20, 2, GxEPD_BLACK);
      for (int i = 0; i < w.nH; i++) {
        float pop = isnan(w.hPop[i]) ? 0 : w.hPop[i];
        int h = pop * 0.3f;
        if (h > 0) display.fillRect(X0 + i * dx - 6, BASE - h, 12, h, GxEPD_BLACK);
      }
      for (int i = 0; i + 1 < w.nH; i++)
        thickLine(X0 + i * dx, ty(w.hTemp[i]), X0 + (i + 1) * dx, ty(w.hTemp[i + 1]), GxEPD_BLACK);
      for (int i = 0; i < w.nH; i += 3) {
        int px = X0 + i * dx, py = ty(w.hTemp[i]);
        display.fillCircle(px, py, 4, GxEPD_BLACK); display.fillCircle(px, py, 2, GxEPD_WHITE);
        display.setFont(&FreeSansBold9pt7b);
        String lab = String((int)roundf(w.hTemp[i])) + "*";
        display.setCursor(px - 9, py - 8); printDeg(lab, 2);
        display.setFont(nullptr); display.setTextSize(1);
        display.setCursor(px - 5, BASE + 5); display.print(hourLabel(w.hTime[i]));
      }
    }

    // bottom panel: rain over the next 2 hours in 15-minute steps
    display.fillRect(0, 243, 400, 2, GxEPD_BLACK);
    display.setFont(nullptr); display.setTextSize(1);
    display.setCursor(12, 250); display.print("RAIN - NEXT 2 HOURS");
    display.setFont(&FreeSansBold12pt7b);
    display.setCursor(12, 276); display.print(rainSummary(w));
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(12, 295);
    if (!isnan(w.rainToday)) display.print(String(w.rainToday, 2) + " in expected today");
    for (int i = 0; i < 8; i++) {
      int cx = 210 + i * 22;
      display.drawRect(cx, 258, 18, 22, GxEPD_BLACK); display.drawRect(cx + 1, 259, 16, 20, GxEPD_BLACK);
      if (i < w.nQ && !isnan(w.qRain[i])) {
        int h = min(1.0f, w.qRain[i] / 0.05f) * 22;   // full cell = 0.05 in per 15 min (steady rain)
        if (h > 0) display.fillRect(cx, 280 - h, 18, h, GxEPD_BLACK);
      }
    }
    display.setFont(nullptr);
    display.setCursor(210, 286); display.print("NOW");
    display.setCursor(296, 286); display.print("+1H");
    display.setCursor(364, 286); display.print("+2H");
  } while (display.nextPage());
  display.powerOff();
}

// What's on the weather page, as text: redraw only when this changes.
String weatherSignature() {
  String s = String(wxOk ? 1 : 0) + wx.nowTime + String((int)roundf(wx.temp)) + String(wx.code) +
             String(wx.pressHpa, 0) + String((int)roundf(wx.hi)) + String((int)roundf(wx.lo));
  for (int i = 0; i < wx.nH; i++) s += String((int)roundf(wx.hTemp[i])) + String((int)wx.hPop[i]);
  for (int i = 0; i < wx.nQ; i++) s += String(wx.qRain[i], 2);
  return s;
}
