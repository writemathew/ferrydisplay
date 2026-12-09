// Ferry page extras for the 400x300 black-and-white boards (CrowPanel e-paper, Waveshare RLCD), Mat 2026-12-09:
// route views for every WSF route, boat names on the maps, and boat cards. Legibility first, style second.
// OK = next route, EXIT (RLCD: hold BOOT) = boat cards, one boat per press, then closed.
#if !BOARD_NATIVE
#include "vessels.h"

// ---------- 1-bit map from the shared route maps (coverage >= 8 = land) ----------
struct EV { const WsfView* v; int y0; float x(float lon) const { return (lon - v->lon0) * v->kx; } float y(float lat) const { return y0 + (v->lat1 - lat) * v->ky; } };
void drawEMap(const WsfView& v, int y0, uint16_t landCol, uint16_t waterCol) {
  display.fillRect(0, y0, v.w, v.h, waterCol);
  uint32_t px = 0, total = (uint32_t)v.w * v.h;
  for (uint32_t i = 0; i + 1 < v.len && px < total; i += 2) {
    int val = v.rle[i] >> 4, n = ((v.rle[i] & 15) << 8) | v.rle[i + 1];
    if (val >= 8) {
      uint32_t a = px, b = min(total, px + n);
      while (a < b) { int yy = a / v.w, xx = a % v.w, run = min((uint32_t)(v.w - xx), b - a); display.drawFastHLine(xx, y0 + yy, run, landCol); a += run; }
    }
    px += n;
  }
}
static const WsfTerm* termByIdE(int id) { for (int i = 0; i < WSF_NTERMS; i++) if (WSF_TERMS[i].id == id) return &WSF_TERMS[i]; return nullptr; }
static int vesselIdxE(const String& name) { for (int i = 0; i < NVESSELS; i++) if (strcasecmp(name.c_str(), VESSELS[i].name) == 0) return i; return -1; }

