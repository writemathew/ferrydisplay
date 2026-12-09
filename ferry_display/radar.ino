// Kitsap rain & cloud page. Outline map (kitsap_map.h) with Open-Meteo model values:
// rain = solid black, cloud = diagonal hatching, water = dashed horizontal lines (Mat, 2026-11-29).
// This is a forecast model on a 12 x 9 grid, not true radar. OK steps through now / +1 / +2 / +3 h.

const float R_LAT0 = 48.00, R_LAT1 = 47.22, R_LON0 = -123.36, R_LON1 = -121.86;   // map edges
const float RAIN_MIN = 0.01;    // in/h: at or above = black
const float CLOUD_MIN = 60;     // %: at or above = hatching

float rProjX(float lon) { return (lon - R_LON0) * 266.67f; }
float rProjY(float lat) { return (R_LAT0 - lat) * 384.6f; }

// ---------- fetch: one Open-Meteo request for all 108 grid points ----------
bool fetchRadar() { return fetchRadarBox(R_LAT0, R_LAT1, R_LON0, R_LON1, rd); }
bool fetchRadarBox(float lat0, float lat1, float lon0, float lon1, RadarData& out) {
  String lats, lons;
  for (int j = 0; j < RGY; j++)
    for (int i = 0; i < RGX; i++) {
      if (lats.length()) { lats += ","; lons += ","; }
      lats += String(lat0 + (lat1 - lat0) * j / (RGY - 1), 3);
      lons += String(lon0 + (lon1 - lon0) * i / (RGX - 1), 3);
    }
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + lats + "&longitude=" + lons +
               "&hourly=precipitation,cloud_cover,wind_speed_10m,wind_direction_10m,temperature_2m&forecast_hours=4&timezone=America%2FLos_Angeles&precipitation_unit=inch&wind_speed_unit=kn&temperature_unit=fahrenheit";
  int code = 0; String body = netGet(url, "", "", 20000, &code);   // runs off the main loop (netGet)
  Serial.printf("GET open-meteo grid -> %d, %d bytes\n", code, body.length());
  if (body.isEmpty()) return false;
  return parseRadar(body, out);
}

// The reply is a JSON list with one object per point, in the order the coordinates were sent.
bool parseRadar(const String& body, RadarData& r) {
  int pos = 0, n = 0;
  String tm[4], pr[4], cc[4], ws[4], wd[4], te[4];
  while (n < RGX * RGY) {
    int k = body.indexOf("\"hourly\":{", pos);
    if (k < 0) break;
    int a = body.indexOf('{', k), depth = 0, e = -1;
    for (int i = a; i < (int)body.length(); i++) {
      char c = body.charAt(i);
      if (c == '{') depth++;
      else if (c == '}' && --depth == 0) { e = i; break; }
    }
    if (e < 0) break;
    String sec = body.substring(a, e + 1);
    int nh = jsonArr(sec, "precipitation", pr, 4);
    jsonArr(sec, "cloud_cover", cc, 4);
    int nw = jsonArr(sec, "wind_speed_10m", ws, 4); jsonArr(sec, "wind_direction_10m", wd, 4);
    int nt = jsonArr(sec, "temperature_2m", te, 4);
    if (n == 0) { r.nHours = jsonArr(sec, "time", tm, 4); for (int h = 0; h < 4; h++) r.hourTime[h] = tm[h]; }
    int j = n / RGX, i = n % RGX;
    for (int h = 0; h < 4; h++) {
      float p = h < nh ? numOrNan(pr[h]) : NAN, c = h < nh ? numOrNan(cc[h]) : NAN;
      r.rain[h][j][i] = isnan(p) ? 0 : p;
      r.cloud[h][j][i] = isnan(c) ? 0 : c;
      float w = h < nw ? numOrNan(ws[h]) : NAN, d = h < nw ? numOrNan(wd[h]) : NAN;
      r.wind[h][j][i] = isnan(w) ? -1 : w; r.wdir[h][j][i] = isnan(d) ? 0 : d;
      float tt = h < nt ? numOrNan(te[h]) : NAN; r.temp[h][j][i] = isnan(tt) ? 45 : tt;
    }
    n++;
    pos = e + 1;
  }
  Serial.printf("radar grid points parsed: %d\n", n);
  return n == RGX * RGY && r.nHours > 0;
}

