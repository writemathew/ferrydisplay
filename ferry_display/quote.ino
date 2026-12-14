// Quote of the day (Mat, 2026-12-03). One quote per day, no repeats until the whole list has been shown.
// The quote is shown with its author (the OK reveal was dropped 2026-12-04).
// MENU (top) = "Motivate me", EXIT (bottom right) = "Demotivate me": swaps in a motivating or bleak quote
// (QUOTE_MOOD, sorted 2026-12-04), one swap per day, kept across restarts.
// The list lives in quotes_private.h (generated from Mat's own file by tools/genquotes.py, kept out of the
// public repo by .gitignore). Without it the page uses a few public-domain lines.

#if __has_include("quotes_private.h")
#include "quotes_private.h"
#else
const int QUOTE_N = 3;
const char* const QUOTE_AUTHORS[] = {"Henry David Thoreau", "Ralph Waldo Emerson", "Heraclitus"};
const uint8_t QUOTE_AUTHOR[QUOTE_N] = {0, 1, 2};
const uint8_t QUOTE_MOOD[QUOTE_N] = {1, 1, 1};
const char* const QUOTES[QUOTE_N] = {
  "Rather than love, than money, than fame, give me truth.",
  "Adopt the pace of nature: her secret is patience.",
  "No man ever steps in the same river twice.",
};
#endif

long quoteRevealDay = -1;
long quoteSwapDay = -1; int quoteSwapIdx = 0; int quoteSwapMood = 1;   // today's one swap, saved in Preferences

void loadQuoteSwap() {
  Preferences p; p.begin("cfg", true);
  quoteSwapDay = p.getInt("qday", -1); quoteSwapIdx = p.getInt("qidx", 0); quoteSwapMood = p.getUChar("qmood", 1); p.end();
}
// Swap today's quote for a random motivating (mood 1) or demotivating (mood 0) one. Returns false if already used today.
bool quoteSwap(int mood) {
  long day = localDayNumber();
  if (day == quoteSwapDay) return false;
  int cur = quoteIndexForDay(day), n = 0;
  for (int i = 0; i < QUOTE_N; i++) if (QUOTE_MOOD[i] == mood && i != cur) n++;
  if (n == 0) return false;
  int pick = (int)(esp_random() % n);
  for (int i = 0; i < QUOTE_N; i++) if (QUOTE_MOOD[i] == mood && i != cur && pick-- == 0) { quoteSwapIdx = i; break; }
  quoteSwapDay = day; quoteSwapMood = mood;
  Preferences p; p.begin("cfg", false); p.putInt("qday", (int)day); p.putInt("qidx", quoteSwapIdx); p.putUChar("qmood", mood); p.end();
  return true;
}
int quoteToday(long day) { return day == quoteSwapDay ? quoteSwapIdx : quoteIndexForDay(day); }
// Small arrows pointing at the hardware buttons
void arrowUp(int cx, int y) { display.fillTriangle(cx - 4, y + 4, cx + 4, y + 4, cx, y, BLK); }
void arrowRight(int x, int cy) { display.fillTriangle(x, cy - 4, x, cy + 4, x + 4, cy, BLK); }

long localDayNumber() {
  struct tm lt; if (!getLocalTime(&lt, 100)) return 0;
  return daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
}
static long gcdl(long a, long b) { while (b) { long t = a % b; a = b; b = t; } return a; }
// Day -> quote index. Each run through the list is a different shuffle (a*k + b mod N), so nothing repeats
// until every quote has been shown, and the pick only depends on the date (survives restarts).
int quoteIndexForDay(long day) {
  if (QUOTE_N <= 1) return 0;
  if (day < 0) day = -day;
  long cyc = day / QUOTE_N, k = day % QUOTE_N;
  static const long A[8] = {97, 123, 151, 211, 233, 271, 301, 337};
  long a = A[cyc % 8] % QUOTE_N; if (a == 0) a = 1;
  while (gcdl(a, QUOTE_N) != 1) a++;
  long b = (cyc * 37 + 11) % QUOTE_N;
  return (int)((a * k + b) % QUOTE_N);
}

// Word-wrap into at most maxLines lines of width w. Returns the number of lines, or -1 if it doesn't fit.
int wrapQuote(const String& s, const Fnt& F, int w, String* out, int maxLines) {
  int n = 0; String line = "", word = "";
  String t = s + " ";
  for (unsigned i = 0; i < t.length(); i++) {
    char c = t.charAt(i);
    if (c != ' ') { word += c; continue; }
    if (!word.length()) continue;
    if (tw(F, word) > w) return -1;                       // a single word wider than the column
    String cand = line.length() ? line + " " + word : word;
    if (tw(F, cand) <= w) line = cand;
    else { if (n >= maxLines) return -1; out[n++] = line; line = word; }
    word = "";
  }
  if (line.length()) { if (n >= maxLines) return -1; out[n++] = line; }
  return n;
}

