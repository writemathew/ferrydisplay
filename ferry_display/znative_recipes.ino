// (named z... so the IDE puts it after znative_pages.ino, whose drawing helpers it uses)
// Recipes page for the 10.1" board (BOARD_RECIPES), look A (navy, matches the 5" pages). Mat, 2026-12-13.
// Views: library (section chips + recipe tiles), recipe (ingredients with 1/2x 1x 2x, method), card & notes
// (photo caption, cook's notes; the card photo shows here once photos load from the TF card), cooking (one step
// at a time, no night dim). Data: recipes_data.h (the family book when recipes_book.h is present).
#if BOARD_NATIVE && BOARD_RECIPES
#include "recipes_data.h"
int recCardSide = 0, recZoomFrom = 4;
bool recThumb = false;
bool recLibCards = false;                                      // library tiles with the card photo above the title (option, 2026-12-13)
static int recPer() { return recLibCards ? 8 : 12; }                                         // card photo as a tilted thumbnail in the header (option, 2026-12-13)                                           // zoomed card: 0 front, 1 back
int recView = 0, recCat = 0, recSel = 0, recScale = 1, recStep = 0, recPage = 0, recIngPg = 0; uint32_t recDone = 0;
enum { RA_CAT0 = 0, RA_TILE0 = 8, RA_BACK = 24, RA_SCALE0 = 25, RA_COOK = 28, RA_NEXT = 29, RA_PREV = 30, RA_TABREC = 31, RA_TABCARD = 32,
       RA_ING0 = 33, RA_INGMORE = 49, RA_PGUP = 50, RA_PGDN = 51, RA_ZOOMF = 52, RA_ZOOMB = 53, RA_ZCLOSE = 54 };
String recipesSig() { return String(recView) + recCardSide + recCat + recSel + recScale + recStep + recPage + recIngPg + String(recDone) + clockSig(30); }
void drawRecipesA() {}                                         // no 400x300 version: native only

// --- amounts: "1½ cups", "2–3 tbsp", "1/3 cup", "4 eggs" -> number(s) + rest; scaled for 1/2x and 2x ---
static bool readNum(const char*& p, float& v) {                // 1, 1½, ½, 1/3, 6.5
  const char* s = p; float w = 0; bool any = false;
  while (*p >= '0' && *p <= '9') { w = w * 10 + (*p - '0'); p++; any = true; }
  if (*p == '.' && p[1] >= '0' && p[1] <= '9') { p++; float f = 0.1f; while (*p >= '0' && *p <= '9') { w += (*p - '0') * f; f /= 10; p++; } }
  if (*p == '/' && any && p[1] >= '1' && p[1] <= '9') { float d = p[1] - '0'; p += 2; v = w / d; return true; }
  if ((uint8_t)p[0] == 0xC2 && ((uint8_t)p[1] == 0xBC || (uint8_t)p[1] == 0xBD || (uint8_t)p[1] == 0xBE)) {
    w += (uint8_t)p[1] == 0xBC ? 0.25f : (uint8_t)p[1] == 0xBD ? 0.5f : 0.75f; p += 2; any = true;
  }
  if (!any) { p = s; return false; }
  v = w; return true;
}
static String qtyStr(float q) {                                // 0.5 -> "½", 1.5 -> "1½", 0.333 -> "1/3"
  int w = (int)floorf(q + 0.01f); float f = q - w; String s = w ? String(w) : String("");
  if (f < 0.06f) return w ? s : String("0");
  if (fabsf(f - 0.25f) < 0.06f) return s + "\xC2\xBC";
  if (fabsf(f - 0.5f) < 0.06f) return s + "\xC2\xBD";
  if (fabsf(f - 0.75f) < 0.06f) return s + "\xC2\xBE";
  if (fabsf(f - 0.3333f) < 0.05f) return s + (w ? " " : "") + "1/3";
  if (fabsf(f - 0.6667f) < 0.05f) return s + (w ? " " : "") + "2/3";
  if (fabsf(f - 0.125f) < 0.04f) return s + (w ? " " : "") + "1/8";
  return String(q, 1);
}
static const char* const UNITS[] = {"cups", "cup", "tbsp", "tsp", "oz", "lbs", "lb", "qts", "qt", "gallons", "gallon", "cans", "can",
                                    "packages", "package", "bags", "bag", "slices", "stalks", "stalk", "cloves", "heads", "ears", "bunches", "envelope", nullptr};
