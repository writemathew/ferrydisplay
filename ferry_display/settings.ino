// Persistent settings (page order, enabled pages, home route) in flash via Preferences.
// Later the phone setup page writes the same keys (WiFi, location, API keys join them).

void defaultSettings() {
  for (int i = 0; i < NPG; i++) pgOrder[i] = i;
  pgMask = DEFAULT_MASK;
  retireOlderPages();
  routeSel = 0;
}

void loadSettings() {
  Preferences p; p.begin("disp", false);
  uint8_t ord[16]; size_t len = p.getBytesLength("order");
  bool ok = len > 0 && len <= 16 && p.getBytes("order", ord, len) == len;
  int savedN = (int)p.getUInt("npg", ok ? (uint32_t)len : (uint32_t)NPG);   // how many pages the saving firmware had
  uint16_t mask = (uint16_t)p.getUInt("mask", DEFAULT_MASK);
  routeSel = (int)p.getUInt("route", 0);
  p.end();
  defaultSettings();
  if (ok) {                              // keep the saved order; pages added by newer firmware go at the end
    bool seen[16] = {false}; int n = 0; uint8_t res[16];
    for (size_t i = 0; i < len; i++) if (ord[i] < NPG && !seen[ord[i]]) { seen[ord[i]] = true; res[n++] = ord[i]; }
    for (int i = 0; i < NPG; i++) if (!seen[i]) res[n++] = i;
    for (int i = 0; i < NPG; i++) pgOrder[i] = res[i];
  }
  if (savedN < NPG) mask |= DEFAULT_MASK & ~((1u << savedN) - 1);   // new pages start in their default on/off state
  if (mask & ((1 << NPG) - 1)) pgMask = mask & ((1 << NPG) - 1);
  if (routeSel < 0 || routeSel >= NROUTES) routeSel = 0;
  retireOlderPages();
}

// The older astro pages (Sky now, Week ahead, Today detailed) are retired (Mat, 2026-12-18): always off, listed
// nowhere, kept at the end of the order. Their code stays as a rollback; set .legacy false to bring one back.

void retireOlderPages() {
  uint8_t res[NPG]; int n = 0;
  for (int i = 0; i < NPG; i++) if (!PAGES[pgOrder[i]].legacy) res[n++] = pgOrder[i];
  NPG_LIVE = n;
  for (int i = 0; i < NPG; i++) if (PAGES[pgOrder[i]].legacy) res[n++] = pgOrder[i];
  for (int i = 0; i < NPG; i++) { pgOrder[i] = res[i]; if (PAGES[i].legacy) pgMask &= ~(1 << i); }
}

void saveSettings() {
  Preferences p; p.begin("disp", false);
  p.putBytes("order", pgOrder, NPG);
  p.putUInt("npg", NPG);
  p.putUInt("mask", pgMask);
  p.putUInt("route", routeSel);
  p.end();
}

bool pageOn(int pageIdx) { return !PAGES[pageIdx].legacy && (pgMask & (1 << pageIdx)); }

// Position of 'pageIdx' in the order list, then the next/previous enabled page from there.
int stepPage(int pageIdx, int dir) {
  int pos = 0;
  for (int i = 0; i < NPG; i++) if (pgOrder[i] == pageIdx) pos = i;
  for (int n = 1; n <= NPG; n++) {
    int q = pgOrder[((pos + dir * n) % NPG + NPG) % NPG];
    if (pageOn(q)) return q;
  }
  return pageIdx;
}
int firstPage() {
  for (int i = 0; i < NPG; i++) if (pageOn(pgOrder[i])) return pgOrder[i];
  return 0;
}