// Bilinear sample of a grid at panel pixel (px 0..399, py 0..299).
float gridAt(const float g[RGY][RGX], float px, float py) {
  float gx = px * (RGX - 1) / 399.0f, gy = py * (RGY - 1) / 299.0f;
  int x0 = min((int)gx, RGX - 2), y0 = min((int)gy, RGY - 2);
  float fx = gx - x0, fy = gy - y0;
  return g[y0][x0] * (1 - fx) * (1 - fy) + g[y0][x0 + 1] * fx * (1 - fy) +
         g[y0 + 1][x0] * (1 - fx) * fy + g[y0 + 1][x0 + 1] * fx * fy;
}

inline bool bitAt(const uint8_t* m, int x, int y) { return pgm_read_byte(&m[y * 50 + (x >> 3)]) & (0x80 >> (x & 7)); }

// One line about rain at home over the next hours.
String radarSummary(const RadarData& r) {
  float hx = rProjX(HOME_LON), hy = rProjY(HOME_LAT);
  int nh = min(r.nHours, 4);
  bool wet[4];
  for (int h = 0; h < nh; h++) wet[h] = gridAt(r.rain[h], hx, hy) >= RAIN_MIN;
  if (nh == 0) return "No data";
  if (wet[0]) {
    for (int h = 1; h < nh; h++) if (!wet[h]) return "Rain here, easing by " + hm(r.hourTime[h]);
    return "Rain here next 3 hours";
  }
  for (int h = 1; h < nh; h++) if (wet[h]) return "Rain here by " + hm(r.hourTime[h]);
  bool anyRain = false, cloudy = gridAt(r.cloud[0], hx, hy) >= CLOUD_MIN;
  for (int h = 0; h < nh && !anyRain; h++)
    for (int j = 0; j < RGY && !anyRain; j++)
      for (int i = 0; i < RGX; i++) if (r.rain[h][j][i] >= RAIN_MIN) { anyRain = true; break; }
  if (anyRain) return "Rain nearby, not here";
  return cloudy ? "Cloudy, no rain" : "Clear, no rain";
}

void townLabel(float lat, float lon, const char* name, bool right) {
  int x = rProjX(lon), y = rProjY(lat);
  display.fillCircle(x, y, 5, GxEPD_WHITE); display.fillCircle(x, y, 3, GxEPD_BLACK);
  int w = strlen(name) * 6 + 4;
  int lx = right ? x + 6 : x - 6 - w;
  display.fillRect(lx, y - 5, w, 11, GxEPD_WHITE);
  display.setFont(nullptr); display.setTextSize(1);
  display.setCursor(lx + 2, y - 3); display.print(name);
}

void drawHome(float lat, float lon) {
  int x = rProjX(lon), y = rProjY(lat);
  display.fillTriangle(x - 13, y + 1, x, y - 13, x + 13, y + 1, GxEPD_WHITE);
  display.fillRect(x - 10, y, 21, 14, GxEPD_WHITE);
  display.fillTriangle(x - 10, y, x, y - 9, x + 10, y, GxEPD_BLACK);
  display.fillRect(x - 8, y, 17, 11, GxEPD_BLACK);
  display.fillRect(x - 2, y + 4, 5, 7, GxEPD_WHITE);   // door
}

