// Tides (NOAA CO-OPS predictions, Eagle Harbor station 9445882: high/low only), plus on-device sunrise/sunset and moon phase.
// The tide curve between the highs and lows is a half-cosine, which is how tide tables are usually interpolated.

bool fetchTides() {
  if (!timeOk()) return false;
  struct tm lt; time_t yst = time(nullptr) - 86400L; localtime_r(&yst, &lt);
  char bd[12]; snprintf(bd, sizeof bd, "%04d%02d%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
  String url = String("https://api.tidesandcurrents.noaa.gov/api/prod/datagetter?product=predictions&application=household_display"
                      "&datum=MLLW&station=" TIDE_STATION "&time_zone=lst_ldt&interval=hilo&units=english&format=json&range=72&begin_date=") + bd;
  int code = 0; String body = netGet(url, "", "", 15000, &code);   // runs off the main loop (netGet)
  Serial.printf("GET noaa tides -> %d, %d bytes\n", code, body.length());
  if (body.isEmpty()) return false;
  int n = 0, p = 0;
  while (n < 16) {
    int a = body.indexOf("\"t\":\"", p); if (a < 0) break;
    String t = body.substring(a + 5, a + 21);                  // "2026-11-30 06:45"
    int v = body.indexOf("\"v\":\"", a), ty = body.indexOf("\"type\":\"", a);
    if (v < 0 || ty < 0) break;
    tides[n].t = (time_t)(daysFromCivil(t.substring(0, 4).toInt(), t.substring(5, 7).toInt(), t.substring(8, 10).toInt()) * 86400L +
                          t.substring(11, 13).toInt() * 3600L + t.substring(14, 16).toInt() * 60L);
    tides[n].v = body.substring(v + 5, body.indexOf('"', v + 5)).toFloat();
    tides[n].type = body.charAt(ty + 8);
    n++; p = ty + 9;
  }
  nTides = n;
  Serial.printf("tides: %d high/low events\n", n);
  return n >= 2;
}

// Height at local wall-clock time t (seconds), half-cosine between neighbouring highs and lows.
float tideAt(long t) {
  if (nTides < 2) return 0;
  int i = 0;
  while (i + 2 < nTides && (long)tides[i + 1].t <= t) i++;
  long t0 = tides[i].t, t1 = tides[i + 1].t;
  float f = t1 > t0 ? constrain((float)(t - t0) / (t1 - t0), 0.0f, 1.0f) : 0;
  return tides[i].v + (tides[i + 1].v - tides[i].v) * (1 - cosf(PI * f)) / 2;
}

// Sunrise/sunset in local minutes after midnight (Almanac-for-Computers method, about +-2 min).
double sunEvent(int doy, double lat, double lon, double tz, bool rise) {
  double lh = lon / 15.0, t = doy + ((rise ? 6 : 18) - lh) / 24.0;
  double M = 0.9856 * t - 3.289;
  double L = fmod(M + 1.916 * sin(M * DR) + 0.020 * sin(2 * M * DR) + 282.634 + 720, 360.0);
  double RA = fmod(atan(0.91764 * tan(L * DR)) / DR + 360, 360.0);
  RA += floor(L / 90) * 90 - floor(RA / 90) * 90; RA /= 15;
  double sd = 0.39782 * sin(L * DR), cd = cos(asin(sd));
  double ch = (cos(90.833 * DR) - sd * sin(lat * DR)) / (cd * cos(lat * DR));
  if (ch > 1 || ch < -1) return -1;
  double H = (rise ? 360 - acos(ch) / DR : acos(ch) / DR) / 15.0;
  double T = H + RA - 0.06571 * t - 6.622;
  double UT = fmod(T - lh + 48, 24.0);
  return fmod(UT + tz + 24, 24.0) * 60;
}
void sunTimes(const struct tm& lt, int& riseMin, int& setMin) {
  time_t now = time(nullptr); struct tm g; gmtime_r(&now, &g);
  double tz = (localWall(now) - (daysFromCivil(g.tm_year + 1900, g.tm_mon + 1, g.tm_mday) * 86400L + g.tm_hour * 3600L + g.tm_min * 60L + g.tm_sec)) / 3600.0;
  double r = sunEvent(lt.tm_yday + 1, HOME_LAT, HOME_LON, tz, true), s = sunEvent(lt.tm_yday + 1, HOME_LAT, HOME_LON, tz, false);
  riseMin = r < 0 ? 420 : (int)roundf(r); setMin = s < 0 ? 1020 : (int)roundf(s);
}

const char* moonPhaseName(double el) {   // el = Sun-Moon elongation, 0 new .. 180 full
  if (el < 11.25 || el >= 348.75) return "NEW MOON";
  if (el < 78.75) return "WAXING CRESCENT";
  if (el < 101.25) return "FIRST QUARTER";
  if (el < 168.75) return "WAXING GIBBOUS";
  if (el < 191.25) return "FULL MOON";
  if (el < 258.75) return "WANING GIBBOUS";
  if (el < 281.25) return "LAST QUARTER";
  return "WANING CRESCENT";
}