void drawQuote() {
  long day = localDayNumber();
  quoteReveal = true;                              // author always shown (Mat, 2026-12-04: keep it simple)
  int idx = quoteToday(day);
  String q = QUOTES[idx];

  struct tm lt; getLocalTime(&lt, 100); char db[20]; strftime(db, sizeof db, "%a %d %b", &lt);
  // MENU and EXIT are on the right edge (MENU near the top, EXIT near the bottom). Their labels sit on the
  // header and footer rules, which stop short of the words, with arrows pointing at the buttons.
  bool swapped = day == quoteSwapDay;
  int topY = 34;
  const int HR = 23;                               // header rule (was 19; Mat: a bit lower)
#if !BOARD_NATIVE
  if (navInside) { hdrA("QUOTE", ""); swapped = true; }   // inside: UP / DOWN swap (2026-12-14)
  else { tx(12, 7, String("QUOTE OF THE DAY  ") + DOT + "  " + upper(String(db)), F_LAB, 'l', 1);
    if (day != quoteSwapDay) { int w = tw(F_LAB, BTN_MENU "  MORE", 1); tx(389 - w, HR - 7, BTN_MENU "  MORE", F_LAB, 'l', 1); hline(12, 390 - w - 8, HR); } else hline(12, 388, HR); }
  if (false)
#else
  tx(12, 7, String("QUOTE OF THE DAY  ") + DOT + "  " + upper(String(db)), F_LAB, 'l', 1);
#endif
  if (swapped || !QUOTE_EDGE_LABELS) hline(12, 388, HR);
  else { int w = tw(F_LAB, "MOTIVATE ME", 1); tx(389 - w, HR - 7, "MOTIVATE ME", F_LAB, 'l', 1); arrowRight(395, HR); hline(12, 390 - w - 8, HR); }

  // type size by length, stepping down until it fits (short ~30 chars, medium ~70); long quotes start at 20 px
  // and only drop to 17 or 14 px if they don't fit (2026-12-03: Mat wanted long quotes bigger)
  const Fnt* tiers[5] = {&F_Q44, &F_T30, &F_T20, &F_T17, &F_T14};
  int start = q.length() <= 30 ? 0 : q.length() <= 70 ? 1 : 2;
  const int W = 372, BOT = 264; int TOP = topY;
  int areaH = BOT - TOP - 30;            // always leave room for the author line, so the size doesn't jump on OK
  String lines[16]; int n = -1; const Fnt* F = tiers[4]; int lh = 14;
  for (int t = start; t < 5; t++) {
    const Fnt& f = *tiers[t];
    int h = f.px <= 17 ? f.px + 4 : f.px * 6 / 5;           // line spacing
    int m = wrapQuote(q, f, W, lines, 16);
    if (m > 0 && m * h <= areaH) { n = m; F = tiers[t]; lh = h; break; }
  }
  if (n < 0) { n = wrapQuote(q, F_T14, W, lines, 16); F = &F_T14; lh = 17; if (n < 0) n = 0; }

  int blockH = n * lh + (quoteReveal ? 30 : 0);
  int y = TOP + (BOT - TOP - blockH) / 2;
  for (int i = 0; i < n; i++) { tx(200, y + (lh - F->px) / 2, lines[i], *F, 'm'); y += lh; }
  if (quoteReveal) {
    hline(188, 212, y + 13);
    tx(200, y + 21, upper(String(QUOTE_AUTHORS[QUOTE_AUTHOR[idx]])), F_LAB, 'm', 2);
  }

  tx(12, 280, String("NO. ") + (idx + 1), F_LAB, 'l', 1);
  if (!BOARD_NATIVE && navInside && day != quoteSwapDay) { hline(12, 388, 272); tx(388, 280, "ONE SWAP A DAY", F_LAB, 'r', 1); }
  else if (!BOARD_NATIVE && day != quoteSwapDay) hline(12, 388, 272);
  else if (!swapped && QUOTE_EDGE_LABELS) { int w = tw(F_LAB, "DEMOTIVATE ME", 1); tx(389 - w, 265, "DEMOTIVATE ME", F_LAB, 'l', 1); arrowRight(395, 272); hline(12, 390 - w - 8, 272); }
  else if (!swapped) { hline(12, 388, 272); tx(388, 280, HINT_QUOTE, F_LAB, 'r', 1); }   // boards without edge labels
  else { hline(12, 388, 272); tx(388, 280, quoteSwapMood ? "MOTIVATED. ONE A DAY" : "DEMOTIVATED. ONE A DAY", F_LAB, 'r', 1); }
}

String quoteSig() { long d = localDayNumber(); return String(d) + String(cfgDark) + (d == quoteSwapDay ? String(quoteSwapIdx) : String("")); }