// Splits a printed line into amount and item. Scale 1 keeps the text exactly as printed.
static bool splitAmt(const char* line, float scale, String& amt, String& item) {
  const char* p = line; float a, b = -1;
  if (!readNum(p, a)) { amt = ""; item = line; return false; }
  String sep;
  if ((uint8_t)p[0] == 0xE2 && (uint8_t)p[1] == 0x80 && (uint8_t)p[2] == 0x93) { const char* q = p + 3; if (readNum(q, b)) { p = q; sep = "\xE2\x80\x93"; } }
  else if (!strncmp(p, " or ", 4)) { const char* q = p + 4; if (readNum(q, b)) { p = q; sep = " or "; } }
  while (*p == ' ') p++;
  String unit;
  for (int u = 0; UNITS[u]; u++) { int n = strlen(UNITS[u]); if (!strncmp(p, UNITS[u], n) && (p[n] == ' ' || p[n] == 0 || p[n] == ',')) { unit = UNITS[u]; p += n; break; } }
  while (*p == ' ') p++;
  if (scale == 1) { amt = String(line).substring(0, p - line); amt.trim(); }
  else {
    amt = qtyStr(a * scale) + (b >= 0 ? sep + qtyStr(b * scale) : String(""));
    float top = (b >= 0 ? b : a) * scale;                         // plural follows the amount: 2 cans, 1 cup
    static const char* const ONE[] = {"cup", "can", "package", "bag", "stalk", "gallon", nullptr};
    for (int u = 0; ONE[u]; u++) { String o = ONE[u], m = o + "s";
      if (unit == o && top > 1.01f) unit = m; else if (unit == m && top <= 1.01f) unit = o; }
    if (unit.length()) amt += " " + unit;
  }
  item = p; return true;
}
static int stepMinutes(const char* s) {                       // first "N minutes" or "N hour(s)" in a step, for the timer chip
  for (const char* p = s; *p; p++) if (*p >= '0' && *p <= '9' && (p == s || p[-1] < '0' || p[-1] > '9')) {
    int n = atoi(p); const char* q = p; while (*q >= '0' && *q <= '9') q++;
    if ((uint8_t)q[0] == 0xE2) { q += 3; while (*q >= '0' && *q <= '9') q++; }   // "8–10 minutes" -> 8
    if (!strncmp(q, " minute", 7)) return n;
    if (!strncmp(q, " hour", 5) && n <= 3) return n * 60;
  }
  return 0;
}
static const char* flagText(int f) { return f == 1 ? "KEEPSAKE ONLY" : f == 2 ? "INCOMPLETE CARD" : f == 3 ? "CHECK FOOD SAFETY" : ""; }

