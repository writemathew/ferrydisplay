// (named z... so the IDE puts it after znative_pages.ino, whose drawing helpers it uses)
// Recipes page for the 10.1" board (BOARD_RECIPES), look A (navy, matches the 5" pages). Mat, 2026-12-13.
// Views: library (category chips + recipe tiles), recipe (ingredients with 1/2x 1x 2x, method), card
// (as written; the scan shows here once card photos are on the TF card), cooking (one step at a time).
// Data: recipes_data.h sample set; real recipes will come from recipe.json files (RECIPES.md).
#if BOARD_NATIVE && BOARD_RECIPES
#include "recipes_data.h"
int recView = 0, recCat = 0, recSel = 0, recScale = 1, recStep = 0, recPage = 0; uint32_t recDone = 0;
enum { RA_CAT0 = 0, RA_TILE0 = 8, RA_BACK = 24, RA_SCALE0 = 25, RA_COOK = 28, RA_NEXT = 29, RA_PREV = 30, RA_TABREC = 31, RA_TABCARD = 32,
       RA_ING0 = 33, RA_PGUP = 50, RA_PGDN = 51 };
String recipesSig() { return String(recView) + recCat + recSel + recScale + recStep + recPage + String(recDone) + clockSig(30); }
void drawRecipesA() {}                                         // no 400x300 version: native only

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
static void pill(int x, int y, int w, int h, const String& t, bool on, int act) {
  NC.rrect(x, y, w, h, h / 2, on ? C_ACCENT : C_CHIP);
  NC.text(x + w / 2, y + h / 2 + 6, t, NF_S17, on ? C_BAR : C_SOFT, 'm');
  hit(x - 2, y - 4, w + 4, h + 8, HA_REC0 + act);
}
static void recHeaderRow(const String& title, const String& sub, bool tabs) {
  NC.rrect(16, 52, 52, 52, 26, C_CHIP);                         // back to all recipes
  NC.line(46, 66, 36, 78, 2.6f, C_TEXT); NC.line(36, 78, 46, 90, 2.6f, C_TEXT);
  hit(8, 46, 70, 66, HA_REC0 + RA_BACK);
  NC.text(84, 80, fitN(title, NF_Q32, tabs ? SW - 420 : SW - 110), NF_Q32, C_TEXT);
  NC.text(84, 101, sub, NF_R16, C_DIM);
  if (tabs) {                                                    // RECIPE | ORIGINAL CARD
    const int TX = SW - 316, TW = 300; NC.rrect(TX, 54, TW, 48, 24, C_CHIP);
    NC.rrect(TX + (recView == 3 ? 130 : 4), 58, recView == 3 ? 166 : 122, 40, 20, C_ACCENT);
    NC.text(TX + 65, 83, "RECIPE", NF_S14, recView == 3 ? C_SOFT : C_BAR, 'm', 1);
    NC.text(TX + 213, 83, "ORIGINAL CARD", NF_S14, recView == 3 ? C_BAR : C_SOFT, 'm', 1);
    hit(TX, 48, 128, 60, HA_REC0 + RA_TABREC); hit(TX + 128, 48, TW - 128, 60, HA_REC0 + RA_TABCARD);
  }
  NC.hline(0, SW, 116, C_RULE);
}

