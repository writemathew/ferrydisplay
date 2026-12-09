// Mockups: arrival time on the ferry page (sim only)
#include "_sketch.cpp"
unsigned long sim_millis=0; int sim_keys[16]; SerialT Serial; time_t sim_now; ESPT ESP; SPIc SPI; WiFiT WiFi;
int sim_full_refreshes=0, sim_partial_refreshes=0;
struct MS { int dep, arr, cars; };   // minutes after midnight
MS toSea[3] = {{18*60+25, 19*60+0, 60},{19*60+15,19*60+50,69},{20*60+5,20*60+40,78}};   // leave Bainbridge
MS toBbi[3] = {{18*60+5, 18*60+40, 42},{18*60+55,19*60+30,118},{19*60+40,20*60+15,-1}}; // leave Seattle
const int NOW = 17*60+42; int variant = 1;
static String clk(int m) { int h = (m / 60) % 12; if (!h) h = 12; char b[8]; snprintf(b, 8, "%d:%02d", h, m % 60); return b; }
static String mins(int d) { return String(d) + " MIN"; }
static void arrow(int x, int y) { display.drawFastHLine(x, y, 7, BLK); display.drawLine(x + 4, y - 3, x + 7, y, BLK); display.drawLine(x + 4, y + 3, x + 7, y, BLK); }
static void bar2() {
  display.fillRect(0, 221, 400, 79, WHT); hline(12, 388, 222); vline(200, 228, 292);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 212 : 12; MS* sl = c ? toBbi : toSea; bool arrv = variant == 5;
    tx(x0, 229, arrv ? (c ? "ARRIVE BAINBRIDGE" : "ARRIVE SEATTLE") : (c ? "TO BAINBRIDGE" : "TO SEATTLE"), F_LAB, 'l', 1);
    if (!arrv) tx(x0 + 176, 229, String("IN ") + (sl[0].dep - NOW) + " MIN", F_LAB, 'r', 1);
    int x = x0 - 1;
    int w = tx(x, 239, clk(arrv ? sl[0].arr : sl[0].dep), F_T30);
    int n = 3;
    if (variant == 3) { arrow(x + w + 6, 257); tx(x + w + 17, 247, clk(sl[0].arr), F_T17); n = 2; }
    carIcon(x + 1, 279, BLK); tx(x + 16, 276, String(sl[0].cars), F_T11);
    for (int i = 1; i < n; i++) {
      int xi = variant == 3 ? x0 + 140 : x0 + 78 + (i - 1) * 52;
      tx(xi, 247, clk(arrv ? sl[i].arr : sl[i].dep), F_T17);
      carIcon(xi + 1, 279, BLK); tx(xi + 16, 276, sl[i].cars < 0 ? String("-") : String(sl[i].cars), F_T11);
    }
  }
}
static void bar() {
  display.fillRect(0, 221, 400, 79, WHT); hline(12, 388, 222); vline(200, 228, 292);
  for (int c = 0; c < 2; c++) {
    int x0 = c ? 212 : 12; MS* sl = c ? toBbi : toSea;
    tx(x0, 229, c ? "TO BAINBRIDGE" : "TO SEATTLE", F_LAB, 'l', 1);
    tx(x0 + 176, 229, String("IN ") + (sl[0].dep - NOW) + " MIN", F_LAB, 'r', 1);
    int x = x0 - 1, w = tx(x, 239, clk(sl[0].dep), F_T30);
    if (variant == 1) { tx(x + w + 6, 244, "ARR", F_LAB, 'l', 1); tx(x + w + 6, 256, clk(sl[0].arr), F_T11); }
    else              { tx(x + w + 6, 244, "ARR IN", F_LAB, 'l', 1); tx(x + w + 6, 256, mins(sl[0].arr - NOW), F_T11); }
    carIcon(x + 1, 279, BLK); tx(x + 16, 276, String(sl[0].cars), F_T11);
    for (int i = 1; i < 3; i++) {
      int xi = x0 + (variant == 1 ? 98 : 110) + (i - 1) * (variant == 1 ? 42 : 38);
      if (variant == 1) tx(xi, 242, clk(sl[i].dep), F_T17); else tx(xi, 246, clk(sl[i].dep), F_T14);
      if (variant == 1) { arrow(xi + 1, 268); tx(xi + 11, 263, clk(sl[i].arr), F_LAB, 'l', 0); }
      carIcon(xi + 1, 279, BLK); tx(xi + 16, 276, sl[i].cars < 0 ? String("-") : String(sl[i].cars), F_T11);
    }
  }
}
static void mpage() {
  drawFerryB();
  uint16_t fg = cfgDark ? WHT : BLK;
  float bx = projX(boats[1].lon), by = projY(boats[1].lat) + FB_DY, rx, ry, ra; snapToRoute(bx, by, 100, rx, ry, ra);
  if (variant <= 2) tx(lroundf(rx), lroundf(ry) + 12, variant == 1 ? "ARR 6:02" : "ARR IN 20 MIN", F_LAB, 'm', 1, fg);
  if (variant >= 6) {   // only the delayed boat (Tacoma, 7 min late) gets a tag
    int lx = lroundf(rx), ly = lroundf(ry);
    if (variant == 6) tx(lx, ly + 12, "ARR 6:09", F_LAB, 'm', 1, fg);
    if (variant == 7) tx(lx, ly - 22, "DELAY +7 MIN", F_LAB, 'm', 1, fg);
    if (variant == 8) { tx(lx, ly - 22, "+7 MIN", F_LAB, 'm', 1, fg); tx(lx, ly + 12, "ARR 6:09", F_LAB, 'm', 1, fg); }
  }
  if (variant >= 3) bar2(); else bar();
}
static void shot(const char* n) { display.setFullWindow(); display.firstPage(); do { display.fillScreen(WHT); display.setTextColor(BLK); mpage(); } while (display.nextPage()); display.save((String("out/") + n + ".pbm").c_str()); }
int main() {
  setenv("TZ", TZ_PACIFIC, 1); tzset(); struct tm t = {}; t.tm_year = 126; t.tm_mon = 11; t.tm_mday = 3; t.tm_hour = 17; t.tm_min = 42; sim_now = mktime(&t);
  for (int i = 0; i < 64; i++) sim_keys[i] = 1; loadSettings(); loadConfig();
  boats[0] = {"Chimacum", 47.6060f, -122.3850f, 290, false}; boats[1] = {"Tacoma", 47.6110f, -122.4650f, 100, false}; nBoats = 2; dataOk = true; cfgDark = 1;
  variant = 1; shot("arr_time"); variant = 2; shot("arr_min"); variant = 3; shot("arr_pair"); variant = 4; shot("arr_dep"); variant = 5; shot("arr_arr"); variant = 6; shot("dl_arr"); variant = 7; shot("dl_delay"); variant = 8; shot("dl_both"); cfgDark = 0; shot("dl_both_light"); cfgDark = 1; printf("ok\n");
}