static void pill(int x, int y, int w, int h, const String& t, bool on, int act) {
  NC.rrect(x, y, w, h, h / 2, on ? C_ACCENT : C_CHIP);
  NC.text(x + w / 2, y + h / 2 + 6, t, NF_S17, on ? C_BAR : C_SOFT, 'm');
  hit(x - 2, y - 4, w + 4, h + 8, HA_REC0 + act);
}
static void recHeaderRow(int sel, bool tabs) {               // takes an index: the IDE's prototypes come before the Recipe type
  const Recipe& R = REC_LIST[sel];
  NC.rrect(16, 52, 52, 52, 26, C_CHIP);                         // back to the book
  NC.line(46, 66, 36, 78, 2.6f, C_TEXT); NC.line(36, 78, 46, 90, 2.6f, C_TEXT);
  hit(8, 46, 70, 66, HA_REC0 + RA_BACK);
  const int TW = tabs ? (recThumb && recView == 1 ? 350 : 300) : 0, AW = SW - 100 - TW - 24;
  NC.text(84, 80, fitN(R.title, NF_Q32, AW), NF_Q32, C_TEXT);
  String sub = String("from the kitchen of ") + R.from + (R.page ? String("  \xC2\xB7  page ") + R.page : String(""));
  NC.text(84, 102, fitN(sub, NF_R16, AW), NF_R16, C_DIM);
  if (tabs && recThumb && recView == 1) {                        // Mat's left/right recipe layout plus the card: thumbnail top right
    const int TX = SW - 214, NX = TX - 126;                       // tilted card photo goes in TX..SW-16, y 8..124 (slot only for now)
    hit(TX, 4, SW - TX - 8, 122, HA_REC0 + RA_ZOOMF);
    NC.rrect(NX, 54, 110, 48, 24, C_CHIP); NC.text(NX + 55, 83, "NOTES", NF_S14, C_SOFT, 'm', 1);
    hit(NX, 48, 110, 60, HA_REC0 + RA_TABCARD);
  } else if (tabs) {                                             // RECIPE | CARD & NOTES
    const int TX = SW - 316; NC.rrect(TX, 54, TW, 48, 24, C_CHIP);
    bool card = recView == 3;
    NC.rrect(TX + (card ? 130 : 4), 58, card ? 166 : 122, 40, 20, C_ACCENT);
    NC.text(TX + 65, 83, "RECIPE", NF_S14, card ? C_SOFT : C_BAR, 'm', 1);
    NC.text(TX + 213, 83, "CARD & NOTES", NF_S14, card ? C_BAR : C_SOFT, 'm', 1);
    hit(TX, 48, 128, 60, HA_REC0 + RA_TABREC); hit(TX + 128, 48, TW - 128, 60, HA_REC0 + RA_TABCARD);
  }
  NC.hline(0, SW, 116, C_RULE);
}
static int recFiltered(int* idx) { int n = 0; for (int i = 0; i < REC_N; i++) if (recCat == 0 || REC_LIST[i].sec == recCat - 1) idx[n++] = i; return n; }