static void drawRecLibrary() {
  header(String("RECIPES  \xC2\xB7  ") + REC_N + " CARDS");
  int x = 16; const int CY = 54, CH = 44;                         // category chips
  for (int c = 0; c < 8; c++) {
    int w = NC.width(NF_S17, REC_CATS[c]) + 34;
    pill(x, CY, w, CH, REC_CATS[c], c == recCat, RA_CAT0 + c); x += w + 8;
  }
  int idx[REC_N], n = 0; for (int i = 0; i < REC_N; i++) if (recCat == 0 || REC_LIST[i].cat == recCat) idx[n++] = i;
  const int COLS = 4, ROWS = 3, PER = COLS * ROWS, GY = CY + CH + 14, GH = TAB_Y - GY - 14, GX = 16, GW = SW - 32 - 56;
  int pages = max(1, (n + PER - 1) / PER); if (recPage >= pages) recPage = pages - 1;
  const int TWd = (GW - (COLS - 1) * 12) / COLS, THt = (GH - (ROWS - 1) * 12) / ROWS;
  for (int k = 0; k < PER && recPage * PER + k < n; k++) {
    int i = idx[recPage * PER + k], tx = GX + (k % COLS) * (TWd + 12), ty = GY + (k / COLS) * (THt + 12);
    const RecipeTitle& R = REC_LIST[i]; bool full = i == 0;
    NC.rrect(tx, ty, TWd, THt, 10, full ? C_SEL : C_CHIP);
    String L[2]; int nl = wrapN(R.title, NF_S24, TWd - 32, L, 2); if (nl < 0) { nl = 1; L[0] = fitN(R.title, NF_S24, TWd - 32); }
    for (int j = 0; j < nl; j++) NC.text(tx + 16, ty + 36 + j * 30, L[j], NF_S24, C_TEXT);
    String sub = String(REC_CATS[R.cat]) + (strlen(R.from) ? String("  \xC2\xB7  ") + R.from : String(""));
    NC.text(tx + 16, ty + THt - 16, fitN(sub, NF_R16, TWd - 32), NF_R16, C_DIM);
    if (R.flag) { const char* f = R.flag == 1 ? "KEEPSAKE ONLY" : "CARD INCOMPLETE"; int fw = NC.width(NF_L12, f, 1) + 16;   // own line, above the category
      NC.rrect(tx + 16, ty + THt - 64, fw, 22, 6, C_BAR); NC.text(tx + 16 + fw / 2, ty + THt - 48, f, NF_L12, C_LATE2, 'm', 1); }
    hit(tx, ty, TWd, THt, HA_REC0 + RA_TILE0 + k);
  }
  // page rail on the right: up / down when the set runs past one screen
  const int RX = SW - 60;
  NC.rrect(RX, GY, 44, GH, 22, C_BAR);
  NC.text(RX + 22, GY + 38, "\xE2\x86\x91", NF_M22, recPage > 0 ? C_TEXT : C_FAINT, 'm');
  NC.text(RX + 22, GY + GH / 2 + 6, String(recPage + 1) + "/" + pages, NF_S14, C_DIM, 'm');
  NC.text(RX + 22, GY + GH - 22, "\xE2\x86\x93", NF_M22, recPage + 1 < pages ? C_TEXT : C_FAINT, 'm');
  hit(RX - 6, GY, 56, GH / 2, HA_REC0 + RA_PGUP); hit(RX - 6, GY + GH / 2, 56, GH / 2, HA_REC0 + RA_PGDN);
}