void drawRadarPage() {
  RadarData& r = rd;
  int h = min(radarHour, max(0, r.nHours - 1));
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    for (int y = 0; y < 244; y++)
      for (int x = 0; x < 400; x++) {
        bool land = bitAt(KITSAP_LAND, x, y), coast = bitAt(KITSAP_COAST, x, y);
        bool rain = rdOk && gridAt(r.rain[h], x, y) >= RAIN_MIN;
        bool cloud = rdOk && gridAt(r.cloud[h], x, y) >= CLOUD_MIN;
        bool blk;
        if (coast) blk = !rain;                                    // outline stays visible through rain
        else if (rain) blk = true;
        else if (cloud) blk = ((x + y) % 5 == 0);                  // hatching replaces the water texture
        else blk = !land && (y % 4 == 0) && (((x + ((y / 4) % 2) * 3) % 6) < 3);   // dashed water
        if (blk) display.drawPixel(x, y, GxEPD_BLACK);
      }

    townLabel(47.797, -122.497, "KINGSTON", true);
    townLabel(47.736, -122.646, "POULSBO", false);
    townLabel(47.567, -122.633, "BREMERTON", false);
    townLabel(47.606, -122.335, "SEATTLE", true);
    drawHome(HOME_LAT, HOME_LON);

    display.setTextColor(GxEPD_BLACK);
    chip(8, 8, "KITSAP - RAIN & CLOUD", false);
    drawClockChip(rdOk);

    // bottom panel: legend, summary, hour steps
    display.fillRect(0, 244, 400, 56, GxEPD_WHITE);
    display.fillRect(0, 243, 400, 2, GxEPD_BLACK);
    display.fillRect(12, 250, 9, 9, GxEPD_BLACK);
    display.setFont(nullptr); display.setTextSize(1);
    display.setCursor(25, 251); display.print("RAIN");
    display.drawRect(55, 250, 9, 9, GxEPD_BLACK);
    for (int k = 0; k < 9; k++) display.drawPixel(55 + k, 258 - k, GxEPD_BLACK);
    display.drawLine(55, 254, 59, 250, GxEPD_BLACK); display.drawLine(59, 258, 63, 254, GxEPD_BLACK);
    display.setCursor(68, 251); display.print("CLOUD");
    display.setFont(&FreeSansBold12pt7b);
    display.setCursor(12, 292);
    display.print(rdOk ? radarSummary(r) : String("Waiting for data..."));

    const char* steps[] = {"NOW", "+1H", "+2H", "+3H"};
    for (int k = 0; k < 4; k++) {
      int bx = 252 + k * 36, by = 251;
      if (k == h) display.fillRect(bx, by, 32, 18, GxEPD_BLACK);
      else { display.drawRect(bx, by, 32, 18, GxEPD_BLACK); display.drawRect(bx + 1, by + 1, 30, 16, GxEPD_BLACK); }
      display.setFont(nullptr);
      display.setTextColor(k == h ? GxEPD_WHITE : GxEPD_BLACK);
      display.setCursor(bx + 16 - strlen(steps[k]) * 3, by + 6); display.print(steps[k]);
    }
    display.setTextColor(GxEPD_BLACK);
  } while (display.nextPage());
  display.powerOff();
}

String radarSignature() {
  String s = String(rdOk ? 1 : 0) + String(radarHour) + rd.hourTime[0];
  if (rdOk) {
    s += radarSummary(rd);
    for (int h = 0; h < rd.nHours && h < 4; h++)       // coarse fingerprint of the fields
      for (int j = 0; j < RGY; j += 2)
        for (int i = 0; i < RGX; i += 2)
          s += char('a' + (rd.rain[h][j][i] >= RAIN_MIN) + 2 * (rd.cloud[h][j][i] >= CLOUD_MIN));
  }
#if BOARD_NATIVE
  s += String(rainZoom) + String(rainLayer) + String(rd2Ok ? 1 : 0) + rd2.hourTime[0];   // zoomed-out map and its grid
#endif
  return s;
}