static void drawRecLibrary() {
  header(upper(String(REC_BOOK_TITLE)) + "  \xC2\xB7  " + REC_N + " RECIPES");
  int x = 16; const int CY = 54, CH = 44;                         // section chips: the book's own sections
  for (int c = 0; c <= REC_NSEC && c < 8; c++) {
    String t = c == 0 ? String("All") : String(REC_SECS[c - 1]); if (t.startsWith("The ")) t = t.substring(4);
    int w = NC.width(NF_S17, t) + 34;
    pill(x, CY, w, CH, t, c == recCat, RA_CAT0 + c); x += w + 8;
  }
  int idx[REC_N]; int n = recFiltered(idx);
  const int COLS = 4, ROWS = recLibCards ? 2 : 3, PER = COLS * ROWS, GY = CY + CH + 14, GH = TAB_Y - GY - 14, GX = 16, GW = SW - 32 - 56;
  int pages = max(1, (n + PER - 1) / PER); if (recPage >= pages) recPage = pages - 1;
  const int TWd = (GW - (COLS - 1) * 12) / COLS, THt = (GH - (ROWS - 1) * 12) / ROWS;
  for (int k = 0; k < PER && recPage * PER + k < n; k++) {
    int i = idx[recPage * PER + k], tx = GX + (k % COLS) * (TWd + 12), ty = GY + (k / COLS) * (THt + 12);
    const Recipe& R = REC_LIST[i];
    NC.rrect(tx, ty, TWd, THt, 10, C_CHIP);
    if (recLibCards) {                                           // card photo slot (tx+8, ty+8, TWd-16, 124), title and cook under it
      NC.rrect(tx + 8, ty + 8, TWd - 16, 124, 7, C_BAR);
      String T[2]; int nt = wrapN(R.title, NF_S17, TWd - 28, T, 2); if (nt < 0) { nt = 1; T[0] = fitN(R.title, NF_S17, TWd - 28); }
      for (int j = 0; j < nt; j++) NC.text(tx + 14, ty + 156 + j * 21, T[j], NF_S17, C_TEXT);
      int fw = R.flag ? NC.width(NF_L12, flagText(R.flag), 1) + 10 : 0;
      NC.text(tx + 14, ty + THt - 12, fitN(R.from, NF_R13, TWd - 28 - fw), NF_R13, C_DIM);
      if (R.flag) labelC(tx + TWd - 12, ty + THt - 12, flagText(R.flag), C_LATE2, 'r');
      hit(tx, ty, TWd, THt, HA_REC0 + RA_TILE0 + k);
      continue;
    }
    String L[3]; int nl = wrapN(R.title, NF_S24, TWd - 32, L, 2);
    if (nl == 2 && R.flag) nl = -1;                               // a flag needs the second line: smaller title
    if (nl > 0) for (int j = 0; j < nl; j++) NC.text(tx + 16, ty + 36 + j * 30, L[j], NF_S24, C_TEXT);
    else { nl = max(1, wrapN(R.title, NF_S17, TWd - 32, L, 3)); for (int j = 0; j < nl; j++) NC.text(tx + 16, ty + 30 + j * 22, L[j], NF_S17, C_TEXT); }
    NC.text(tx + 16, ty + THt - 16, fitN(R.from, NF_R16, TWd - 60), NF_R16, C_DIM);
    if (R.page) NC.text(tx + TWd - 14, ty + THt - 16, String(R.page), NF_R13, C_FAINT, 'r');
    if (R.flag) { const char* f = flagText(R.flag); int fw = NC.width(NF_L12, f, 1) + 16;   // own line, above the cook's name
      NC.rrect(tx + 16, ty + THt - 64, fw, 22, 6, C_BAR); NC.text(tx + 16 + fw / 2, ty + THt - 48, f, NF_L12, C_LATE2, 'm', 1); }
    hit(tx, ty, TWd, THt, HA_REC0 + RA_TILE0 + k);
  }
  const int RX = SW - 60;                                        // page rail
  NC.rrect(RX, GY, 44, GH, 22, C_BAR);
  NC.text(RX + 22, GY + 38, "\xE2\x86\x91", NF_M22, recPage > 0 ? C_TEXT : C_FAINT, 'm');
  NC.text(RX + 22, GY + GH / 2 + 6, String(recPage + 1) + "/" + pages, NF_S14, C_DIM, 'm');
  NC.text(RX + 22, GY + GH - 22, "\xE2\x86\x93", NF_M22, recPage + 1 < pages ? C_TEXT : C_FAINT, 'm');
  hit(RX - 6, GY, 56, GH / 2, HA_REC0 + RA_PGUP); hit(RX - 6, GY + GH / 2, 56, GH / 2, HA_REC0 + RA_PGDN);
}

