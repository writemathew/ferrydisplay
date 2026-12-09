// Calendar: reads a Google Calendar (or any) "secret address in iCal format" link, streamed so a multi-MB file never
// has to fit in memory. Keeps the next 16 events in the next 14 days. Times are kept as local wall-clock seconds.
// Recurring events: DAILY / WEEKLY (BYDAY) / MONTHLY (same day number) / YEARLY with INTERVAL, UNTIL and EXDATE.
// Not handled: monthly "second Tuesday" rules, COUNT limits, edited single occurrences (RECURRENCE-ID).

// ---------- date helpers (proleptic Gregorian, days since 1970-01-01) ----------
long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + doe - 719468L;
}
void civilFromDays(long z, int& y, int& m, int& d) {
  z += 719468;
  long era = (z >= 0 ? z : z - 146096) / 146097;
  long doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long yy = yoe + era * 400;
  long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  long mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = yy + (m <= 2);
}
int weekdayFromDays(long z) { return (int)(((z + 4) % 7 + 7) % 7); }   // 0 = Sunday
int daysInMonth(int y, int m) {
  static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) ? 29 : dm[m - 1];
}
// UTC epoch seconds -> local wall-clock seconds on the same scale (days * 86400 + time of day)
long localWall(time_t utc) {
  struct tm lt; localtime_r(&utc, &lt);
  return daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400L + lt.tm_hour * 3600L + lt.tm_min * 60L + lt.tm_sec;
}
long nowWall() { return localWall(time(nullptr)); }

// ---------- parsing ----------
static IcsEvt ev;
static bool inEvt = false;

// "20261130T183000Z" | "20261130T183000" | "20261130" -> wall seconds; allDay set for date-only
long parseIcsTime(const String& v, bool& allDay) {
  allDay = v.length() == 8;
  if (v.length() < 8) return -1;
  int y = v.substring(0, 4).toInt(), m = v.substring(4, 6).toInt(), d = v.substring(6, 8).toInt();
  long days = daysFromCivil(y, m, d);
  if (allDay) return days * 86400L;
  int hh = v.substring(9, 11).toInt(), mi = v.substring(11, 13).toInt(), ss = v.substring(13, 15).toInt();
  long secs = days * 86400L + hh * 3600L + mi * 60L + ss;
  if (v.endsWith("Z")) return localWall((time_t)secs);         // UTC -> local
  return secs;                                                  // floating or TZID: taken as local time
}
String icsUnescape(String s) {
  s.replace("\\n", " "); s.replace("\\N", " "); s.replace("\\,", ","); s.replace("\;", ";"); s.replace("\\\\", "\\");
  String o; for (unsigned i = 0; i < s.length() && o.length() < 35; i++) { char c = s.charAt(i); if ((uint8_t)c >= 32 && (uint8_t)c < 127) o += c; }
  return o;
}
String rruleGet(const String& r, const char* key) {
  String pat = String(key) + "=";
  int k = r.indexOf(pat); if (k < 0) return "";
  if (k > 0 && r.charAt(k - 1) != ';') return "";
  int e = r.indexOf(';', k); return r.substring(k + pat.length(), e < 0 ? r.length() : e);
}

void addCal(long t, bool allDay, const String& title) {
  long now = nowWall();
  if (!allDay && t < now - 1800) return;                       // already started more than 30 min ago
  if (allDay && t + 86400L <= now) return;
  int pos = nCal;
  while (pos > 0 && cal[pos - 1].t > t) pos--;
  if (pos >= 16) return;
  if (nCal < 16) nCal++;
  for (int i = nCal - 1; i > pos; i--) cal[i] = cal[i - 1];
  cal[pos].t = (time_t)t; cal[pos].allDay = allDay;
  strncpy(cal[pos].title, title.c_str(), 35); cal[pos].title[35] = 0;
}

bool occursOn(const IcsEvt& e, long d) {                       // d = day number; recurrence rule applied to the base date
  long b = e.start / 86400L;
  if (d < b) return false;
  String fr = rruleGet(e.rrule, "FREQ"), ivs = rruleGet(e.rrule, "INTERVAL"), until = rruleGet(e.rrule, "UNTIL"), byd = rruleGet(e.rrule, "BYDAY");
  int iv = ivs.length() ? max(1, (int)ivs.toInt()) : 1;
  if (until.length() >= 8) { bool ad; long u = parseIcsTime(until.substring(0, 8), ad) / 86400L; if (d > u) return false; }
  for (int i = 0; i < e.nEx; i++) if (e.ex[i] == d) return false;
  if (fr == "DAILY") return ((d - b) % iv) == 0;
  if (fr == "WEEKLY") {
    int mask = 0; const char* names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
    if (byd.length() == 0) mask = 1 << weekdayFromDays(b);
    else for (int i = 0; i < 7; i++) if (byd.indexOf(names[i]) >= 0) mask |= 1 << i;
    long wk0 = b - weekdayFromDays(b);
    return (mask & (1 << weekdayFromDays(d))) && ((((d - wk0) / 7) % iv) == 0);
  }
  int by, bm, bd, dy, dm, dd; civilFromDays(b, by, bm, bd); civilFromDays(d, dy, dm, dd);
  if (fr == "MONTHLY") return dd == bd && byd.length() == 0 && (((dy - by) * 12 + dm - bm) % iv) == 0;
  if (fr == "YEARLY") return dm == bm && dd == bd && ((dy - by) % iv) == 0;
  return false;
}

