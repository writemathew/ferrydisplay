// Screen brightness for boards with a backlight (BOARD_BACKLIGHT): daytime level, night dim (from the sun
// times or set hours), optional sleep (backlight off), and tap to wake. The first tap on a dimmed screen
// only wakes it; it doesn't change pages. Settings are on the phone settings page.
uint8_t cfgBlDay = 100, cfgBlNight = 15, cfgBlMode = 1, cfgBlWake = 60, cfgBlSleep = 0;
String cfgBlFrom = "21:00", cfgBlTo = "06:30", cfgSlFrom = "23:00", cfgSlTo = "06:00";   // night / sleep hours

#if BOARD_BACKLIGHT
static int blNow = -1;                 // level sent to the panel
static uint32_t blWakeUntil = 0, blStepMs = 0;

static int hhmm(const String& s) { return s.length() >= 5 ? s.substring(0, 2).toInt() * 60 + s.substring(3, 5).toInt() : -1; }
static bool inWindow(int m, int from, int to) {          // minutes of the day; window may wrap past midnight
  if (from < 0 || to < 0 || from == to) return false;
  return from < to ? (m >= from && m < to) : (m >= from || m < to);
}
#if BOARD_RECIPES
extern int recView;                                       // znative_recipes.ino
#endif
int blTarget() {
  if (millis() < blWakeUntil) return cfgBlDay;
#if BOARD_RECIPES
  if (page == 11 && recView == 2) return cfgBlDay;         // cooking: no night dim or sleep (RECIPES.md)
#endif
  time_t t = time(nullptr); if (t < 1700000000) return cfgBlDay;   // clock not set yet
  struct tm lt; localtime_r(&t, &lt);
  int m = lt.tm_hour * 60 + lt.tm_min;
  if (cfgBlSleep && inWindow(m, hhmm(cfgSlFrom), hhmm(cfgSlTo))) return 0;
  bool night = false;
  if (cfgBlMode == 1) { int r, s; sunTimes(lt, r, s); night = m < r || m >= s + 60; }   // an hour after sunset to sunrise
  else if (cfgBlMode == 2) night = inWindow(m, hhmm(cfgBlFrom), hhmm(cfgBlTo));
  return night ? min(cfgBlNight, cfgBlDay) : cfgBlDay;
}
// Called on every new touch. Returns true when the screen was dimmed or dark: the touch only wakes it.
bool blTouch() {
  bool dimmed = blNow >= 0 && blNow < cfgBlDay - 2;
  blWakeUntil = millis() + (uint32_t)cfgBlWake * 1000;
  return dimmed;
}
// Fades toward the target: about 1 s from full to night level, quicker going up.
void blPoll() {
  if (millis() - blStepMs < 15) return;
  blStepMs = millis();
  int tgt = constrain(blTarget(), 0, 100);
  if (blNow < 0) { blNow = tgt; boardBacklight(blNow); return; }
  if (blNow == tgt) return;
  int step = tgt > blNow ? 4 : 1;
  blNow = tgt > blNow ? min(tgt, blNow + step) : max(tgt, blNow - step);
  boardBacklight(blNow);
}
#else
bool blTouch() { return false; }
void blPoll() {}
#endif