static void drawRecRecipe() {
  const float F[3] = {0.5f, 1, 2};
  const Recipe& R = REC_LIST[recSel];
  recHeaderRow(recSel, true);
  const int LW = 400, Y0 = 117;
  NC.vline(LW, Y0, TAB_Y, C_RULE);
  label(20, Y0 + 30, "INGREDIENTS");
  const char* SL[3] = {"\xC2\xBD\xC3\x97", "1\xC3\x97", "2\xC3\x97"};
  for (int k = 0; k < 3; k++) pill(LW - 20 - (3 - k) * 62 + 6, Y0 + 10, 56, 40, SL[k], k == recScale, RA_SCALE0 + k);
  // rows: 38 px (sub-headings 30); a long list pages with a "more" row
  const int YT = Y0 + 58, YB = TAB_Y - 6; int y = YT, i = recIngPg < R.ni ? recIngPg : 0;
  for (; i < R.ni; i++) {
    const char* L = R.ing[i]; bool head = L[0] == '#'; int rh = head ? 30 : 38;
    if (y + rh > YB - (i + 1 < R.ni ? 36 : 0)) break;
    if (head) { labelC(20, y + 22, upper(String(L + 1)), C_ACCENT, 'l'); y += rh; continue; }
    bool done = recDone >> i & 1; uint16_t c = done ? C_FAINT : C_TEXT;
    String amt, item; bool has = splitAmt(L, F[recScale], amt, item);
    int ix = has ? 128 : 20;
    if (has) NC.text(20, y + 26, fitN(amt, NF_S17, ix - 28), NF_S17, recScale != 1 && !done ? C_SUN : c);
    int iw = NC.text(ix, y + 26, fitN(item, NF_R16, LW - 20 - ix), NF_R16, c);
    if (done) NC.fill(ix, y + 20, iw, 2, C_FAINT);
    NC.hline(20, LW - 20, y + rh - 1, C_CHIP);
    if (i < 16) hit(10, y, LW - 20, rh, HA_REC0 + RA_ING0 + i);   // tap = ticked off
    y += rh;
  }
  if (i < R.ni || recIngPg) {                                    // more / back to the top
    NC.rrect(20, YB - 32, LW - 40, 30, 15, C_BAR);
    NC.text(LW / 2, YB - 12, i < R.ni ? String("\xE2\x86\x93  ") + (R.ni - i) + " more" : String("\xE2\x86\x91  back to the top"), NF_S14, C_SOFT, 'm');
    hit(16, YB - 38, LW - 32, 40, HA_REC0 + RA_INGMORE);
  }
  // method: largest type that fits, else cut with a pointer to cooking mode
  const int MX = LW + 28, MW = SW - LW - 56, MT = Y0 + 16, MB = TAB_Y - 86;
  if (strlen(R.meta)) labelC(MX, MT + 14, fitN(R.meta, NF_L12, MW), C_SUN, 'l');
  const AAFont* tiers[3] = {&NF_M22, &NF_M18, &NF_R16}; const int lh[3] = {29, 24, 21};
  int t = 0;
  for (t = 0; t < 3; t++) {
    int total = 0; for (int s = 0; s < R.ns; s++) { String L[6]; total += max(1, wrapN(R.steps[s], *tiers[t], MW - 40, L, 6)) * lh[t] + 10; }
    if (total <= MB - (MT + 34)) break;
  }
  if (t == 3) t = 2;
  int my = MT + 34 + lh[t] - 4; bool cut = false;
  for (int s = 0; s < R.ns; s++) {
    String L[6]; int nl = max(1, wrapN(R.steps[s], *tiers[t], MW - 40, L, 6));
    if (my + (nl - 1) * lh[t] > MB - 4) { cut = true; break; }
    NC.text(MX, my, String(s + 1), t == 0 ? NF_S24 : NF_S17, C_ACCENT);
    for (int j = 0; j < nl; j++) NC.text(MX + 34, my + j * lh[t], L[j], *tiers[t], C_TEXT);
    my += nl * lh[t] + 10;
  }
  if (cut) NC.text(MX + 34, MB + 2, "Continues in cooking mode\xE2\x80\xA6", NF_R13, C_DIM);
  NC.rrect(MX, TAB_Y - 64, MW, 54, 27, C_SUN);
  NC.text(MX + MW / 2, TAB_Y - 30, "START COOKING", NF_S17, C_DARKTX, 'm', 2);
  hit(MX, TAB_Y - 68, MW, 62, HA_REC0 + RA_COOK);
}

