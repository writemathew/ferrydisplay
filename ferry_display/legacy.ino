// Helpers used by the older (legacy) pages.
void thickLine(int x0, int y0, int x1, int y1, uint16_t c) {
  display.drawLine(x0, y0, x1, y1, c);
  display.drawLine(x0 + 1, y0, x1 + 1, y1, c);
  display.drawLine(x0, y0 + 1, x1, y1 + 1, c);
}

int textWidth(const String& s) {
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  return w;
}

void chip(int x, int y, const String& label, bool alignRight) {
  display.setFont(&FreeSansBold9pt7b);
  int w = textWidth(label) + 10, h = 18;
  if (alignRight) x -= w;
  display.fillRect(x, y, w, h, GxEPD_WHITE);
  display.drawRect(x, y, w, h, GxEPD_BLACK);
  display.drawRect(x + 1, y + 1, w - 2, h - 2, GxEPD_BLACK);
  display.setCursor(x + 5, y + 14);
  display.print(label);
}

void drawClockChip(bool ok) {
  struct tm now; char clock[16] = "--:--";
  if (getLocalTime(&now, 100)) {
    const char* days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    int h12 = now.tm_hour % 12; if (h12 == 0) h12 = 12;
    snprintf(clock, sizeof clock, "%s %d:%02d", days[now.tm_wday], h12, now.tm_min);
  }
  chip(392, 8, ok ? String(clock) : String("NO DATA"), true);
}
