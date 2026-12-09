// Touch strips for boards without buttons (BOARD_TOUCH): dark rails either side of the page, drawn into the
// canvas margins every frame. Top half = previous / next page; bottom half = MENU (hold: page manager) and
// OK with the current page's action. MENU + OK held together 5 s = setup hotspot.
#if BOARD_TOUCH && !BOARD_NATIVE
static const char* okLabel() {
  if (managerOn) return mgrGrab ? "DROP" : "SHOW";
  switch (page) {
    case 1: return "ROUTE";
    case 3: return "HOUR";
    case 5: return "VOICE";
    case 10: return "";
    default: return "";
  }
}
static void stripLabel(int cx, int y, const char* a, const char* b) {
  tx(cx, y, a, F_LAB, 'm', 1, WHT);
  if (b && *b) tx(cx, y + 14, b, F_LAB, 'm', 1, WHT);
}
void drawTouchStrips() {
  // canvas coordinates: left rail x 0..49, right rail x 450..499 (P4Panel.ox = 0 while this runs)
  display.fillRect(0, 0, 50, 300, BLK);
  display.fillRect(450, 0, 50, 300, BLK);
  display.drawFastHLine(8, 150, 34, WHT); display.drawFastHLine(458, 150, 34, WHT);
  display.fillTriangle(17, 75, 31, 64, 31, 86, WHT);            // previous
  display.fillTriangle(483, 75, 469, 64, 469, 86, WHT);         // next
  tx(25, 96, managerOn ? "UP" : "PREV", F_LAB, 'm', 1, WHT);
  tx(475, 96, managerOn ? "DOWN" : "NEXT", F_LAB, 'm', 1, WHT);
  if (page == 10 && !managerOn) stripLabel(25, 210, "MOOD", "UP");              // quote page: MENU = motivate me
  else stripLabel(25, 210, managerOn ? "SAVE" : "MENU", managerOn ? "" : "HOLD:");
  if (!managerOn && page != 10) tx(25, 238, "PAGES", F_LAB, 'm', 1, WHT);
  if (page == 10 && !managerOn) { stripLabel(475, 210, "HOLD:", "MOOD"); tx(475, 238, "DOWN", F_LAB, 'm', 1, WHT); }   // quote: hold OK = demotivate
  else { tx(475, 210, "OK", F_T14M, 'm', 0, WHT); if (*okLabel()) tx(475, 232, okLabel(), F_LAB, 'm', 1, WHT); }
}
#endif