// Option (Mat, 2026-12-13, by voice): the original card photo on the left, the recipe on the right.
// The firmware can't show photos yet (JPEG from the TF card); this draws the layout with an empty photo slot.
static const int SIDE_PX = 24, SIDE_PY = 128, SIDE_PW = 400;
static void drawRecSide() {
  const float F[3] = {0.5f, 1, 2};
  const Recipe& R = REC_LIST[recSel];
  recHeaderRow(recSel, true);
  NC.rrect(SIDE_PX, SIDE_PY, SIDE_PW, TAB_Y - SIDE_PY - 12, 10, C_BAR);       // photo slot
  // tap a card to open it big (Mat, 2026-12-13): front fills the top of the slot, the back peeks out below it
  hit(SIDE_PX, SIDE_PY, SIDE_PW, 260, HA_REC0 + RA_ZOOMF); hit(SIDE_PX, SIDE_PY + 260, SIDE_PW, TAB_Y - SIDE_PY - 272, HA_REC0 + RA_ZOOMB);
  const int X = SIDE_PX + SIDE_PW + 28, W = SW - X - 24, CW = (W - 24) / 2;
  int y = 132;
  if (strlen(R.meta)) { labelC(X, y + 14, fitN(R.meta, NF_L12, W - 214), C_SUN, 'l'); }
  const char* SL[3] = {"\xC2\xBD\xC3\x97", "1\xC3\x97", "2\xC3\x97"};
  for (int k = 0; k < 3; k++) pill(SW - 24 - (3 - k) * 58 + 4, y - 4, 52, 36, SL[k], k == recScale, RA_SCALE0 + k);
  y += 44;
  int n = 0; for (int i = 0; i < R.ni; i++) if (R.ing[i][0] != '#') n++;
  int rows = (n + 1) / 2, k = 0;
  for (int i = 0; i < R.ni; i++) {
    if (R.ing[i][0] == '#') continue;
    int col = k / rows, row = k % rows, cx = X + col * (CW + 24), cy = y + row * 30;
    String amt, item; bool has = splitAmt(R.ing[i], F[recScale], amt, item);
    int aw = has ? NC.text(cx, cy + 20, amt, NF_S14, recScale != 1 ? C_SUN : C_TEXT) + 8 : 0;
    NC.text(cx + aw, cy + 20, fitN(item, NF_R16, CW - aw), NF_R16, C_TEXT);
    NC.hline(cx, cx + CW, cy + 29, C_CHIP);
    k++;
  }
  y += rows * 30 + 22;
  const int MB = TAB_Y - 80;
  for (int st = 0; st < R.ns && y < MB; st++) {
    String L[5]; int nl = max(1, wrapN(R.steps[st], NF_M18, W - 30, L, 5));
    NC.text(X, y + 4, String(st + 1), NF_S17, C_ACCENT);
    for (int j = 0; j < nl; j++) NC.text(X + 26, y + 4 + j * 23, L[j], NF_M18, C_TEXT);
    y += nl * 23 + 10;
  }
  NC.rrect(X, TAB_Y - 64, W, 54, 27, C_SUN);
  NC.text(X + W / 2, TAB_Y - 30, "START COOKING", NF_S17, C_DARKTX, 'm', 2);
  hit(X, TAB_Y - 68, W, 62, HA_REC0 + RA_COOK);
}

// Zoomed card (Mat, 2026-12-13, by voice): tap a card on the side layout and it opens straight and large,
// with FRONT | BACK to turn it over. Photo slot only until the firmware can decode the card photos.
static void drawRecZoom() {
  const Recipe& R = REC_LIST[recSel];
  NC.fill(0, 0, SW, TAB_Y, NB_RGB(4, 9, 15));
  NC.rrect(16, 14, 52, 52, 26, C_CHIP);                          // close: back to the recipe
  NC.line(32, 30, 52, 50, 2.6f, C_TEXT); NC.line(52, 30, 32, 50, 2.6f, C_TEXT);
  hit(8, 6, 70, 68, HA_REC0 + RA_ZCLOSE);
  NC.text(84, 40, fitN(R.title, NF_Q27, SW - 420), NF_Q27, C_TEXT);
  NC.text(84, 60, recCardSide ? "The back of the card" : "The front of the card", NF_R13, C_DIM);
  const int TX = SW - 236, TW = 220; NC.rrect(TX, 16, TW, 48, 24, C_CHIP);    // FRONT | BACK
  NC.rrect(TX + (recCardSide ? 112 : 4), 20, 104, 40, 20, C_ACCENT);
  NC.text(TX + 56, 45, "FRONT", NF_S14, recCardSide ? C_SOFT : C_BAR, 'm', 1);
  NC.text(TX + 164, 45, "BACK", NF_S14, recCardSide ? C_BAR : C_SOFT, 'm', 1);
  hit(TX, 10, 110, 60, HA_REC0 + RA_ZOOMF); hit(TX + 110, 10, 110, 60, HA_REC0 + RA_ZOOMB);
  NC.rrect(24, 80, SW - 48, TAB_Y - 120, 8, C_BAR);              // photo slot, the card fitted inside
  hit(24, 80, SW - 48, TAB_Y - 120, HA_REC0 + (recCardSide ? RA_ZOOMF : RA_ZOOMB));   // tap the card to turn it over
  NC.text(SW / 2, TAB_Y - 14, "Tap the card to turn it over  \xC2\xB7  pinch to zoom in  \xC2\xB7  \xC3\x97 to close", NF_R13, C_DIM, 'm');
}

