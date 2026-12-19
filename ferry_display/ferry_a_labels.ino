// Text and label helpers for the 400x300 black-and-white boards (2026-12-09). Named ferry_a_* so the IDE puts it
// before ferry_b.ino and ferry_e.ino, which use it.
#if !BOARD_NATIVE
// UTF-8 text (vessel facts, route titles) -> the Latin-1 subset the 1-bit fonts carry (32..183).
String toLat1(const char* s) {
  String o; const uint8_t* p = (const uint8_t*)s;
  while (*p) {
    uint8_t c = *p;
    if (c < 0x80) { o += (char)c; p++; continue; }
    if (c == 0xE2 && p[1] == 0x80) {                              // punctuation block
      uint8_t d = p[2]; p += 3;
      if (d == 0x98 || d == 0x99) o += '\''; else if (d == 0x9C || d == 0x9D) o += '"';
      else if (d == 0x93 || d == 0x94) o += '-'; else if (d == 0xA6) o += "..."; else if (d == 0xA2) o += (char)0xB7;
      continue;
    }
    if (c == 0xC2 && p[1] >= 0xA0 && p[1] <= 0xB7) { o += (char)p[1]; p += 2; continue; }   // Latin-1 the fonts have
    if (c == 0xC3) {                                              // accented letters: the plain letter
      uint8_t d = p[1] + 0x40; const char* a = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
      if (d >= 0xC0) o += a[d - 0xC0]; p += 2; continue;
    }
    p++; while ((*p & 0xC0) == 0x80) p++;                          // anything else: dropped
  }
  return o;
}

// ---------- labels that keep out of each other's way ----------
static int16_t eBox[20][4]; static int nEBox = 0;
static void eReserve(int x0, int y0, int x1, int y1) { if (nEBox < 20) { eBox[nEBox][0] = x0; eBox[nEBox][1] = y0; eBox[nEBox][2] = x1; eBox[nEBox][3] = y1; nEBox++; } }
static bool eFree(int x0, int y0, int x1, int y1) {
  for (int k = 0; k < nEBox; k++) if (x0 < eBox[k][2] + 3 && x1 > eBox[k][0] - 3 && y0 < eBox[k][3] + 1 && y1 > eBox[k][1] - 1) return false;
  return true;
}
// A chip: text in the map's text colour on the water colour, so it reads over land and water alike.
static void eChip(int x, int y, const String& t, char al, uint16_t fg, uint16_t bg) {
  int w = tw(F_LAB, t, 1), x0 = al == 'm' ? x - w / 2 : al == 'r' ? x - w : x;
  display.fillRect(x0 - 3, y - 2, w + 6, 12, bg);
  tx(x0, y, t, F_LAB, 'l', 1, fg);
}
// Place a chip near a point (a boat): tries below, above, right, left, then further below and above, and takes the
// first spot clear of everything placed so far. pref 1 = below first, -1 = above first. Returns its top (and x via cx).
static int ePlace(int x, int y, const String& t, int pref, int yMin, int yMax, uint16_t fg, uint16_t bg, int* cx) {
  int w = tw(F_LAB, t, 1) + 6;
  const float dx[10] = {0, 0, 0.6f, -0.6f, 1.1f, -1.1f, 0, 0, 0, 0}; const int dy[10] = {12, -22, 12, 12, -4, -4, 24, -34, 36, -46};
  int bx = x, by = y + (pref > 0 ? 12 : -22);
  for (int k = 0; k < 10; k++) {
    int kk = k < 2 && pref < 0 ? 1 - k : k;
    int px = x + (int)(dx[kk] * (w / 2 + 18)), py = y + dy[kk];
    if (px - w / 2 < 2 || px + w / 2 > 398 || py < yMin || py + 10 > yMax) continue;
    if (eFree(px - w / 2, py - 2, px + w / 2, py + 10)) { bx = px; by = py; break; }
  }
  by = constrain(by, yMin, yMax - 10);
  eReserve(bx - w / 2, by - 2, bx + w / 2, by + 10);
  eChip(bx, by, t, 'm', fg, bg);
  if (cx) *cx = bx;
  return by;
}
// Same, for a second line that belongs right under a first one (ARR under the name).
static void ePlaceUnder(int x, int y, const String& t, int yMax, uint16_t fg, uint16_t bg) {
  int w = tw(F_LAB, t, 1) + 6, py = y + 12;
  for (int k = 0; k < 4 && !eFree(x - w / 2, py - 2, x + w / 2, py + 10); k++) py += 12;
  if (py + 10 > yMax) py = y - 12;
  eReserve(x - w / 2, py - 2, x + w / 2, py + 10); eChip(x, py, t, 'm', fg, bg);
}
// fitText for the tracked label font (letter spacing 1)
String fitLab(const String& s, int w) { if (tw(F_LAB, s, 1) <= w) return s; String t = s; while (t.length() > 1 && tw(F_LAB, t + "..", 1) > w) t.remove(t.length() - 1); return t + ".."; }
static String upperS(const String& s) { String u = s; u.toUpperCase(); return u; }

// Hint chip, bottom left of the map
String ferryHintText() { return navInside ? String("") : String(BTN_MENU "  ROUTES & BOATS"); }   // inside: the header shows the keys
static void ferryHintE(uint16_t fg, uint16_t bg) {
  String h = ferryHintText(); if (h.length()) eChip(12, 206, h, 'l', fg, bg);
}

#endif