// ---------- a route view ----------
void drawRouteE(int r) {
  const WsfRoute& R = WSF_ROUTES[r];
  if (R.eview < 0) return;
  const WsfView& v = WSF_VIEWS[R.eview]; EV m{&v, 22};
  bool dark = cfgDark; uint16_t fg = dark ? WHT : BLK, bg = dark ? BLK : WHT;
  nEBox = 0;
  drawEMap(v, 22, dark ? WHT : BLK, dark ? BLK : WHT);
  display.fillRect(0, 0, 400, 22, WHT);
  hdrA(toLat1(R.title), nowStr());
  // route: dotted, in the water colour's opposite
  for (int l = 0; l < R.nLeg; l++) for (int i = 0; i + 1 < R.leg[l].n; i++) {
    float x0 = m.x(R.leg[l].pts[i][1]), y0 = m.y(R.leg[l].pts[i][0]), x1 = m.x(R.leg[l].pts[i + 1][1]), y1 = m.y(R.leg[l].pts[i + 1][0]);
    float L = hypotf(x1 - x0, y1 - y0);
    for (float t = 0; t < L; t += 3) { int px = lroundf(x0 + (x1 - x0) * t / L), py = lroundf(y0 + (y1 - y0) * t / L); if (py > 22 && py < 218) display.fillRect(px, py, 2, 2, fg); }
  }
  // terminals: dots now, names reserved now (first clear corner) and drawn last
  eReserve(9, 204, 9 + tw(F_LAB, String(BTN_OK "  NEXT ROUTE   ") + DOT + "   " + BTN_BACK "  BOATS", 1) + 6, 216);   // hint chip
  struct TL { int x, y; String t; char al; } tl[5]; int ntl = 0;
  for (int k = 0; k < R.nTerm && k < 5; k++) { const WsfTerm* t = termByIdE(R.term[k]); if (t) eReserve(m.x(t->lon) - 6, m.y(t->lat) - 6, m.x(t->lon) + 6, m.y(t->lat) + 6); }
  for (int k = 0; k < R.nTerm && k < 5; k++) {
    const WsfTerm* t = termByIdE(R.term[k]); if (!t) continue;
    int x = m.x(t->lon), y = m.y(t->lat);
    display.fillCircle(x, y, 5, WHT); display.drawCircle(x, y, 5, BLK); display.drawCircle(x, y, 4, BLK); display.fillCircle(x, y, 1, BLK);
    String nm = t->name; int w = tw(F_LAB, nm, 1);
    char pal = x > 300 ? 'r' : 'l'; int lx = 0, ly = 0; char al = pal;
    const int oy[4] = {6, -16, 6, -16};
    for (int c = 0; c < 4; c++) {                                   // below then above on the open side, then the other side
      char a = c < 2 ? pal : (pal == 'r' ? 'l' : 'r');
      int x0 = a == 'r' ? x - 9 - w : x + 9, y0 = y + oy[c];
      if (x0 < 2 || x0 + w > 398 || y0 < 24 || y0 + 10 > 216) continue;
      if (eFree(x0 - 3, y0 - 2, x0 + w + 3, y0 + 10)) { lx = x0; ly = y0; al = a; break; }
      if (c == 0) { lx = x0; ly = y0; al = a; }
    }
    eReserve(lx - 3, ly - 2, lx + w + 3, ly + 10);
    tl[ntl++] = {al == 'r' ? lx + w : lx, ly, nm, al};
  }
  // boats, then their names (and lateness) clear of everything placed so far
  for (int i = 0; i < nAllB; i++) {
    const VBoat& B = allB[i]; if (B.route != R.code) continue;
    float x = m.x(B.lon), y = m.y(B.lat); if (x < -10 || x > 410 || y < 24 || y > 216) continue;
    drawBoatB(x, y, (B.heading - 90) * PI / 180, B.atDock, fg, bg);
    eReserve(x - 13, y - 9, x + 13, y + 9);
  }
  for (int i = 0; i < nAllB; i++) {
    const VBoat& B = allB[i]; if (B.route != R.code) continue;
    float x = m.x(B.lon), y = m.y(B.lat); if (x < -10 || x > 410 || y < 24 || y > 216) continue;
    bool late = !B.atDock && B.late >= LATE_MIN;
    if (late) ePlace(x, y, String("+") + B.late + " MIN", -1, 24, 216, bg, fg, nullptr);       // inverted: lateness stands out
    int nx = x, ny = ePlace(x, y, upperS(B.name), 1, 24, 216, fg, bg, &nx);
    if (late && B.eta.length()) ePlaceUnder(nx, ny, String("ARR ") + B.eta, 216, fg, bg);
  }
  for (int k = 0; k < ntl; k++) eChip(tl[k].x, tl[k].y, tl[k].t, tl[k].al, fg, bg);
  ferryHintE(fg, bg);
  // bottom bar: next departures from each terminal (up to three)
  display.fillRect(0, 219, 400, 81, WHT); hline(12, 388, 222);
  int nc = min(R.nTerm, 3); float cw = 376.0f / nc;
  for (int c = 0; c < nc; c++) {
    int id = R.term[c], x0 = 12 + (int)(c * cw), w = (int)cw - 12; const WsfTerm* t = termByIdE(id);
    if (c) vline(x0 - 6, 228, 292);
    int n = ntdep[id];
    long dm = n ? minutesFromIso(tdep[id][0].time) - nowMinutes() : 0;
    String when = !n ? String("") : tdep[id][0].cxl ? String("CANCELLED") : dm <= 0 ? String("BOARDING") : dm < 60 ? String("IN ") + (int)dm + " MIN" : String("IN ") + (int)(dm / 60) + " H " + (int)(dm % 60) + " M";
    int lw = nc == 2 && when.length() ? w - tw(F_LAB, when, 1) - 10 : w;
    tx(x0, 229, fitLab(String("FROM ") + (t ? t->name : ""), lw), F_LAB, 'l', 1);
    if (!tdepMs[id] || n == 0) { tx(x0, 248, tdepMs[id] ? "No more today" : "Loading...", F_T14); continue; }
    if (nc == 2) {                                                  // like the Bainbridge page
      tx(x0 + w, 229, when, F_LAB, 'r', 1);
      for (int i = 0; i < n && i < 3; i++) {
        int x = i == 0 ? x0 - 1 : x0 + 78 + (i - 1) * 52; String tt = hm(tdep[id][i].time);
        int ww = i == 0 ? tx(x, 239, tt, F_T30) : tx(x, 247, tt, F_T17);
        if (tdep[id][i].cxl) display.drawFastHLine(x, i == 0 ? 254 : 256, ww, BLK);
        carIcon(x + 1, 279, BLK); tx(x + 16, 276, tdep[id][i].cxl ? String("CXL") : tdep[id][i].cars < 0 ? String("-") : String(tdep[id][i].cars), F_T11);
      }
    } else {                                                        // three terminals: narrower columns, next time big
      String tt = hm(tdep[id][0].time); int ww = tx(x0, 240, tt, F_T20);
      if (tdep[id][0].cxl) display.drawFastHLine(x0, 252, ww, BLK);
      tx(x0, 264, when, F_LAB, 'l', 1);
      String more; for (int i = 1; i < n && i < 3; i++) more += (i > 1 ? "  " : "") + hm(tdep[id][i].time);
      tx(x0, 278, more, F_T14);
    }
  }
}