// "Little Things" stock calendar (Mat, 2026-12-08; all boards since 2026-12-09): embedded iCal (tools/gennudges.py), read with the same parser.
// Kept apart from the real calendar: no dots on the month grid; "coming up" shows today and tomorrow, a selected
// day shows its own (two weeks are loaded). Switch: phone settings.
#include "nudges_ics.h"
static bool icsNudge = false;
void loadNudges() {
  long today = nowWall() / 86400L; nNudge = 0; nudgeDay = today;
  if (!cfgNudges) return;
  icsNudge = true; inEvt = false;
  const char* p = NUDGES_ICS;
  while (*p) { const char* e = strchr(p, '\n'); if (!e) e = p + strlen(p); icsLine(String(p).substring(0, e - p)); p = *e ? e + 1 : e; }
  icsNudge = false;
  Serial.printf("little things: %d over two weeks\n", nNudge);
}
static void addNudge(long d, const String& title) {
  if (nNudge >= NUDGE_MAX) return;
  int pos = nNudge; while (pos > 0 && nudge[pos - 1].t > d * 86400L) pos--;
  for (int i = nNudge; i > pos; i--) nudge[i] = nudge[i - 1];
  nudge[pos].t = (time_t)(d * 86400L); nudge[pos].allDay = true; strncpy(nudge[pos].title, title.c_str(), 35); nudge[pos].title[35] = 0; nNudge++;
}
// Rows for the calendar list. day < 0: "coming up" (Little Things for today and tomorrow, then events, merged by
// day, suggestions first in a day). day >= 0: that day only. Shared by every board (2026-12-09).
int calItems(long day, CalItem* out, int maxN) {
  long today = nowWall() / 86400L;
  if (nudgeDay != today) loadNudges();
  int n = 0, a = 0, b = 0;
  while (n < maxN && (a < nNudge || b < nCal)) {
    bool takeN = a < nNudge && (b >= nCal || (long)(nudge[a].t / 86400L) <= (long)(cal[b].t / 86400L));
    const CalEvt* e = takeN ? &nudge[a++] : &cal[b++];
    long d = (long)(e->t / 86400L);
    if (day >= 0 ? d != day : (takeN && d > today + 1)) continue;
    out[n++] = {e, takeN};
  }
  return n;
}
bool calHasEvent(long day) { for (int i = 0; i < nCal; i++) if ((long)(cal[i].t / 86400L) == day) return true; return false; }

void finishEvent() {
  if (icsNudge) {
    if (ev.start < 0 || !ev.title.length()) return;
    long today = nowWall() / 86400L;
    for (long d = today; d < today + 14; d++) if (occursOn(ev, d)) addNudge(d, ev.title);
    return;
  }
  if (!ev.cancelled && ev.start >= 0 && ev.title.length()) {
    long today = nowWall() / 86400L;
    if (ev.rrule.length() == 0) { if (ev.start / 86400L >= today && ev.start / 86400L < today + 14) addCal(ev.start, ev.allDay, ev.title); }
    else for (long d = today; d < today + 14; d++) if (occursOn(ev, d)) addCal(d * 86400L + ev.start % 86400L, ev.allDay, ev.title);
  }
}

void icsLine(const String& line) {
  if (line == "BEGIN:VEVENT") { inEvt = true; ev.start = -1; ev.allDay = false; ev.cancelled = false; ev.title = ""; ev.rrule = ""; ev.nEx = 0; return; }
  if (line == "END:VEVENT") { if (inEvt) finishEvent(); inEvt = false; return; }
  if (!inEvt) return;
  int c = line.indexOf(':'); if (c < 0) return;
  String key = line.substring(0, c), val = line.substring(c + 1);
  int sc = key.indexOf(';'); String name = sc < 0 ? key : key.substring(0, sc);
  if (name == "DTSTART") ev.start = parseIcsTime(val, ev.allDay);
  else if (name == "SUMMARY") ev.title = icsUnescape(val);
  else if (name == "RRULE") ev.rrule = val;
  else if (name == "STATUS") ev.cancelled = val.startsWith("CANCELLED");
  else if (name == "EXDATE") {
    int p = 0;
    while (p < (int)val.length() && ev.nEx < 6) { bool ad; long t = parseIcsTime(val.substring(p, p + 8), ad); if (t >= 0) ev.ex[ev.nEx++] = t / 86400L; int q = val.indexOf(',', p); if (q < 0) break; p = q + 1; }
  }
}

bool fetchCalendar() {
  if (cfgIcal.length() == 0) return false;
  WiFiClientSecure client; client.setInsecure();               // punch list: certificate validation
  HTTPClient http; http.setTimeout(15000);
  if (!http.begin(client, cfgIcal)) return false;
  int code = http.GET();
  Serial.printf("GET ical -> %d\n", code);
  if (code != 200) { http.end(); return false; }
  nCal = 0; inEvt = false;
  auto* st = http.getStreamPtr();
  String line, pending; bool drop = false; uint32_t t0 = millis(); unsigned bytes = 0; bool aborted = false;
  while ((http.connected() || st->available()) && millis() - t0 < 60000UL) {
    if (anyKeyDown()) { aborted = true; break; }               // a button press wins: stop and retry later
    while (st->available()) {
      char ch = st->read(); bytes++;
      if (ch == '\n') {
        if (line.startsWith(" ") || line.startsWith("\t")) { if (pending.length() < 400) pending += line.substring(1); }
        else { if (pending.length()) icsLine(pending); pending = line; }
        line = ""; drop = false;
      } else if (ch != '\r' && !drop) { line += ch; if (line.length() > 300) drop = true; }
    }
    delay(1);
  }
  if (pending.length() && !aborted) icsLine(pending);
  http.end();
  Serial.printf("ical: %u bytes, %d upcoming events%s\n", bytes, nCal, aborted ? " (aborted by button)" : "");
  return !aborted;
}