static void drawRecRecipe() {
  const float F[3] = {0.5f, 1, 2};
  recHeaderRow(REC_LIST[recSel].title, String("Barb's card  \xC2\xB7  bakes 15 min  \xC2\xB7  not yet checked against the card"), true);
  const int LW = 400, Y0 = 117;
  NC.vline(LW, Y0, TAB_Y, C_RULE);
  label(20, Y0 + 30, "INGREDIENTS");
  const char* SL[3] = {"\xC2\xBD\xC3\x97", "1\xC3\x97", "2\xC3\x97"};
  for (int k = 0; k < 3; k++) pill(LW - 20 - (3 - k) * 62 + 6, Y0 + 10, 56, 40, SL[k], k == recScale, RA_SCALE0 + k);
  int y = Y0 + 58; const int RH = min(46, (TAB_Y - y - 8) / REC0_NI);
  for (int i = 0; i < REC0_NI; i++) {
    const RecIng& g = REC0_ING[i]; bool done = recDone >> i & 1; uint16_t c = done ? C_FAINT : C_TEXT;
    String a = g.qty > 0 ? qtyStr(g.qty * F[recScale]) + " " + g.unit : String("");
    int aw = NC.text(20, y + 30, a, NF_S17, c);
    if (strlen(g.grams) && recScale == 1) NC.text(20 + aw + 6, y + 30, g.grams, NF_R13, C_DIM);
    int iw = NC.text(164, y + 30, fitN(g.item, NF_R16, LW - 184), NF_R16, c);
    if (done) NC.fill(164, y + 24, iw, 2, C_FAINT);
    NC.hline(20, LW - 20, y + RH - 1, C_CHIP);
    hit(10, y, LW - 20, RH, HA_REC0 + RA_ING0 + i);              // tap = ticked off
    y += RH;
  }
  // method
  const int MX = LW + 28, MW = SW - LW - 56; int my = Y0 + 44;
  for (int s = 0; s < REC0_NS; s++) {
    NC.text(MX, my, String(s + 1), NF_S24, C_ACCENT);
    String L[3]; int nl = max(1, wrapN(REC0_STEPS[s].text, NF_M22, MW - 40, L, 3));
    for (int j = 0; j < nl; j++) NC.text(MX + 34, my + j * 30, L[j], NF_M22, C_TEXT);
    if (REC0_STEPS[s].timerMin) { int tw = NC.width(NF_S14, "15 MIN TIMER", 1) + 20; NC.rrect(MX + 34, my + nl * 30 - 14, tw, 26, 13, C_CHIP); NC.text(MX + 34 + tw / 2, my + nl * 30 + 4, String(REC0_STEPS[s].timerMin) + " MIN TIMER", NF_S14, C_SUN, 'm', 1); nl++; }
    my += nl * 30 + 14;
  }
  NC.text(MX, TAB_Y - 92, fitN(REC0_CHANGES, NF_R13, MW), NF_R13, C_FAINT);
  NC.rrect(MX, TAB_Y - 72, MW, 58, 29, C_SUN);
  NC.text(MX + MW / 2, TAB_Y - 36, "START COOKING", NF_S17, C_DARKTX, 'm', 2);
  hit(MX, TAB_Y - 76, MW, 66, HA_REC0 + RA_COOK);
}

static void drawRecCard() {
  recHeaderRow(REC_LIST[recSel].title, "As written on the card, word for word", true);
  const int CX = 24, CY = 132, CW = SW - 48 - 300, CHh = TAB_Y - CY - 16;
  const uint16_t PAPER = NB_RGB(0xF4, 0xEE, 0xDE), INK = NB_RGB(0x2A, 0x2A, 0x3A);
  NC.rrect(CX, CY, CW, CHh, 8, PAPER);
  for (int y = CY + 66; y < CY + CHh - 10; y += 28) NC.hline(CX + 16, CX + CW - 16, y, NB_RGB(0xC9, 0xD8, 0xE8));   // index-card lines
  NC.hline(CX + 16, CX + CW - 16, CY + 40, NB_RGB(0xE0, 0x9A, 0x9A));
  String src = REC0_AS_WRITTEN, line; int y = CY + 34, nlines = 0;
  for (unsigned i = 0; i <= src.length() && y < CY + CHh - 8; i++) {
    char ch = i < src.length() ? src.charAt(i) : '\n';
    if (ch != '\n') { line += ch; continue; }
    String L[4]; int nl = line.length() ? wrapN(line, NF_Q22, CW - 48, L, 4) : 0;
    for (int j = 0; j < max(0, nl) && y < CY + CHh - 8; j++) { NC.text(CX + 24, y, L[j], NF_Q22, INK); y += 28; nlines++; }
    if (!line.length()) y += 14;
    line = "";
  }
  const int SX = CX + CW + 24, SWd = SW - SX - 24;                // side note
  label(SX, CY + 18, "THE SCAN");
  String note[6]; int nn = wrapN("A photo of the card, front and back, shows here once the card photos are on the TF card. Until then this is the transcript.", NF_R16, SWd, note, 6);
  for (int j = 0; j < max(0, nn); j++) NC.text(SX, CY + 48 + j * 22, note[j], NF_R16, C_SOFT);
  label(SX, CY + 200, "CHECKED BY");
  NC.text(SX, CY + 228, "Nobody yet", NF_M18, C_LATE2);
}