// ---------- boats on the current view, west to east (EXIT steps through them) ----------
int ferryBoatsE(int* out, int maxN) {
  const char* code = WSF_ROUTES[fView >= 0 ? fView : 4].code; int n = 0; float lon[8];
  for (int i = 0; i < nAllB && n < maxN; i++) {
    if (allB[i].route != code) continue;
    int vi = vesselIdxE(allB[i].name); if (vi < 0) continue;
    int p = n; while (p > 0 && lon[p - 1] > allB[i].lon) { lon[p] = lon[p - 1]; out[p] = out[p - 1]; p--; }
    lon[p] = allB[i].lon; out[p] = vi; n++;
  }
  if (n == 0 && fView == 4) for (int i = 0; i < nBoats && n < maxN; i++) { int vi = vesselIdxE(boats[i].name); if (vi >= 0) out[n++] = vi; }
  return n;
}

// ---------- boat card, full screen ----------
void drawBoatCardE(int vi) {
  const Vessel& V = VESSELS[vi];
  int list[8], nl = ferryBoatsE(list, 8), pos = 0; for (int i = 0; i < nl; i++) if (list[i] == vi) pos = i + 1;
  hdrA(String("BOAT") + (pos ? String("  ") + DOT + "  " + pos + " OF " + nl : String("")), String(BTN_BACK "  NEXT   ") + DOT + "   " + BTN_OK "  CLOSE");
  int nw = tx(12, 26, V.name, F_T30);
  int cw = tw(F_LAB, V.cls, 1) + 10; int cx = min(388 - cw, 12 + nw + 12);
  display.fillRect(cx, 36, cw, 14, BLK); tx(cx + 5, 39, V.cls, F_LAB, 'l', 1, WHT);
  String built = String("BUILT ") + V.built + "  " + DOT + "  " + toLat1(V.builder) + (V.rebuilt ? String("  ") + DOT + "  REBUILT " + V.rebuilt : String(""));
  tx(12, 62, fitLab(upperS(built), 376), F_LAB, 'l', 1);
  String ml[2]; int nm = wrap2A(toLat1(V.meaning), F_T14, 376, ml);
  for (int i = 0; i < nm; i++) tx(12, 76 + i * 17, ml[i], F_T14);
  int sy = 76 + nm * 17 + 6; hline(12, 388, sy);
  struct tm lt; getLocalTime(&lt, 20); int age = lt.tm_year + 1900 - V.built;
  char pb[12]; if (V.people >= 1000) snprintf(pb, sizeof pb, "%d,%03d", V.people / 1000, V.people % 1000); else snprintf(pb, sizeof pb, "%d", V.people);
  const char* sl[5] = {"CARS", "PEOPLE", "LENGTH", "SPEED", "AGE"};
  String sv[5] = {String(V.cars), String(pb), String(V.len) + " FT", String(V.kn) + " KN", String(age) + " YR"};
  for (int i = 0; i < 5; i++) { int x = 12 + i * 76; if (i) vline(x - 6, sy + 5, sy + 37); tx(x, sy + 6, sl[i], F_LAB, 'l', 1); tx(x, sy + 18, sv[i], F_T17); }
  int fy = sy + 44; hline(12, 388, fy - 4);
  // facts: as many as fit, each on up to three lines
  for (int f = 0; f < 3; f++) {
    String L[12]; int n = wrapQuote(toLat1(V.facts[f]), F_T14, 360, L, 12); if (n <= 0) continue;
    n = min(n, 3); if (fy + n * 16 > 282) break;
    display.fillRect(14, fy + 6, 4, 4, BLK);
    for (int i = 0; i < n; i++) tx(26, fy + i * 16, i == n - 1 ? fitText(L[i], F_T14, 360) : L[i], F_T14);
    fy += n * 16 + 4;
  }
  // what she's doing now
  String now = "";
  for (int i = 0; i < nAllB; i++) if (strcasecmp(allB[i].name.c_str(), V.name) == 0) {
    const VBoat& B = allB[i]; int r = -1; for (int k = 0; k < WSF_NROUTES; k++) if (B.route == WSF_ROUTES[k].code) r = k;
    now = String("NOW  ") + DOT + "  " + (r >= 0 ? toLat1(WSF_ROUTES[r].title) : upperS(B.route)) + "  " + DOT + "  " +
          (B.atDock ? String("AT DOCK") : B.late >= LATE_MIN ? String("+") + B.late + " MIN" : String("UNDERWAY")) +
          (!B.atDock && B.eta.length() ? String("  ") + DOT + "  ARR " + B.eta : String(""));
  }
  hline(12, 388, 284);
  tx(12, 288, fitLab(now.length() ? now : String("NOT IN SERVICE RIGHT NOW"), 376), F_LAB, 'l', 1);
}

// Ferry page entry for these boards: card, route view, or the detailed Bainbridge map.
bool ferryPageE() {
  if (boatCard >= 0 && boatCard < NVESSELS) { drawBoatCardE(boatCard); return true; }
  if (fView >= 0 && fView != 4 && WSF_ROUTES[fView].eview >= 0) { drawRouteE(fView); return true; }
  return false;
}
#endif