static void drawRecCard() {
  const Recipe& R = REC_LIST[recSel];
  recHeaderRow(recSel, true);
  const int CX = 24, CY = 132, PW = 330, PH = TAB_Y - CY - 16;     // photo slot (left), notes (right)
  NC.rrect(CX, CY, PW, PH, 8, C_BAR);
  for (int k = 0; k < 4; k++) NC.rrect(CX + 40 + k * 3, CY + 40 + k * 3, PW - 80, PH - 190, 6, k == 3 ? C_CHIP : C_SEL);
  String P[4]; int np = max(0, wrapN("The card photo shows here once the photos load from the TF card.", NF_R16, PW - 48, P, 4));
  for (int j = 0; j < np; j++) NC.text(CX + PW / 2, CY + PH - 110 + j * 21, P[j], NF_R16, C_DIM, 'm');
  if (strlen(R.caption)) { String C[2]; int nc = max(1, wrapN(R.caption, NF_R13, PW - 40, C, 2)); for (int j = 0; j < nc; j++) NC.text(CX + 20, CY + PH - 22 + (j - nc + 1) * 17, C[j], NF_R13, C_SOFT); }
  const int NX = CX + PW + 28, NW = SW - NX - 28; int y = CY + 14;
  label(NX, y + 6, "COOK'S NOTES");
  y += 44;
  int boxH = 0;
  if (R.flag) boxH = 3 * 21 + 46 + 16;
  if (!R.nn) { NC.text(NX, y, "No notes on this card.", NF_R16, C_DIM); y += 30; }
  for (int k = 0; k < R.nn; k++) {
    bool lng = strlen(R.notes[k]) > 160; const AAFont& f = lng ? NF_Q22 : NF_Q27; int lh = lng ? 28 : 34;
    String L[12]; int nl = max(1, wrapN(R.notes[k], f, NW, L, 12));
    for (int j = 0; j < nl && y < TAB_Y - 16 - boxH; j++) { NC.text(NX, y, L[j], f, C_TEXT); y += lh; }
    y += 14;
  }
  if (R.flag) {
    const char* why = R.flag == 1 ? "Preserving recipe. Check it against a current tested source (USDA / NCHFP) before using it; until then it is a keepsake."
                    : R.flag == 2 ? "Part of this card is missing. The rest of the directions are still to come."
                                  : "Check this one for food safety before using it: the batter is kept for weeks.";
    String L[3]; int nl = max(1, wrapN(why, NF_R16, NW - 24, L, 3));
    int bh = nl * 21 + 46, by = TAB_Y - 16 - bh;
    NC.rrect(NX, by, NW, bh, 8, C_BAR);
    labelC(NX + 12, by + 22, flagText(R.flag), C_LATE2, 'l');
    for (int j = 0; j < nl; j++) NC.text(NX + 12, by + 44 + j * 21, L[j], NF_R16, C_SOFT);
  }
}