#if BOARD_NATIVE
// ---------- extra colour layers (Mat, 2026-12-08): air quality and water temperature, hourly is plenty ----------
// Air: Open-Meteo air-quality API, current us_aqi (global CAMS model, about 45 km cells, so the map is broad strokes).
// Water: Open-Meteo marine API, current sea_surface_temperature in C (about 8 km cells; land points use the nearest
// sea cell). Both take the same 12 x 9 grid of points as the rain map.
static bool fetchCurrentGrid(const char* base, const char* var, float lat0, float lat1, float lon0, float lon1, float out[RGY][RGX], bool cToF) {
  String lats, lons;
  for (int j = 0; j < RGY; j++) for (int i = 0; i < RGX; i++) {
    if (lats.length()) { lats += ","; lons += ","; }
    lats += String(lat0 + (lat1 - lat0) * j / (RGY - 1), 3); lons += String(lon0 + (lon1 - lon0) * i / (RGX - 1), 3);
  }
  String url = String(base) + "?latitude=" + lats + "&longitude=" + lons + "&current=" + var + "&timezone=America%2FLos_Angeles";
  int code = 0; String body = netGet(url, "", "", 20000, &code);
  Serial.printf("GET %s grid -> %d, %d bytes\n", var, code, body.length());
  if (body.isEmpty()) return false;
  int pos = 0, n = 0; float last = NAN;
  while (n < RGX * RGY) {
    int k = body.indexOf("\"current\":{", pos); if (k < 0) break;
    int e = body.indexOf('}', k); if (e < 0) break;
    float v = jsonNum(body.substring(k + 10, e + 1), var);
    if (!isnan(v) && cToF) v = v * 9 / 5 + 32;
    if (isnan(v)) v = last;                                     // gaps take the previous point's value
    out[n / RGX][n % RGX] = isnan(v) ? 0 : v; if (!isnan(v)) last = v;
    n++; pos = e + 1;
  }
  return n == RGX * RGY;
}
uint32_t extrasMs = 0;
bool fetchLayerExtras() {                                       // every hour: water grids (both zooms) + air quality at home
  if (extrasMs && millis() - extrasMs < 3600000UL) return true;
  const char* MA = "https://marine-api.open-meteo.com/v1/marine";
  bool b = fetchCurrentGrid(MA, "sea_surface_temperature", R_LAT0, R_LAT1, R_LON0, R_LON1, rd.sst, true);
  bool d = fetchCurrentGrid(MA, "sea_surface_temperature", R2_LAT0, R2_LAT1, R2_LON0, R2_LON1, rd2.sst, true);
  bool a = fetchHomeAqi();                                      // AIR left the map for the forecast page (Mat, 2026-12-08)
  extrasOk = b; if (a && b && d) extrasMs = millis();
  return b;
}
// Air quality at home: now, and each day's highest hourly US AQI for 3 days (forecast page).
bool fetchHomeAqi() {
  String url = String("https://air-quality-api.open-meteo.com/v1/air-quality?latitude=") + String(HOME_LAT, 4) + "&longitude=" + String(HOME_LON, 4) +
               "&current=us_aqi&hourly=us_aqi&forecast_days=3&timezone=America%2FLos_Angeles";
  int code = 0; String body = netGet(url, "", "", 15000, &code);
  Serial.printf("GET air quality -> %d, %d bytes\n", code, body.length());
  if (body.isEmpty()) return false;
  String cur = jsonSection(body, "current"), hourly = jsonSection(body, "hourly");
  wx.aqiNow = jsonNum(cur, "us_aqi");
  static String t[72], v[72]; int n = jsonArr(hourly, "time", t, 72); jsonArr(hourly, "us_aqi", v, 72);
  for (int d = 0; d < 3; d++) wx.dAqi[d] = NAN;
  if (n == 0) return !isnan(wx.aqiNow);
  for (int i = 0; i < n; i++) {                                // hourly from local midnight today: 24 per day
    float x = numOrNan(v[i]); if (isnan(x)) continue;
    int d = min(2, i / 24);
    if (isnan(wx.dAqi[d]) || x > wx.dAqi[d]) wx.dAqi[d] = x;
  }
  return true;
}
#endif
