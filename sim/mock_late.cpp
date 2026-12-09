// Mockups: scheduled vs expected ferry times (sim only, not firmware)
#include "_sketch.cpp"
unsigned long sim_millis=0; int sim_keys[16]; SerialT Serial; time_t sim_now; ESPT ESP; SPIc SPI; WiFiT WiFi;
int sim_full_refreshes=0, sim_partial_refreshes=0;

struct MSail { const char* sched; const char* exp; int late; bool pred; int cars; };
// Seattle: Tacoma inbound 12 late -> 6:05 predicted 6:17; knock-on +8; then on time
MSail mSea[3] = {{"6:05","6:17",12,true,42},{"6:55","7:03",8,false,118},{"7:40","7:40",0,false,-1}};
MSail mBbi[3] = {{"6:25","6:25",0,false,60},{"7:15","7:15",0,false,69},{"8:05","8:05",0,false,78}};
int variant = 1; bool ghost = false;

static void dotPoly(const Rot& r, const float (*p)[2], int n, uint16_t col) {   // 1 px dots every 2 px round the outline
  for (int i = 0; i < n; i++) {
    float a, b, c, d; r.p(p[i][0], p[i][1], a, b); r.p(p[(i + 1) % n][0], p[(i + 1) % n][1], c, d);
    float L = hypotf(c - a, d - b); for (float t = 0; t < L; t += 2) display.drawPixel(lroundf(a + (c - a) * t / L), lroundf(b + (d - b) * t / L), col);
  }
}
static void ghostBoat(float cx, float cy, float ang, uint16_t fg) {
  Rot r{cx, cy, cosf(ang), sinf(ang)};
  static const float HULL[9][2] = {{14, 0}, {9, -3.8f}, {3, -5}, {-10, -5}, {-11.5f, -3.8f}, {-11.5f, 3.8f}, {-10, 5}, {3, 5}, {9, 3.8f}};
  dotPoly(r, HULL, 9, fg);
}
static String lateStr(int m) { return String("+") + m; }

static void bar() {
  display.fillRect(0, 221, 400, 79, WHT);
  hline(12, 388, 222); vline(200, 228, 292);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 212 : 12; MSail* sl = c ? mBbi : mSea;
    tx(x0, 229, c ? "BAINBRIDGE" : "SEATTLE", F_LAB, 'l', 1);
    int dm = c ? 43 : (sl[0].late ? 35 : 23);
    tx(x0 + 176, 229, String("IN ") + dm + " MIN", F_LAB, 'r', 1);
    // next sailing
    int x = x0 - 1;
    String big = sl[0].exp;
    int w = tx(x, 239, big, F_T30);
    if (sl[0].late) {
      if (variant == 1) {                       // struck scheduled time beside
        int sw = tx(x + w + 5, 244, sl[0].sched, F_T11);
        display.drawFastHLine(x + w + 5, 244 + 7, sw, BLK);
        if (sl[0].pred) tx(x + w + 5, 258, "EST", F_LAB, 'l', 1);
      } else if (variant == 2) {                // inverted delay chip
        String s = lateStr(sl[0].late); int cw = tw(F_LAB, s, 1) + 8;
        display.fillRoundRect(x + w + 5, 251, cw, 15, 2, BLK);
        tx(x + w + 9, 253, s, F_LAB, 'l', 1, WHT);
      } else {                                  // two small lines: SCHED / time
        tx(x + w + 5, 244, "SCHED", F_LAB, 'l', 0);
        tx(x + w + 5, 256, sl[0].sched, F_T11);
      }
    }
    carIcon(x + 1, 279, BLK);
    tx(x + 16, 276, sl[0].cars < 0 ? String("-") : String(sl[0].cars), F_T11);
    // two more: expected time, small +N under it when late
    for (int i = 1; i < 3; i++) {
      int xi = x0 + 98 + (i - 1) * 46;
      tx(xi, 242, sl[i].exp, F_T17);
      if (sl[i].late) {
        if (variant == 2) { String s = lateStr(sl[i].late); int cw = tw(F_LAB, s, 1) + 6; display.fillRoundRect(xi, 263, cw, 13, 2, BLK); tx(xi + 3, 264, s, F_LAB, 'l', 1, WHT); }
        else tx(xi, 263, lateStr(sl[i].late), F_LAB, 'l', 1);
      }
      carIcon(xi + 1, 279, BLK);
      tx(xi + 16, 276, sl[i].cars < 0 ? String("-") : String(sl[i].cars), F_T11);
    }
  }
}

static void mpage() {
  drawFerryB();
  bool dark = cfgDark; uint16_t fg = dark ? WHT : BLK;
  if (ghost) {
    // Tacoma (boats[1]) heading east to Seattle, 12 min late: ghost where the schedule says it should be
    float gx = projX(-122.4250f), gy = projY(47.6050f) + FB_DY, sx, sy, a;
    snapToRoute(gx, gy, 100, sx, sy, a);
    ghostBoat(sx, sy, a, fg);
    float bx = projX(boats[1].lon), by = projY(boats[1].lat) + FB_DY, rx, ry, ra; snapToRoute(bx, by, 100, rx, ry, ra);
    tx(lroundf(rx), lroundf(ry) + 12, "ARR 6:02  +12", F_LAB, 'm', 1, fg);
    tx(lroundf(sx), lroundf(sy) - 21, "SCHED", F_LAB, 'm', 1, fg);
  }
  bar();
}
static void shot(const char* name) {
  display.setFullWindow(); display.firstPage();
  do { display.fillScreen(WHT); display.setTextColor(BLK); mpage(); } while (display.nextPage());
  display.save((String("out/") + name + ".pbm").c_str());
}
int main() {
  setenv("TZ", TZ_PACIFIC, 1); tzset();
  struct tm t = {}; t.tm_year = 126; t.tm_mon = 11; t.tm_mday = 3; t.tm_hour = 17; t.tm_min = 42; sim_now = mktime(&t);
  for (int i = 0; i < 64; i++) sim_keys[i] = 1;
  loadSettings(); loadConfig();
  boats[0] = {"Chimacum", 47.6060f, -122.3850f, 290, false}; boats[1] = {"Tacoma", 47.6110f, -122.4650f, 100, false}; nBoats = 2;
  dataOk = true;
  cfgDark = 1;
  variant = 1; shot("late_v1");
  variant = 2; shot("late_v2");
  variant = 3; shot("late_v3");
  variant = 1; ghost = true; shot("late_pick");
  cfgDark = 0; shot("late_pick_light");
  printf("ok\n");
}