static void drawRecCook() {
  const Recipe& R = REC_LIST[recSel];
  if (recStep >= R.ns) recStep = R.ns - 1;
  const char* S = R.steps[recStep];
  header(upper(String(R.title)) + "  \xC2\xB7  STEP " + (recStep + 1) + " OF " + R.ns);
  String L[6]; int nl = wrapN(S, NF_Q32, SW - 80, L, 6); const AAFont* f = &NF_Q32; int lh = 46;
  if (nl < 0) { f = &NF_Q27; lh = 38; nl = max(1, wrapN(S, NF_Q27, SW - 80, L, 6)); }
  int y = 120; for (int j = 0; j < nl; j++) { NC.text(40, y, L[j], *f, C_TEXT); y += lh; }
  int mins = stepMinutes(S);
  if (mins) { String t = mins >= 60 && mins % 60 == 0 ? String("START ") + (mins / 60) + " HR TIMER" : String("START ") + mins + " MIN TIMER";
    int tw = NC.width(NF_S14, t, 1) + 40; NC.rrect(40, y + 10, tw, 48, 24, C_CHIP); NC.text(40 + tw / 2, y + 41, t, NF_S14, C_SUN, 'm', 1); }
  for (int k = 0; k < R.ns; k++) NC.disc(SW / 2 - (R.ns - 1) * 10 + k * 20, TAB_Y - 120, k == recStep ? 6 : 4, k == recStep ? C_ACCENT : C_FAINT);
  const int BY = TAB_Y - 96, BH = 80;
  NC.rrect(40, BY, 260, BH, BH / 2, C_CHIP); NC.text(170, BY + 48, recStep ? "BACK" : "FULL RECIPE", NF_S17, C_SOFT, 'm', 2);
  hit(30, BY - 6, 280, BH + 12, HA_REC0 + RA_PREV);
  NC.rrect(320, BY, SW - 360, BH, BH / 2, C_ACCENT);
  NC.text(320 + (SW - 360) / 2, BY + 48, recStep + 1 < R.ns ? "NEXT STEP" : "DONE", NF_S17, C_BAR, 'm', 2);
  hit(310, BY - 6, SW - 340, BH + 12, HA_REC0 + RA_NEXT);
}

void drawRecipesN() {
  if (recView == 1) drawRecRecipe(); else if (recView == 2) drawRecCook(); else if (recView == 3) drawRecCard(); else if (recView == 4) drawRecSide(); else if (recView == 5) drawRecZoom(); else drawRecLibrary();
}
// a tap on the recipes page (act = HA_REC0 + RA_...)
void recipeAction(int act) {
  int a = act - HA_REC0;
  if (a >= RA_CAT0 && a < RA_CAT0 + 8) { recCat = a - RA_CAT0; recPage = 0; return; }
  if (a >= RA_TILE0 && a < RA_TILE0 + 16) {
    int idx[REC_N]; int n = recFiltered(idx), k = recPage * recPer() + a - RA_TILE0;
    if (k < n) { recSel = idx[k]; recView = 1; recDone = 0; recIngPg = 0; recScale = 1; }
    return;
  }
  if (a >= RA_ING0 && a < RA_ING0 + 16) { recDone ^= 1u << (a - RA_ING0); return; }
  if (a >= RA_SCALE0 && a < RA_SCALE0 + 3) { recScale = a - RA_SCALE0; return; }
  switch (a) {
    case RA_BACK: recView = recView == 3 ? 1 : 0; break;
    case RA_TABREC: recView = 1; break;
    case RA_TABCARD: recView = 3; break;
    case RA_COOK: recView = 2; recStep = 0; break;
    case RA_NEXT: if (recStep + 1 < REC_LIST[recSel].ns) recStep++; else recView = 1; break;
    case RA_PREV: if (recStep > 0) recStep--; else recView = 1; break;
    case RA_INGMORE: {                                           // next screenful of ingredients, then back to the top
      const Recipe& R = REC_LIST[recSel]; int per = (TAB_Y - 6 - 175 - 36) / 38;
      recIngPg = recIngPg + per < R.ni ? recIngPg + per : 0; break;
    }
    case RA_ZOOMF: if (recView != 5) recZoomFrom = recView; recCardSide = 0; recView = 5; break;
    case RA_ZOOMB: if (recView != 5) recZoomFrom = recView; recCardSide = 1; recView = 5; break;
    case RA_ZCLOSE: recView = recZoomFrom; break;
    case RA_PGUP: if (recPage > 0) recPage--; break;
    case RA_PGDN: recPage++; break;
  }
}
#endif