static void drawRecCook() {
  const RecStep& S = REC0_STEPS[recStep];
 header(upper(String(REC_LIST[recSel].title)) + "  \xC2\xB7  STEP " + (recStep + 1) + " OF " + REC0_NS);
  String L[5]; int nl = max(1, wrapN(S.text, NF_Q32, SW - 80, L, 5));
  int y = 120; for (int j = 0; j < nl; j++) { NC.text(40, y, L[j], NF_Q32, C_TEXT); y += 46; }
  if (strlen(S.need)) { String N[3]; int nn = max(1, wrapN(S.need, NF_M22, SW - 80, N, 3)); for (int j = 0; j < nn; j++) NC.text(40, y + 30 + j * 32, N[j], NF_M22, C_SUN); }
  if (S.timerMin) { NC.rrect(40, y + 20, 220, 48, 24, C_CHIP); NC.text(150, y + 52, String("START ") + S.timerMin + " MIN TIMER", NF_S14, C_SUN, 'm', 1); }
  for (int k = 0; k < REC0_NS; k++) NC.disc(SW / 2 - (REC0_NS - 1) * 10 + k * 20, TAB_Y - 120, k == recStep ? 6 : 4, k == recStep ? C_ACCENT : C_FAINT);
  const int BY = TAB_Y - 96, BH = 80;
  NC.rrect(40, BY, 260, BH, BH / 2, C_CHIP); NC.text(170, BY + 48, recStep ? "BACK" : "FULL RECIPE", NF_S17, C_SOFT, 'm', 2);
  hit(30, BY - 6, 280, BH + 12, HA_REC0 + RA_PREV);
  NC.rrect(320, BY, SW - 360, BH, BH / 2, C_ACCENT);
  NC.text(320 + (SW - 360) / 2, BY + 48, recStep + 1 < REC0_NS ? "NEXT STEP" : "DONE", NF_S17, C_BAR, 'm', 2);
  hit(310, BY - 6, SW - 340, BH + 12, HA_REC0 + RA_NEXT);
}

void drawRecipesN() {
  if (recView == 1) drawRecRecipe(); else if (recView == 2) drawRecCook(); else if (recView == 3) drawRecCard(); else drawRecLibrary();
}
// a tap on the recipes page (act = HA_REC0 + RA_...)
void recipeAction(int act) {
  int a = act - HA_REC0;
  if (a >= RA_CAT0 && a < RA_CAT0 + 8) { recCat = a - RA_CAT0; recPage = 0; return; }
  if (a >= RA_TILE0 && a < RA_TILE0 + 16) {
    int idx[REC_N], n = 0; for (int i = 0; i < REC_N; i++) if (recCat == 0 || REC_LIST[i].cat == recCat) idx[n++] = i;
    int k = recPage * 12 + a - RA_TILE0; if (k < n && idx[k] == 0) { recSel = 0; recView = 1; recDone = 0; }   // only the sample recipe has its text so far
    return;
  }
  if (a >= RA_ING0 && a < RA_ING0 + 16) { recDone ^= 1u << (a - RA_ING0); return; }
  if (a >= RA_SCALE0 && a < RA_SCALE0 + 3) { recScale = a - RA_SCALE0; return; }
  switch (a) {
    case RA_BACK: recView = recView == 3 ? 1 : 0; break;
    case RA_TABREC: recView = 1; break;
    case RA_TABCARD: recView = 3; break;
    case RA_COOK: recView = 2; recStep = 0; break;
    case RA_NEXT: if (recStep + 1 < REC0_NS) recStep++; else recView = 1; break;
    case RA_PREV: if (recStep > 0) recStep--; else recView = 1; break;
    case RA_PGUP: if (recPage > 0) recPage--; break;
    case RA_PGDN: recPage++; break;
  }
}
#endif
