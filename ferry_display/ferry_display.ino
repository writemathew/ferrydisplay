// Household display on the CrowPanel 4.2" e-paper (UC8276C, 400x300, 1-bit). Style A ("Gallery"), 2026-11-30.
//
// Pages (page manager: hold MENU 1.2 s to switch pages on/off and reorder them):
//   0 Ferry map (Seattle-Bainbridge)   1 Sailings (route picker, OK)   2 Weather   3 Kitsap rain & cloud (OK = hour)
//   4 Calendar (iCal link)             5 Horoscope (owner's sign, computed on the display; OK = next voice)   6 Tides, sun & moon
//   7 Sky now, 8 Week ahead, 9 Today (detailed)   <- older pages, off by default (they do their own full refresh)
// Buttons: NEXT/PREV = page, MENU = first page (hold = page manager), OK = page action, EXIT = leave manager.
// Page changes use partial refresh (no flash). The ghost-clearing full refresh never happens on a button press:
// it waits until the buttons have been quiet for CLEAN_IDLE_MS, plus one every night at 3 am. On the ferry page
// only the parts that changed (clock strip, map, sailings bar) are redrawn. Quick repeated presses collapse into one draw.
//
// Tools settings: ESP32S3 Dev Module, USB CDC On Boot Disabled, PSRAM OPI PSRAM, Flash 8MB, Upload Speed 921600,
// Partition "8M with spiffs (3MB APP/1.5MB SPIFFS)". Big fonts/maps/quotes/readings live in *_data.cpp files so the
// IDE compiles them once and reuses them. Wireless upload: Tools > Port > "<name> at <ip>", password = the display PIN.
// Libraries: GxEPD2 (Jean-Marc Zingg), Adafruit GFX. Settings come from the phone setup page (phone_setup.ino);
// secrets.h is optional and only seeds first-boot defaults (WIFI_SSID, WIFI_PASS, WSDOT_CODE, FREE_ASTRO_KEY, ICAL_URL).
// Partition: "8M with spiffs (3MB APP/1.5MB SPIFFS)" so firmware updates from the phone work (two app slots).

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <time.h>
#include <Preferences.h>
#include "board.h"         // which board (one line to edit there)
#include "nb_gfx.h"
#if defined(BOARD_OWN_GFX) && !defined(SIM_HOST)
#include "src/gfx/Fonts/FreeSansBold9pt7b.h"
#include "src/gfx/Fonts/FreeSansBold12pt7b.h"
#include "src/gfx/Fonts/FreeSans9pt7b.h"
#include "src/gfx/Fonts/FreeSans12pt7b.h"
#include "src/gfx/Fonts/FreeSansBold18pt7b.h"
#else
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#endif
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASS
#define WIFI_PASS ""
#endif
#ifndef WSDOT_CODE
#define WSDOT_CODE ""
#endif
#include "esp_ota_ops.h"
#include <ArduinoOTA.h>
#include "soc/gpio_reg.h"
#include "readings.h"
#include "ferry_types.h"
#ifdef FERRY_A_ROLLBACK
#include "map_outline.h"   // rollback map, kept in rollback/ (not compiled)
#endif
#include "ferry_map_b.h"
#include "route.h"
#include "font_big.h"
#include "kitsap_map.h"
#include "astro_glyphs.h"
#include "wsf_maps.h"       // all-routes maps and route table (types; data linked only where used)
#include "native_fonts.h"   // types only; the font data is linked only by boards that use it
#include "fonts_a.h"

#define FW_VERSION "1.11.0-beta.7"

// ---------- board: pins, screen, buttons, extras (see board.h) ----------
#include "board_impl.h"
#if BOARD_NATIVE
#include "native_ui.h"
#endif
const char BOARD_TAG[] = BOARD_TAG_STR;   // read by the update page of whichever board receives this file
const char VER_TAG[] = "NBVER:" FW_VERSION ";";                      // read by the update check: refuses anything not newer (2026-12-19)
// Update check (update_check.ino). Firmware is copied to this public repo by the Make release workflow; the code stays private.
#define FW_PUBLIC_REPO "sounddraftworks/ferrydisplay-firmware"
// Public half of the signing key (the private half is the FIRMWARE_SIGNING_KEY secret on GitHub). Empty = no auto-install.
#define FW_SIGN_PUBKEY \
  "-----BEGIN PUBLIC KEY-----\n" \
  "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEQTmODFJvyFn/h2Wjwvu6lsIrqVWh\n" \
  "fwqNDvAyPjAv5tTK5R5l9lJ3n0EiNot6ESc/PSi1J6HcVh2EWL+J/UjwNw==\n" \
  "-----END PUBLIC KEY-----\n"
uint8_t cfgUpdCh = 0;                                                // updates: 0 stable, 1 beta, 2 off (phone settings)
bool updPromptShown();
String updLatest, updUrl, updSha, updSig; long updSize = 0;          // what the manifest offers for this board
bool updAvail = false;
String updSnoozed;                                                   // "Later" on this version: no more prompts for it until restart
String updStatus = "Not checked yet";                                // shown on the phone page
uint32_t updNextCheck = 180000UL;                                     // first check 3 min after start, then daily
bool updCheckReq = false, updInstallReq = false;                     // from the phone page

float indoorC = NAN, indoorRH = NAN; int battPct = -1;   // board extras (extras.ino)
inline bool keyDown(int pin) { return pin >= 0 && digitalRead(pin) == LOW; }
#include "style_a.h"

// ---------- settings ----------
#define USE_PARTIAL 1                       // 0 = always full refresh (fallback if partial looks wrong on your panel)
const int FULL_EVERY = 6;                   // a ghost-clearing full refresh is due after this many partial ones
const uint32_t FULL_MS = 30UL * 60 * 1000;  // ...or this long since the last full one (was 10 min); either way it waits for:
const uint32_t CLEAN_IDLE_MS = 120000UL;    // no button press for this long (never flashes while someone is using it)
const int NIGHT_CLEAN_HOUR = 3;             // plus one full refresh every night at 3 am
const uint32_t PANEL_OFF_MS = 10000UL;      // keep the panel powered this long after a redraw (faster page changes)
const uint32_t NAV_SETTLE_MS = 150;         // wait this long after a page key so quick repeats collapse into one redraw (was 280)
const uint32_t IDLE_FETCH_MS = 1500;        // background fetches wait until the buttons have been quiet this long
const uint32_t LONG_MS = 1200;
const int NPG = 11;
const uint16_t DEFAULT_MASK = 0x47F;        // pages 0..6 and 10 (quote) on, older astro pages off
// Saved settings (phone setup page). Defaults: Winslow.
float HOME_LAT = 47.6262, HOME_LON = -122.5212;
String LOC_NAME = "BAINBRIDGE";
String cfgName, cfgSsid, cfgPass, cfgPlace, cfgWsdot, cfgIcal, cfgAstro, cfgPin;
uint8_t cfgNudges = 1;                       // Little Things calendar on (phone settings)
#define NUDGE_MAX 32                           // Little Things loaded: two weeks, up to two a day
CalEvt nudge[NUDGE_MAX]; int nNudge = 0; long nudgeDay = -1;
long calSel = -1;                              // calendar: selected day number, -1 = "coming up" (Mat, 2026-12-09)
uint32_t calSelMs = 0;                         // when the day was picked: back to "coming up" after 2 min
uint8_t cfgDark = 1;
String cfgBday, cfgBtime;                    // horoscope: birthday "YYYY-MM-DD", optional birth time "HH:MM"
uint8_t cfgSign = 3, cfgVoice = 0;          // sign used when no birthday (3 = Cancer); voice 0 = rotate daily, 1..4 = fixed
const int SEA = 7, BBI = 3;
const char* TZ_PACIFIC = "PST8PDT,M3.2.0,M11.1.0";
const String API = "https://www.wsdot.wa.gov/ferries/api";
#define TIDE_STATION "9445882"              // NOAA Eagle Harbor, Bainbridge Island (subordinate station: high/low only)
#ifndef FREE_ASTRO_KEY
#define FREE_ASTRO_KEY ""
#endif
#ifndef ICAL_URL
#define ICAL_URL ""
#endif

// WSDOT terminal ids: Seattle 7 and Bainbridge 3 are verified; the others are from memory (to verify in the Serial log).
const int NROUTES = 5;
const RouteDef ROUTES[NROUTES] = {
  {"SEA-BI",  "Seattle - Bainbridge", "SEATTLE", "BAINBRIDGE", 7, 3},
  {"EDM-KIN", "Edmonds - Kingston",   "EDMONDS", "KINGSTON",   8, 12},
  {"MUK-CLI", "Mukilteo - Clinton",   "MUKILTEO", "CLINTON",   14, 5},
  {"FAU-VAS", "Fauntleroy - Vashon",  "FAUNTLEROY", "VASHON",  9, 22},
  {"BRE-SEA", "Bremerton - Seattle",  "BREMERTON", "SEATTLE",  4, 7},
};

// ---------- projection (400x300 panel, before the MAP_DY shift) ----------
float projX(float lon) { return (lon + 122.565f) * 1538.45f; }
float projY(float lat) { return (47.678f - lat) * 2272.75f; }

// ---------- state shared by all files (defined here so every tab sees it) ----------
int page = 0;                               // index into PAGES
int radarHour = 0;                          // 0 = now, 1..3 = +1..+3 h
bool quoteReveal = false;                   // quote page: author shown
uint8_t pgOrder[NPG]; uint16_t pgMask = DEFAULT_MASK; int routeSel = 0;
int NPG_LIVE = NPG;                          // pages listed in the page manager and on the phone (older pages retired, 2026-12-18)
bool managerOn = false; int mgrCursor = 0; bool mgrGrab = false;
Boat boats[4]; int nBoats = 0;
VBoat allB[28]; int nAllB = 0;                                     // every in-service boat (all-routes map)
TDep tdep[23][6]; int ntdep[23]; uint32_t tdepMs[23];               // next departures per terminal id (0 = not fetched)
int fView = 4;                                                       // ferry page view: -1 all routes, else WSF_ROUTES index (4 = Bainbridge)
uint32_t fViewMs = 0;                                                // when the route view was last changed
// Wi-Fi status for every page (Mat, 2026-12-18): an icon in the header, crossed out when Wi-Fi is down, and a warning
// that pops up when it drops, goes away by itself when it's back, or is dismissed with a key / a tap.
bool wifiUpUI = true;                                                // what the icon shows
bool wifiWarnOn = false;                                             // the warning is showing
uint32_t wifiLostAt = 0;                                             // wall-clock time Wi-Fi was lost, for the warning
bool wifiWarnDismissed = false;                                      // dismissed for this outage
extern bool inSetup;
bool noWifiIcon = false;                                             // welcome / setup / connected screens: no Wi-Fi icon
bool wifiEverUp = false;                                             // connected at least once since start
const uint32_t WIFI_WARN_MS = 60000UL;                               // warning after 1 min without Wi-Fi (Mat, 2026-12-18)
const uint32_t WIFI_RETRY_MS = 20000UL;                              // background reconnect attempt every 20 s
const uint32_t SPLASH_MAX_MS = 15000UL;                              // splash: until connected, at most 15 s (Mat, 2026-12-18)
uint8_t cfgMapRoute = 4;                                             // ferry map's home route (phone settings, 2026-12-09)
int homeView() { return cfgMapRoute; }
Sailing fromSea[3], fromBbi[3]; int nSea = 0, nBbi = 0;           // Seattle-Bainbridge, 3 each (ferry map page)
Sailing schedA[7], schedB[7]; int nSchedA = 0, nSchedB = 0;       // selected route, 7 each (sailings page)
Sailing prevA, prevB;                                             // the sailing that last left, each direction (time "" = none yet); four-ferry layout, Mat 2026-12-18
Sailing lastDep;                                                  // set by fetchSailings: the latest departed sailing of that direction
bool dataOk = false, schedOk = false;
WeatherData wx; bool wxOk = false;
RadarData rd; bool rdOk = false;
// Zoomed-out (Puget Sound) box for the rain map; matches the 'region' view in tools/genwsfmaps.py (Mat, 2026-12-08).
// All boards since 2026-12-09 (e-paper catch-up): the 1-bit pages use it too.
const float R2_LAT0 = 48.95, R2_LAT1 = 46.95, R2_LON0 = -124.75, R2_LON1 = -120.775;   // = 124.75 W + 525 px / 132.074 px per degree
int fcView = 0;                                                     // forecast page: 0 today, 1 three days + 10-day outlook
RadarData rd2; bool rd2Ok = false; int rainZoom = 0; int rainLayer = 0;   // zoom: 0 Kitsap, 1 Puget Sound; layer: 0 rain, 1 temp, 2 wind, 3 air (unused), 4 water (P4)
int boatCard = -1; uint32_t boatCardMs = 0;                          // boat card open (VESSELS index)
#if BOARD_NATIVE
bool extrasOk = false;                                              // water layer loaded
int tapVessel[8];                                                   // boats tapped this frame
#endif
Horoscope hs; bool hsOk = false;
TideEvt tides[16]; int nTides = 0; bool tideOk = false;
CalEvt cal[16]; int nCal = 0; bool calOk = false;
String lastSignature = "";
int partialCount = 0; uint32_t lastFullMs = 0; bool firstDraw = true;
uint32_t lastKeyMs = 0;
bool panelOn = false; uint32_t lastRenderMs = 0; int lastDrawnPage = -1; String lastRegion[3]; int nightCleanDay = -1;
int voiceBump = 0; long voiceBumpDay = -1;   // horoscope page: OK shows the next voice (today only)

// ---------- tiny XML helpers (WSDOT responses are flat and predictable) ----------
String tagVal(const String& s, const char* tag, int from) {
  String open = String("<") + tag;
  int p = s.indexOf(open, from);
  while (p >= 0) {
    char c = s.charAt(p + open.length());
    if (c == '>') {
      int a = p + open.length() + 1;
      int b = s.indexOf(String("</") + tag + ">", a);
      return b < 0 ? "" : s.substring(a, b);
    }
    if (c == ' ' || c == '/') return "";
    p = s.indexOf(open, p + 1);
  }
  return "";
}
String tagVal(const String& s, const char* tag) { return tagVal(s, tag, 0); }
template <typename F> void eachBlock(const String& s, const char* tag, F fn) {
  String open = String("<") + tag + ">", close = String("</") + tag + ">";
  int p = 0;
  while ((p = s.indexOf(open, p)) >= 0) {
    int e = s.indexOf(close, p);
    if (e < 0) break;
    fn(s.substring(p, e + close.length()));
    p = e + close.length();
  }
}
// ---------- network requests ----------
// Every request runs on a worker task (core 0). While it is in flight the main loop keeps handling touches,
// page changes and redraws (uiPump), so tabbing or swiping is never held up by a slow server (Mat, 2026-12-07).
void uiPump();
struct NetJob { String url, hName, hVal, body; int timeout = 15000, code = 0; volatile bool done = true; };
NetJob netJob;
#ifndef SIM_HOST
SemaphoreHandle_t netGo = nullptr;
void netWorker(void*) {
  for (;;) {
    xSemaphoreTake(netGo, portMAX_DELAY);
    { WiFiClientSecure c; c.setInsecure();                      // punch list: certificate validation
      HTTPClient h; h.setTimeout(netJob.timeout);
      if (h.begin(c, netJob.url)) {
        if (netJob.hName.length()) h.addHeader(netJob.hName, netJob.hVal);
        netJob.code = h.GET();
        netJob.body = netJob.code == 200 ? h.getString() : String("");
        h.end();
      } else netJob.code = -1; }
    netJob.done = true;
  }
}
#endif
String netGet(const String& url, const char* hName, const String& hVal, int timeoutMs, int* codeOut) {
#ifdef SIM_HOST
  WiFiClientSecure c; HTTPClient h; h.setTimeout(timeoutMs); int code = -1; String b;
  if (h.begin(c, url)) { if (hName && *hName) h.addHeader(hName, hVal.c_str()); code = h.GET(); b = code == 200 ? h.getString() : String(""); h.end(); }
  if (codeOut) *codeOut = code; return b;
#else
  if (!netGo) { netGo = xSemaphoreCreateBinary(); xTaskCreatePinnedToCore(netWorker, "net", 16384, nullptr, 1, nullptr, 0); }
  if (!netJob.done) { if (codeOut) *codeOut = -1; return ""; }  // one request at a time
  netJob.url = url; netJob.hName = hName ? hName : ""; netJob.hVal = hVal; netJob.timeout = timeoutMs; netJob.code = 0; netJob.done = false;
  xSemaphoreGive(netGo);
  while (!netJob.done) { uiPump(); delay(5); }
  if (codeOut) *codeOut = netJob.code;
  String b = netJob.body; netJob.body = "";
  return b;
#endif
}
String httpGet(const String& path) {
  int code = 0;
  String body = netGet(API + path + "?apiaccesscode=" + cfgWsdot, "Accept", "text/xml", 15000, &code);
  Serial.printf("GET %s -> %d, %d bytes\n", path.c_str(), code, body.length());
  return body;
}

// "2026-11-29T08:55:00" -> "8:55"
String hm(const String& iso) {
  if (iso.length() < 16) return "--";
  int h = iso.substring(11, 13).toInt(), m = iso.substring(14, 16).toInt();
  int h12 = h % 12; if (h12 == 0) h12 = 12;
  char buf[8]; snprintf(buf, sizeof buf, "%d:%02d", h12, m);
  return buf;
}
// "2026-11-29T18:55:00" -> "6:55 PM"
String hmAP(const String& iso) {
  if (iso.length() < 16) return "--";
  return hm(iso) + (iso.substring(11, 13).toInt() < 12 ? " AM" : " PM");
}
bool isPM(const String& iso) { return iso.length() >= 13 && iso.substring(11, 13).toInt() >= 12; }
long minutesFromBasis(const String& s) {
  const char* mons = "JanFebMarAprMayJunJulAugSepOctNovDec";
  String t = s; t.trim();
  while (t.indexOf("  ") >= 0) t.replace("  ", " ");
  int sp1 = t.indexOf(' '), sp2 = t.indexOf(' ', sp1 + 1), sp3 = t.indexOf(' ', sp2 + 1);
  if (sp1 < 0 || sp2 < 0 || sp3 < 0) return -1;
  const char* mp = strstr(mons, t.substring(0, 3).c_str());
  if (!mp) return -1;
  int mon = (mp - mons) / 3 + 1;
  int day = t.substring(sp1 + 1, sp2).toInt(), yr = t.substring(sp2 + 1, sp3).toInt();
  String tm = t.substring(sp3 + 1);
  int colon = tm.indexOf(':');
  int h = tm.substring(0, colon).toInt(), m = tm.substring(colon + 1, colon + 3).toInt();
  bool pm = tm.endsWith("PM");
  if (h == 12) h = 0;
  if (pm) h += 12;
  return ((long)(yr - 2000) * 372 + mon * 31 + day) * 1440L + h * 60 + m;
}
long minutesFromIso(const String& s) {
  if (s.length() < 16) return -1;
  int yr = s.substring(0, 4).toInt(), mon = s.substring(5, 7).toInt(), day = s.substring(8, 10).toInt();
  int h = s.substring(11, 13).toInt(), m = s.substring(14, 16).toInt();
  return ((long)(yr - 2000) * 372 + mon * 31 + day) * 1440L + h * 60 + m;
}
long nowMinutes() {
  struct tm t; if (!getLocalTime(&t, 100)) return -1;
  return ((long)(t.tm_year + 1900 - 2000) * 372 + (t.tm_mon + 1) * 31 + t.tm_mday) * 1440L + t.tm_hour * 60 + t.tm_min;
}
String nowStr() {   // "6:05 PM"
  struct tm t; if (!getLocalTime(&t, 100)) return "--:--";
  int h12 = t.tm_hour % 12; if (h12 == 0) h12 = 12;
  char b[12]; snprintf(b, sizeof b, "%d:%02d %s", h12, t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
  return b;
}
bool timeOk() { return time(nullptr) > 1700000000L; }

// ---------- fetch + parse (WSDOT) ----------
bool fetchVessels() {
  String xml = httpGet("/vessels/rest/vessellocations");
  if (xml.isEmpty()) return false;
  nBoats = 0; nAllB = 0;
  eachBlock(xml, "VesselLocationResponse", [&](const String& b) {
    if (tagVal(b, "InService") != "true") return;
    if (nAllB < 28) {                                    // every boat, for the all-routes map
      int r0 = b.indexOf("<string>"), r1 = b.indexOf("</string>", r0);
      String route = r0 >= 0 && r1 > r0 ? b.substring(r0 + 8, r1) : String("");
      if (route.length()) {
        VBoat& a = allB[nAllB++];
        a.route = route; a.name = tagVal(b, "VesselName"); a.lat = tagVal(b, "Latitude").toFloat(); a.lon = tagVal(b, "Longitude").toFloat();
        a.heading = tagVal(b, "Heading").toFloat(); a.atDock = tagVal(b, "AtDock") == "true"; a.late = -1; a.eta = "";
        if (!a.atDock) {
          long sd = minutesFromIso(tagVal(b, "ScheduledDeparture")), ld = minutesFromIso(tagVal(b, "LeftDock"));
          if (sd >= 0 && ld >= 0) a.late = max(0L, ld - sd);
          String eta = tagVal(b, "Eta"); if (eta.length() >= 16) a.eta = hm(eta);
        }
      }
    }
    if (nBoats >= 4) return;
    if (b.indexOf("<string>sea-bi</string>") < 0) return;
    int dep = tagVal(b, "DepartingTerminalID").toInt();
    if (dep != SEA && dep != BBI) return;               // hides fuel dock, Eagle Harbor yard
    Boat& v = boats[nBoats++];
    v.name = tagVal(b, "VesselName");
    v.lat = tagVal(b, "Latitude").toFloat();
    v.lon = tagVal(b, "Longitude").toFloat();
    v.heading = tagVal(b, "Heading").toFloat();
    v.estimated = false;
    // Lateness (WSDOT field names to verify on live data): LeftDock - ScheduledDeparture while underway; ETA as the arrival time
    v.late = -1; v.eta = "";
    if (tagVal(b, "AtDock") != "true") {
      long sd = minutesFromIso(tagVal(b, "ScheduledDeparture")), ld = minutesFromIso(tagVal(b, "LeftDock"));
      if (sd >= 0 && ld >= 0) v.late = max(0L, ld - sd);
      String eta = tagVal(b, "Eta"); if (eta.length() >= 16) v.eta = hm(eta);
    }
    String basis = tagVal(b, "EtaBasis");
    int k = basis.indexOf("closest location data from ");
    if (k >= 0) {
      long fix = minutesFromBasis(basis.substring(k + 27));
      long stamp = minutesFromIso(tagVal(b, "TimeStamp"));
      v.estimated = (fix >= 0 && stamp >= 0 && stamp - fix > 10);
    }
  });
  return true;
}

// Next 'maxN' remaining sailings from 'from' to 'to' with vessel names and drive-up spaces.
// Asks for the whole day (not only remaining) so the one that just left is known: it goes to lastDep.
bool fetchSailings(int from, int to, Sailing* out, int& n, int maxN) {
  String sched = httpGet("/schedule/rest/scheduletoday/" + String(from) + "/" + String(to) + "/false");
  if (sched.isEmpty()) return false;
  String space = httpGet("/terminals/rest/terminalsailingspace/" + String(from));
  n = 0; lastDep = Sailing(); lastDep.cars = -1; lastDep.cancelled = false;
  long now = nowMinutes();
  eachBlock(sched, "SchedTime", [&](const String& b) {
    String t = tagVal(b, "DepartingTime");
    if (now >= 0 && minutesFromIso(t) < now) { lastDep.time = t; lastDep.vessel = tagVal(b, "VesselName"); return; }
    if (n >= maxN) return;
    Sailing& s = out[n++];
    s.time = t;
    s.vessel = tagVal(b, "VesselName");
    s.cars = -1; s.cancelled = false;
  });
  eachBlock(space, "SailingSpaceDeparture", [&](const String& d) {
    String dep = tagVal(d, "Departure");
    for (int i = 0; i < n; i++) {
      if (out[i].time != dep) continue;
      int a = d.indexOf("<SailingSpaceArrival>");
      while (a >= 0) {
        if (tagVal(d, "TerminalID", a).toInt() == to) {
          if (tagVal(d, "DisplayDriveUpSpace", a) == "true")
            out[i].cars = tagVal(d, "DriveUpSpaceCount", a).toInt();
          out[i].cancelled = tagVal(d, "IsCancelled") == "true";
          break;
        }
        a = d.indexOf("<SailingSpaceArrival>", a + 1);
      }
    }
  });
  return true;
}

// Next departures from one terminal, any destination (one request): for the route views on the P4.
const char* termName(int id) { for (int i = 0; i < WSF_NTERMS; i++) if (WSF_TERMS[i].id == id) return WSF_TERMS[i].name; return "?"; }
bool fetchTermDeps(int id) {
  if (id <= 0 || id > 22) return false;
  String space = httpGet("/terminals/rest/terminalsailingspace/" + String(id));
  if (space.isEmpty()) return false;
  long now = nowMinutes(); int n = 0;
  eachBlock(space, "SailingSpaceDeparture", [&](const String& d) {
    if (n >= 6) return;
    String t = tagVal(d, "Departure");
    if (now >= 0 && minutesFromIso(t) < now) return;
    TDep& o = tdep[id][n++];
    o.time = t; o.cxl = tagVal(d, "IsCancelled") == "true"; o.cars = -1; o.dests = "";
    int a = d.indexOf("<SailingSpaceArrival>");
    while (a >= 0) {
      int to = tagVal(d, "TerminalID", a).toInt();
      if (to > 0 && to != id) { String nm = termName(to); if (o.dests.indexOf(nm.charAt(0)) < 0) o.dests += nm.charAt(0); }
      if (o.cars < 0 && tagVal(d, "DisplayDriveUpSpace", a) == "true") o.cars = tagVal(d, "DriveUpSpaceCount", a).toInt();
      a = d.indexOf("<SailingSpaceArrival>", a + 1);
    }
  });
  ntdep[id] = n; tdepMs[id] = millis() | 1;
  return true;
}

// Sailings for every route are kept in memory, so switching routes on the Sailings page is instant.
// The selected route refreshes with the ferry task (every minute, for car spaces); the others refresh in the
// background, one route per run, about once an hour (Mat, 2026-12-07: "can be fetched at larger intervals").
Sailing rcA[NROUTES][7], rcB[NROUTES][7]; int rnA[NROUTES], rnB[NROUTES]; uint32_t rcMs[NROUTES];   // rcMs 0 = not fetched
Sailing rcPA[NROUTES], rcPB[NROUTES];                                                               // the last departed, each direction
const uint32_t ROUTE_CACHE_MAX_MS = 3600000UL;
void routeCacheStore(int r, Sailing* a, int na, Sailing* b, int nb, const Sailing& pa, const Sailing& pb) {
  rcPA[r] = pa; rcPB[r] = pb;
  for (int i = 0; i < na; i++) rcA[r][i] = a[i];
  for (int i = 0; i < nb; i++) rcB[r][i] = b[i];
  rnA[r] = na; rnB[r] = nb; rcMs[r] = millis() | 1;
}
bool routeCacheLoad(int r) {                                   // fills the Sailings page from the cache, dropping departed boats
  if (!rcMs[r]) return false;
  long now = nowMinutes();
  nSchedA = nSchedB = 0; prevA = rcPA[r]; prevB = rcPB[r];
  for (int i = 0; i < rnA[r]; i++) { if (now < 0 || minutesFromIso(rcA[r][i].time) >= now) schedA[nSchedA++] = rcA[r][i]; else if (!rcA[r][i].cancelled) prevA = rcA[r][i]; }
  for (int i = 0; i < rnB[r]; i++) { if (now < 0 || minutesFromIso(rcB[r][i].time) >= now) schedB[nSchedB++] = rcB[r][i]; else if (!rcB[r][i].cancelled) prevB = rcB[r][i]; }
  schedOk = true; return true;
}
bool taskRoutes() {                                            // refresh the stalest other route
  int best = -1; uint32_t age = 0;
  for (int r = 0; r < NROUTES; r++) {
    if (r == routeSel) continue;
    uint32_t a = rcMs[r] ? millis() - rcMs[r] : 0xFFFFFFFF;
    if (a >= ROUTE_CACHE_MAX_MS && a >= age) { age = a; best = r; }
  }
  if (best < 0) {                                              // routes fresh: refresh the stalest terminal (all-routes list)
#if BOARD_NATIVE
    int bt = -1; uint32_t bage = 0;
    for (int i = 0; i < WSF_NTERMS; i++) { int id = WSF_TERMS[i].id; uint32_t a = tdepMs[id] ? millis() - tdepMs[id] : 0xFFFFFFFF; if (a >= 600000UL && a >= bage) { bage = a; bt = id; } }   // every terminal about every 40 min, never-fetched first
    if (bt > 0) return fetchTermDeps(bt);
#endif
    return true;
  }
  static Sailing ta[7], tb[7], pa, pb; int na = 0, nb = 0;
  bool ok = fetchSailings(ROUTES[best].idA, ROUTES[best].idB, ta, na, 7); pa = lastDep;
  ok = ok && fetchSailings(ROUTES[best].idB, ROUTES[best].idA, tb, nb, 7); pb = lastDep;
  if (ok) routeCacheStore(best, ta, na, tb, nb, pa, pb);
  return ok;
}

// Ferry task: boats + sailings for the map page (always Seattle-Bainbridge) and for the selected route.
bool taskFerry() {
  bool ok = WiFi.status() == WL_CONNECTED && fetchVessels();
  int n;
  if (ok) {
    if (routeSel == 0) {                                       // one fetch serves both pages
      ok = fetchSailings(SEA, BBI, schedA, nSchedA, 7); if (ok) prevA = lastDep;
      ok = ok && fetchSailings(BBI, SEA, schedB, nSchedB, 7); if (ok) prevB = lastDep;
      if (ok) { nSea = min(3, nSchedA); nBbi = min(3, nSchedB); for (int i = 0; i < 3; i++) { fromSea[i] = schedA[i]; fromBbi[i] = schedB[i]; } }
    } else {
      ok = fetchSailings(SEA, BBI, fromSea, nSea, 3) && fetchSailings(BBI, SEA, fromBbi, nBbi, 3);
      if (ok) { ok = fetchSailings(ROUTES[routeSel].idA, ROUTES[routeSel].idB, schedA, nSchedA, 7); if (ok) prevA = lastDep; }
      if (ok) { ok = fetchSailings(ROUTES[routeSel].idB, ROUTES[routeSel].idA, schedB, nSchedB, 7); if (ok) prevB = lastDep; }
    }
  }
  (void)n;
  if (ok && fView >= 0 && fView != 4 && page == 0)              // a route view is open: its terminals' departures, fresh (all boards since 2026-12-09)
    for (int k = 0; k < WSF_ROUTES[fView].nTerm; k++) { int id = WSF_ROUTES[fView].term[k]; if (!tdepMs[id] || millis() - tdepMs[id] > 50000UL) fetchTermDeps(id); }
  if (ok) routeCacheStore(routeSel, schedA, nSchedA, schedB, nSchedB, prevA, prevB);
  dataOk = ok; schedOk = ok || schedOk;
  return ok;
}

// ---------- page signatures (redraw only when what's shown changes) ----------
String clockSig(int gran) {
  struct tm now; if (!getLocalTime(&now, 100)) return "";
  return String(now.tm_hour) + ":" + String(now.tm_min / gran);
}
// Ferry page signature in three parts, one per screen band, so only the changed band is redrawn.
void ferryRegions(String* r) {
  String view = String(fView) + "," + String(boatCard) + (navInside ? "i" : "") + (wifiUpUI ? "w" : "x") + (wifiWarnOn ? "W" : "") + (updPromptShown() ? "U" : "") + "|";         // another route or a boat card: every band changes
  if (!BOARD_NATIVE && (boatCard >= 0 || (fView >= 0 && fView != 4))) {
    long h = 0; String code = WSF_ROUTES[fView >= 0 ? fView : 4].code;
    for (int i = 0; i < nAllB; i++) if (allB[i].route == code || boatCard >= 0) h += (long)(allB[i].lat * 2e4) + (long)(allB[i].lon * 2e4) + allB[i].late * 7 + allB[i].atDock;
    r[0] = view + nowStr(); r[1] = view + String(h) + String(cfgDark); r[2] = view + String(nowMinutes());
    if (fView >= 0) for (int k = 0; k < WSF_ROUTES[fView].nTerm; k++) { int id = WSF_ROUTES[fView].term[k]; r[2] += String(tdepMs[id] ? 1 : 0) + String(ntdep[id]);
      for (int i = 0; i < ntdep[id] && i < 3; i++) r[2] += tdep[id][i].time + String(tdep[id][i].cars) + (tdep[id][i].cxl ? "x" : ""); }
    if (boatCard >= 0) { r[0] = r[1] = r[2] = view + String(h) + clockSig(5); }
    return;
  }
  r[0] = view + nowStr();                                              // header clock
  r[1] = view + String(cfgDark) + String(dataOk ? 1 : 0);              // map: boats, tags
  for (int i = 0; i < nBoats; i++)
    r[1] += boats[i].name + String(int(projX(boats[i].lon))) + "," + String(int(projY(boats[i].lat))) + String(boats[i].estimated ? 1 : 0) + String(boats[i].late) + boats[i].eta;
  r[2] = view + String(nowMinutes()) + String(dataOk ? 1 : 0);         // sailings bar: countdowns change every minute
  for (int i = 0; i < nSea; i++) r[2] += fromSea[i].time + String(fromSea[i].cars) + String(fromSea[i].cancelled ? 1 : 0);
  for (int i = 0; i < nBbi; i++) r[2] += fromBbi[i].time + String(fromBbi[i].cars) + String(fromBbi[i].cancelled ? 1 : 0);
}
String ferrySigA() {
  String r[3]; ferryRegions(r); String s = r[0] + "|" + r[1] + "|" + r[2];
#if BOARD_NATIVE
  s += "|" + String(fView) + "|" + String(boatCard);            // all-routes map / route views: boats and departures; boat card
  if (fView != 4) { long h = 0; for (int i = 0; i < nAllB; i++) h += (long)(allB[i].lat * 2e4) + (long)(allB[i].lon * 2e4) + allB[i].late * 7;
    s += String(h); if (fView >= 0) for (int k = 0; k < WSF_ROUTES[fView].nTerm; k++) s += String(tdepMs[WSF_ROUTES[fView].term[k]]); }
#endif
  return s;
}
String schedSigA() {
  String s = clockSig(BOARD_NATIVE ? 1 : 2) + String(routeSel) + String(schedOk ? 1 : 0) + prevA.time + prevB.time;   // countdown on the NOW card
  for (int i = 0; i < nSchedA; i++) s += schedA[i].time + String(schedA[i].cars) + (schedA[i].cancelled ? "x" : "");
  for (int i = 0; i < nSchedB; i++) s += schedB[i].time + String(schedB[i].cars) + (schedB[i].cancelled ? "x" : "");
  return s;
}
String weatherSigA() {
  String s = weatherSignature() + clockSig(5) + indoorText();
  s += String(fcView) + String(wx.nD) + String(wx.aqiNow);         // forecast view + daily data
  for (int i = 0; i < wx.nD; i++) s += String(wx.dHi[i]) + wx.dCode[i];
  return s;
}
String radarSigA() { return radarSignature() + clockSig(10); }
String calSigA() {
  String s = clockSig(30) + String(calOk ? 1 : 0) + String(calSel) + String(nNudge) + String(cfgNudges) + (cfgIcal.length() ? "i" : "");
  for (int i = 0; i < nCal; i++) s += String((long)cal[i].t) + cal[i].title;
  return s;
}
String horoSigA() { return todaySignature() + clockSig(30) + String(ownerSign()) + String(todayVoice()) + cfgBday + String(hsOk ? 1 : 0); }
String tidesSigA() { return String(tideOk ? 1 : 0) + clockSig(15) + String(nTides) + (nTides ? String((long)tides[0].t) : String("")); }
String mgrSig() { return String("mgr") + String(pgMask) + String(mgrCursor) + String(mgrGrab) + String(battPct); }

const PageDef PAGES[NPG] = {
  {"Ferry map",        drawFerryB,     ferrySigA,   false},   // drawFerryA = earlier outline map (rollback)
  {"Sailings",         drawScheduleA,  schedSigA,   false},
#if BOARD_NATIVE                                                // P4 names (Mat, 2026-12-08)
  {"Forecast",         drawWeatherA,   weatherSigA, false},
  {"Weather map",      drawRadarA,     radarSigA,   false},
#else
  {"Weather",          drawWeatherA,   weatherSigA, false},
  {"Rain & cloud",     drawRadarA,     radarSigA,   false},
#endif
  {"Calendar",         drawCalendarA,  calSigA,     false},
  {"Horoscope",        drawHoroscopeA, horoSigA,    false},
  {"Tides, sun, moon", drawTidesA,     tidesSigA,   false},
  {"Sky now",          drawSkyPage,    skySignature,   true},
  {"Week ahead",       drawWeekPage,   weekSignature,  true},
  {"Today (detailed)", drawTodayPage,  todaySignature, true},
  {"Quote of the day", drawQuote,      quoteSig,       false},   // added 2026-12-03
};

// ---------- rendering ----------
// One entry point for every screen update: full (flashing) or partial (no flash), chosen here.
// y0..y1 = rows to send (partial only); the page is drawn whole and clipped to that band.
void renderBand(void (*drawFn)(), bool legacy, bool forceFull, int y0, int y1) {
#if BOARD_NATIVE
  if (nativeRender(drawFn)) { lastRenderMs = millis(); firstDraw = false; return; }   // screens with a colour version
#endif
  if (legacy) {                                    // older pages run their own full-refresh loop
    drawFn(); partialCount = 0; lastFullMs = millis(); firstDraw = false; panelOn = true; lastRenderMs = millis(); return;
  }
  bool full = forceFull || !USE_PARTIAL || firstDraw;   // button presses never force a full refresh (see maintainPanel)
  if (full) display.setFullWindow(); else display.setPartialWindow(0, y0, 400, y1 - y0 + 1);
  uint32_t t0 = millis();
  display.firstPage();
  do { display.fillScreen(WHT); display.setTextColor(BLK); drawFn(); if (wifiWarnOn && !managerOn) drawWifiWarnA(); else if (updPromptShown()) drawUpdPromptA(); } while (display.nextPage());
  panelOn = true; lastRenderMs = millis();         // powered off later by maintainPanel(), so quick page changes skip the power-up
  if (full) { partialCount = 0; lastFullMs = millis(); firstDraw = false; }
  else if (y0 == 0 && y1 == 299) partialCount++;   // small band updates (clock, boats) barely ghost: they don't count
  Serial.printf("%s refresh rows %d-%d %lu ms (partial count %d)\n", full ? "full" : "partial", full ? 0 : y0, full ? 299 : y1,
                (unsigned long)(millis() - t0), partialCount);
}

void render(void (*drawFn)(), bool legacy, bool forceFull) { renderBand(drawFn, legacy, forceFull, 0, 299); }

String currentSig() { return managerOn ? mgrSig() : String(page) + (navInside ? "i|" : "|") + (wifiUpUI ? "w" : "x") + (wifiWarnOn ? "W|" : "|") + (updPromptShown() ? "U|" : "") + PAGES[page].sig(); }
void drawNow(bool forceFull) {
#if BOARD_NATIVE
  if (!managerOn && nativeHas(page)) { nativeDraw(page); lastDrawnPage = page; lastSignature = currentSig(); return; }
#endif
  if (managerOn) { render(drawPageManager, false, forceFull); lastDrawnPage = -1; }
  else if (BOARD_EPAPER && page == 0 && !forceFull && !firstDraw && lastDrawnPage == 0) {
    // ferry page: redraw only the bands that changed (clock strip 0-21, map 22-220, sailings bar 221-299)
    static const int B0[3] = {0, 22, 221}, B1[3] = {21, 220, 299};
    String r[3]; ferryRegions(r);
    int changed = 0; for (int k = 0; k < 3; k++) if (r[k] != lastRegion[k]) changed++;
    if (changed == 3) render(drawFerryB, false, false);
    else for (int k = 0; k < 3; k++) if (r[k] != lastRegion[k]) renderBand(drawFerryB, false, false, B0[k], B1[k]);
    for (int k = 0; k < 3; k++) lastRegion[k] = r[k];
  } else {
    render(PAGES[page].draw, PAGES[page].legacy, forceFull);
    lastDrawnPage = page;
    if (page == 0) ferryRegions(lastRegion);
  }
  lastSignature = currentSig();
}
// Called every loop: powers the panel down after a quiet spell, and does the ghost-clearing full refresh
// only when nobody is pressing buttons (or at 3 am).
void maintainPanel() {
  if (!BOARD_EPAPER) return;                       // LCD: no flashing, ghosting or panel power to manage
  if (panelOn && millis() - lastRenderMs > PANEL_OFF_MS) { boardPowerOffPanel(); panelOn = false; }
  if (firstDraw || managerOn) return;
  struct tm lt;
  if (timeOk() && getLocalTime(&lt, 10) && lt.tm_hour == NIGHT_CLEAN_HOUR && lt.tm_yday != nightCleanDay) {
    nightCleanDay = lt.tm_yday; drawNow(true); return;
  }
  bool due = partialCount >= FULL_EVERY || (millis() - lastFullMs) > FULL_MS;
  if (due && partialCount > 0 && millis() - lastKeyMs > CLEAN_IDLE_MS) drawNow(true);
}
void refreshIfChanged() { if (currentSig() != lastSignature) drawNow(false); }

// ---------- network ----------
bool connectWifi() { return connectWifiWait(30000); }
bool connectWifiWait(uint32_t ms) {
  if (WiFi.status() == WL_CONNECTED) return true;
  if (cfgSsid.length() == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(slugName(cfgName, true).c_str());
  WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());
  for (uint32_t t0 = millis(); millis() - t0 < ms && WiFi.status() != WL_CONNECTED; ) delay(100);
  if (WiFi.status() == WL_CONNECTED) Serial.println(String("WiFi OK: ") + WiFi.localIP().toString());
  else Serial.println("WiFi FAILED");
  return WiFi.status() == WL_CONNECTED;
}

// Wireless upload from the Arduino IDE: Tools > Port shows "<name> at <ip>"; the password is the display's PIN.
bool otaOn = false;
void startOTA() {
  if (otaOn || WiFi.status() != WL_CONNECTED) return;
  ArduinoOTA.setHostname(slugName(cfgName, true).c_str());
  ArduinoOTA.setPassword(cfgPin.c_str());
  ArduinoOTA.setMdnsEnabled(false);               // mDNS is already running (startHomeServer advertises the OTA port)
  ArduinoOTA.onStart([]() { Serial.println("wireless upload starting"); });
  ArduinoOTA.onEnd([]() { Serial.println("wireless upload done, restarting"); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("wireless upload error %d\n", (int)e); });
  ArduinoOTA.begin();
  otaOn = true;
}

// Background prefetch: every page's data stays fresh whichever page is showing, so a page change only has to draw.
enum { T_FERRY, T_WEATHER, T_TIDES, T_CAL, T_HORO, T_ROUTES, NTASKS };
uint32_t taskEvery[NTASKS] = {60000UL, 600000UL, 3600000UL, 900000UL, 3600000UL, 120000UL};   // T_ROUTES: one route per run, each about hourly
uint32_t taskDue[NTASKS] = {0, 0, 0, 0, 0, 0};
int hsDay = -1;
bool runTask(int t) {
  if (WiFi.status() != WL_CONNECTED) return false;               // no waiting: wifiMonitor() reconnects in the background (2026-12-18)
  switch (t) {
    case T_FERRY: return taskFerry();
    case T_ROUTES: return taskRoutes();
    case T_WEATHER: { bool a = fetchWeather(); wxOk = a; bool b = fetchRadar(); rdOk = b;
      { bool c = fetchRadarBox(R2_LAT0, R2_LAT1, R2_LON0, R2_LON1, rd2); if (c) rd2Ok = true; }   // keep the last good wide grid
#if BOARD_NATIVE
      fetchLayerExtras();                                         // water grids + air quality, hourly
#else
      { static uint32_t aqMs = 0; if (!aqMs || millis() - aqMs > 3600000UL) { if (fetchHomeAqi()) aqMs = millis(); } }   // air quality, hourly
#endif
      return a && b; }
    case T_TIDES: { tideOk = fetchTides(); return tideOk; }
    case T_CAL: { calOk = fetchCalendar(); return calOk; }
    case T_HORO: {
      struct tm lt; if (!getLocalTime(&lt, 100)) return false;
      if (lt.tm_yday == hsDay) return true;                   // already have today's (free plan: 80 requests/day)
      if (fetchHoroscope()) { hsOk = true; hsDay = lt.tm_yday; return true; }
      return false;
    }
  }
  return false;
}
// Runs at most one due task per call, and only when the buttons have been quiet.
void runTasks() {
  if (millis() - lastKeyMs < IDLE_FETCH_MS || !timeOk()) return;
  for (int t = 0; t < NTASKS; t++) {
    if ((int32_t)(millis() - taskDue[t]) < 0) continue;
    bool ok = runTask(t);
    taskDue[t] = millis() + (ok ? taskEvery[t] : 60000UL);   // retry a failed task after a minute
#if BOARD_NATIVE
    if (t == T_ROUTES) for (int i = 0; i < WSF_NTERMS; i++) if (!tdepMs[WSF_TERMS[i].id]) { taskDue[t] = millis() + 8000UL; break; }   // first pass: quick
#endif
    if (t == T_TIDES || t == T_CAL) taskDue[t] = millis() + (ok ? taskEvery[t] : 120000UL);
    refreshIfChanged();
    return;
  }
}

// ---------- input ----------
enum { EV_NONE, EV_NEXT, EV_PREV, EV_OK, EV_OKLONG, EV_HOME, EV_MENULONG, EV_EXIT, EV_SETUP, EV_GOTO, EV_ROUTE, EV_HOUR, EV_PICK, EV_FVIEW, EV_RZOOM, EV_RLAYER, EV_BOAT, EV_CARDX, EV_GEAR, EV_FCVIEW, EV_DAY, EV_UPDGO };
int evArg = 0;                                   // EV_GOTO: page, EV_ROUTE: route, EV_HOUR: rain hour, EV_PICK: manager row (touch boards)
bool anyKeyDown() {
  return digitalRead(KEY_HOME) == LOW || digitalRead(KEY_EXIT) == LOW || digitalRead(KEY_PREV) == LOW ||
         digitalRead(KEY_NEXT) == LOW || digitalRead(KEY_OK) == LOW;
}
// Buttons are active-low. Short press acts on release; holding MENU or OK past LONG_MS acts immediately.
// Long presses act as soon as the hold time is reached (no need to let go first); the key is then
// ignored until it is released, so letting go doesn't also count as a short press.
uint8_t keyHeld = 0;                                         // bit per key: already acted on, wait for release
static int keyBit(int k) { return k < 0 ? 0 : k == KEY_HOME ? 1 : k == KEY_EXIT ? 2 : k == KEY_PREV ? 4 : k == KEY_NEXT ? 8 : 16; }
// Rocker up/down are read by interrupts: a press counts the moment it happens (not on release), and taps made
// while the panel is busy redrawing are kept and applied afterwards instead of being lost.
volatile int navQueue = 0;                              // + next, - previous
volatile uint32_t navHighMs[2] = {0, 0}, navLastMs[2] = {0, 0};
// Pin level read straight from the GPIO input register: interrupt code must not call flash-resident functions.
#define NAV_LEVEL(pin) ((REG_READ(GPIO_IN_REG) >> (pin)) & 1)   // pins 4 and 6 are below 32
void IRAM_ATTR navEdge(int i, int pin, int dir) {
  uint32_t now = millis();
  if (NAV_LEVEL(pin) != LOW) { navHighMs[i] = now; return; }        // released (or a bounce)
  if (now - navHighMs[i] < 30 || now - navLastMs[i] < 90) return;      // contact bounce
  navLastMs[i] = now;
  if (navQueue * dir < 8) navQueue += dir;
}
void IRAM_ATTR navNextISR() { navEdge(0, KEY_NEXT, 1); }
void IRAM_ATTR navPrevISR() { navEdge(1, KEY_PREV, -1); }
void startNavInterrupts() {
  if (KEY_NEXT >= 0) attachInterrupt(digitalPinToInterrupt(KEY_NEXT), navNextISR, CHANGE);
  if (KEY_PREV >= 0) attachInterrupt(digitalPinToInterrupt(KEY_PREV), navPrevISR, CHANGE);
}

#if BOARD_NATIVE
// Native touch UI: tap a tab to open that page, swipe left / right for the next / previous page, tap the page's
// buttons; on enlarged older pages a tap is OK and a hold is OK-hold. Hold the tabs = page manager.
// Two fingers held 5 s = setup hotspot. On a dimmed screen the first touch only wakes it.
int tState = 0; int tx0 = 0, ty0 = 0, tx1 = 0, ty1 = 0; uint32_t touchT0 = 0, touchPollMs = 0, twoT0 = 0; bool tLongSent = false, twoSent = false;
int actionEvent(int act) {
  if (act >= HA_TAB0 && act < HA_TAB0 + NPG) { evArg = act - HA_TAB0; return EV_GOTO; }
  if (act >= HA_ROUTE0 && act < HA_ROUTE0 + NROUTES) { evArg = act - HA_ROUTE0; return EV_ROUTE; }
  if (act == HA_ALLROUTES) { evArg = -1; return EV_FVIEW; }
  if (act == HA_UPDGO) return EV_UPDGO;
  if (act == HA_UPDGO + 1) return EV_EXIT;                          // update prompt: Later
  if (act >= HA_FROUTE0 && act < HA_FROUTE0 + WSF_NROUTES) { evArg = act - HA_FROUTE0; return EV_FVIEW; }
  if (act >= HA_HOUR0 && act < HA_HOUR0 + 4) { evArg = act - HA_HOUR0; return EV_HOUR; }
  if (act == HA_RZOOM0 || act == HA_RZOOM0 + 1) { evArg = act - HA_RZOOM0; return EV_RZOOM; }
  if (act >= HA_LAYER0 && act < HA_LAYER0 + 5) { evArg = act - HA_LAYER0; return EV_RLAYER; }
  if (act >= HA_BOAT0 && act < HA_BOAT0 + 8) { evArg = tapVessel[act - HA_BOAT0]; return evArg >= 0 ? EV_BOAT : EV_NONE; }
  if (act == HA_CARDX) return EV_CARDX;
  if (act == HA_GEAR) return EV_GEAR;
  if (act > HA_DAY0 && act <= HA_DAY0 + 31) { evArg = act - HA_DAY0; return EV_DAY; }   // calendar: tap a day
  if (act == HA_FCVIEW0 || act == HA_FCVIEW0 + 1) { evArg = act - HA_FCVIEW0; return EV_FCVIEW; }
  if (act >= HA_ROW0 && act < HA_ROW0 + NPG) { evArg = act - HA_ROW0; return EV_PICK; }
  switch (act) {
    case HA_VOICE: return EV_OK;
    case HA_MOTIVATE: return EV_HOME;            // quote page: MENU = motivate me
    case HA_DEMOTIVATE: return EV_EXIT;          // quote page: EXIT = demotivate me
    case HA_MGR_UP: return EV_PREV;
    case HA_MGR_DOWN: return EV_NEXT;
    case HA_MGR_SHOW: return EV_OK;
    case HA_MGR_MOVE: return EV_OKLONG;
    case HA_MGR_SAVE: return EV_HOME;
  }
  return EV_NONE;
}
int touchEvent() {
  if (millis() - touchPollMs < 15) return EV_NONE;
  touchPollMs = millis();
  int x1 = 0, y1 = 0, x2 = 0, y2 = 0, n = display.touchRead(x1, y1, x2, y2);
  if (n > 1) {                                                          // two fingers: pinch on the ferry map, else setup after 5 s
    static float d0 = 0; float dd = hypotf(x1 - x2, y1 - y2);
    if (!twoT0) { twoT0 = millis(); d0 = dd; }
    else if (page == 0 && !managerOn && !twoSent && fabsf(dd - d0) > 70) {
      twoSent = true; tState = -1;
      if (dd < d0) { evArg = -1; return EV_FVIEW; }                    // pinch in: all routes
      if (fView < 0) { evArg = wsfRouteAt((x1 + x2) / 2, (y1 + y2) / 2); if (evArg < 0) evArg = 4; return EV_FVIEW; }   // pinch out: that route
      return EV_NONE;
    }
    else if (page == 3 && !managerOn && !twoSent && fabsf(dd - d0) > 70) {   // rain map: pinch in = zoom out, pinch out = Kitsap
      twoSent = true; tState = -1; evArg = dd < d0 ? 1 : 0; return EV_RZOOM;
    }
    else if (!twoSent && millis() - twoT0 >= 5000) { twoSent = true; tState = -1; return EV_SETUP; }
    tState = -1; return EV_NONE;
  }
  twoT0 = 0;
  if (n == 0) {                                                         // released
    int st = tState; tState = 0; twoSent = false;
    if (st != 1 || tLongSent) return EV_NONE;
    int dx = tx1 - tx0, dy = ty1 - ty0;
    if (abs(dx) > 80 && abs(dx) > abs(dy) * 2 && !managerOn) return dx < 0 ? EV_NEXT : EV_PREV;   // swipe
    if (page == 2 && !managerOn && ty0 < TAB_Y && abs(dy) > 60 && abs(dy) > abs(dx) * 3 / 2) {   // forecast: today <-> 3 days
      int v = dy < 0 ? 1 : 0; if (v == fcView) return EV_NONE; evArg = v; return EV_FCVIEW;
    }
    if (page == 0 && !managerOn && fView >= 0 && ty0 < TAB_Y && abs(dy) > 60 && abs(dy) > abs(dx) * 3 / 2) {   // ferry map: next route
      int v = fView + (dy < 0 ? 1 : -1); if (v < 0 || v >= WSF_NROUTES) return EV_NONE; evArg = v; return EV_FVIEW;
    }
    if (abs(dx) > 24 || abs(dy) > 24) return EV_NONE;                  // a drag that wasn't a swipe
    int act = hitAt(tx0, ty0);
    if (act != HA_NONE) return actionEvent(act);
    if (page == 0 && fView < 0 && !managerOn) { int r = wsfRouteAt(tx0, ty0); if (r >= 0) { evArg = r; return EV_FVIEW; } }   // tap a line on the map
    if (ty0 < TAB_Y && !managerOn && !nativeHas(page)) return EV_OK;     // enlarged older page: tap = OK
    return EV_NONE;
  }
  if (tState == 0) {                                                    // new touch
    touchT0 = millis(); tLongSent = false;
    if (blTouch()) { tState = -1; return EV_NONE; }                    // dimmed: only wakes the screen
    tState = 1; tx0 = tx1 = x1; ty0 = ty1 = y1;
    return EV_NONE;
  }
  if (tState == 1) {
    tx1 = x1; ty1 = y1;
    if (!tLongSent && millis() - touchT0 >= LONG_MS && abs(tx1 - tx0) < 24 && abs(ty1 - ty0) < 24 && !managerOn) {
      if (ty0 >= TAB_Y) { tLongSent = true; return EV_MENULONG; }        // hold the tabs: page manager
      if (!nativeHas(page)) { tLongSent = true; return EV_OKLONG; }     // enlarged older page: hold = OK-hold
    }
  }
  return EV_NONE;
}
#elif BOARD_TOUCH
// Touch strips (boards without buttons): PREV / NEXT act on touch-down; MENU / OK: tap = press, hold = long
// press; MENU + OK held together 5 s = setup hotspot. Zones come from boardZoneAt() in the board file.
int touchZone = 0; uint32_t touchT0 = 0, touchPollMs = 0; bool touchLongSent = false, touchComboSent = false;
int touchEvent() {
  if (millis() - touchPollMs < 20) return EV_NONE;
  touchPollMs = millis();
  int x1 = 0, y1 = 0, x2 = 0, y2 = 0, n = display.touchRead(x1, y1, x2, y2);
  int z1 = n > 0 ? boardZoneAt(x1, y1) : 0, z2 = n > 1 ? boardZoneAt(x2, y2) : 0;
  if (n > 1 && ((z1 == 3 && z2 == 4) || (z1 == 4 && z2 == 3))) {          // two fingers on MENU and OK
    if (touchZone != 99) { touchZone = 99; touchT0 = millis(); }
    else if (!touchComboSent && millis() - touchT0 >= 5000) { touchComboSent = true; return EV_SETUP; }
    return EV_NONE;
  }
  if (n == 0) {                                                         // released
    int z = touchZone; bool wasLong = touchLongSent;
    touchZone = 0; touchLongSent = touchComboSent = false;
    if (!wasLong && z == 3) return EV_HOME;
    if (!wasLong && z == 4) return EV_OK;
    return EV_NONE;
  }
  if (touchZone == 0) {                                                 // new touch
    touchT0 = millis();
    if (blTouch()) { touchZone = -1; return EV_NONE; }             // dimmed: this touch only wakes the screen
    touchZone = z1 ? z1 : -1;
    if (z1 == 1) return EV_PREV;
    if (z1 == 2) return EV_NEXT;
    return EV_NONE;
  }
  if (!touchLongSent && (touchZone == 3 || touchZone == 4) && millis() - touchT0 >= LONG_MS) {
    touchLongSent = true; return touchZone == 3 ? EV_MENULONG : EV_OKLONG;
  }
  return EV_NONE;
}
#endif
bool touchInZone(int z) {
#if BOARD_TOUCH
  int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
  if (display.touchRead(x1, y1, x2, y2) > 0) return boardZoneAt(x1, y1) == z;
#endif
  return false;
}
bool cancelPressed() { return keyDown(CANCEL_KEY) || touchInZone(3); }   // EXIT / KEY, or the MENU strip
bool okPressed() { return keyDown(KEY_OK) || touchInZone(4); }

int pollEvent() {
#if BOARD_TOUCH
  { int t = touchEvent(); if (t != EV_NONE) { lastKeyMs = millis(); return t; } }
#endif
  if (navQueue != 0) {
    noInterrupts(); int q = navQueue; navQueue -= q > 0 ? 1 : -1; interrupts();
    lastKeyMs = millis(); return q > 0 ? EV_NEXT : EV_PREV;
  }
  const int keys[] = {KEY_HOME, KEY_EXIT, KEY_OK};   // -1 = not on this board
  for (int k : keys) if (k >= 0 && !keyDown(k)) keyHeld &= ~keyBit(k);
  bool comboUsed = (keyHeld & keyBit(KEY_HOME)) && (keyHeld & keyBit(KEY_OK));
  if (!comboUsed && keyDown(KEY_HOME) && keyDown(KEY_OK)) {
    lastKeyMs = millis();
    bool go = setupComboHeld();
    keyHeld |= keyBit(KEY_HOME) | keyBit(KEY_OK);
    return go ? EV_SETUP : EV_NONE;
  }
  for (int k : keys) {
    if (!keyDown(k) || (keyHeld & keyBit(k))) continue;
    delay(15);
    if (!keyDown(k)) continue;
    uint32_t t0 = millis(); bool isLong = false;
    if (k == KEY_EXIT) { keyHeld |= keyBit(k); lastKeyMs = millis(); return EV_EXIT; }   // no long action: act on press
    while (keyDown(k)) {
      if (!comboUsed && keyDown(KEY_HOME) && keyDown(KEY_OK)) {
        lastKeyMs = millis(); bool go = setupComboHeld();
        keyHeld |= keyBit(KEY_HOME) | keyBit(KEY_OK);
        return go ? EV_SETUP : EV_NONE;
      }
      if ((k == KEY_HOME || k == KEY_OK) && millis() - t0 >= LONG_MS) { isLong = true; keyHeld |= keyBit(k); break; }
      delay(5);
    }
    lastKeyMs = millis();
    if (k == KEY_OK) return isLong ? EV_OKLONG : EV_OK;
    if (k == KEY_HOME) return isLong ? EV_MENULONG : EV_HOME;
    return EV_EXIT;
  }
  return EV_NONE;
}

// Boards with fewer buttons: KEY press = next page, BOOT hold = the second action (EXIT's job on the CrowPanel),
// and on the quote page BOOT press = motivate (MENU's job on the CrowPanel).
int remapEvent(int ev) {
#if KEY_EXIT < 0
  if (!managerOn && ev == EV_OKLONG) ev = EV_EXIT;     // no EXIT button: holding OK / BOOT does its job
#endif
#if BOARD_BUTTONS == 2
  if (ev == EV_HOME) ev = EV_NEXT;
  if (!managerOn && page == 10 && ev == EV_OK) ev = EV_HOME;
#endif
  return ev;
}

void enterManager() { managerOn = true; mgrCursor = 0; mgrGrab = false; drawNow(false); }
void leaveManager() {
  managerOn = false; mgrGrab = false; saveSettings();
  if (!pageOn(page)) page = firstPage();
  drawNow(false);                                  // leaving the manager: partial; the clean-up refresh comes when idle
}
void handleManager(int ev) {
  if (ev == EV_PICK) { if (!mgrGrab) mgrCursor = constrain(evArg, 0, NPG_LIVE - 1); refreshIfChanged(); return; }   // touch: tap a row
  int pos = mgrCursor;
  if (ev == EV_NEXT || ev == EV_PREV) {
    int d = ev == EV_NEXT ? 1 : -1, np = (pos + d + NPG_LIVE) % NPG_LIVE;
    if (mgrGrab) { uint8_t tmp = pgOrder[pos]; pgOrder[pos] = pgOrder[np]; pgOrder[np] = tmp; }
    mgrCursor = np;
  } else if (ev == EV_OK && !mgrGrab) {
    int pg = pgOrder[pos], bit = 1 << pg;
    if (!(pgMask & bit)) pgMask |= bit;
    else if (pgMask & ~bit) pgMask &= ~bit;          // keep at least one page on
  } else if (ev == EV_OK && mgrGrab) mgrGrab = false;
  else if (ev == EV_OKLONG) mgrGrab = !mgrGrab;
  else if (ev == EV_EXIT || ev == EV_MENULONG || ev == EV_HOME) { leaveManager(); return; }
  refreshIfChanged();
}

// ---------- main ----------
#define BOOT_TRACE(m) do { Serial.println(m); Serial.flush(); } while (0)
void setup() {
  Serial.begin(115200);
  delay(BOARD_EPAPER ? 500 : 3000);                 // LCD boards: time to open the serial monitor
  Serial.printf("household display start: %s (%s %s), firmware %s\n", BOARD_NAME, BOARD_TAG, VER_TAG, FW_VERSION);
  const int keys[] = {KEY_HOME, KEY_EXIT, KEY_PREV, KEY_NEXT, KEY_OK};
  for (int k : keys) if (k >= 0) pinMode(k, INPUT_PULLUP);
  BOOT_TRACE("boot: buttons");
  startNavInterrupts();
  BOOT_TRACE("boot: board init");
  boardInit();                                     // screen and board power (src/boards/board_<id>.h)
#if BOARD_NATIVE
  display.flushHook = nativeMonoFlush;              // older pages: enlarged above the tabs
#elif BOARD_TOUCH
  display.stripPainter = drawTouchStrips;
#endif
  BOOT_TRACE("boot: extras");
  extrasInit();

  if (resetHeldAtBoot()) { factoryReset(); Serial.println("factory reset"); }
  BOOT_TRACE("boot: settings");
  loadSettings();
  loadQuoteSwap();
  loadConfig();
  BOOT_TRACE("boot: wifi");
  page = firstPage(); fView = homeView();
  // Splash while it connects (at most 15 s), then the pages, with or without Wi-Fi (Mat, 2026-12-18).
  // No Wi-Fi saved: the welcome screen, then setup; "Later" goes to the pages and setup stays one hold away.
  uint32_t splashMs = millis();
  render(drawSplashA, false, true);
  if (cfgSsid.length() == 0) { if (runWelcome()) runSetup(""); }
  else connectWifiWait(SPLASH_MAX_MS - min(SPLASH_MAX_MS, millis() - splashMs));
  wifiUpUI = WiFi.status() == WL_CONNECTED; wifiEverUp = wifiUpUI;
  configTzTime(TZ_PACIFIC, "pool.ntp.org", "time.nist.gov");
  for (int i = 0; i < 20 && wifiUpUI && !timeOk(); i++) delay(250);
  BOOT_TRACE("boot: servers");
  startHomeServer();
  startOTA();
  taskDue[T_FERRY] = millis() + taskEvery[T_FERRY]; taskDue[T_WEATHER] = taskDue[T_TIDES] = taskDue[T_CAL] = taskDue[T_HORO] = 0;
  BOOT_TRACE("boot: first ferry fetch");
  bool ok = wifiUpUI && runTask(T_FERRY);           // ferry data first, then draw; the rest loads in the background
  if (!ok) taskDue[T_FERRY] = millis() + 30000UL;
  if (WiFi.status() == WL_CONNECTED) esp_ota_mark_app_valid_cancel_rollback();   // new firmware reached WiFi: keep it
  BOOT_TRACE("boot: first draw");
  drawNow(true);
}

// After a firmware update the bootloader waits for the new app to say it works (see setup()); if it
// restarts before that, the previous version comes back. (Only when the board's bootloader has rollback on.)
extern "C" bool verifyRollbackLater() { return true; }

bool pendingDraw = false; uint32_t drawAt = 0;
#if !BOARD_NATIVE
// ---------- page navigation on the 5-button e-paper board (Mat, 2026-12-14) ----------
// UP/DOWN move between pages. MENU (or OK) goes inside a page; there UP/DOWN step through its views
// (routes, maps, days...) and OK does the page's extra action (boat cards, next hour). EXIT goes back to the
// pages; EXIT again, or MENU twice quickly, goes home to the ferry page. Hold MENU: page manager.
// Replaces the 1.10.0 scheme (OK = first view action, EXIT = second); the old handlers below stay for other boards.
bool navInside = false;
const bool NAV5 = !BOARD_NATIVE && KEY_PREV >= 0 && KEY_EXIT >= 0;
bool pageHasInside(int p) { return p == 0 || p == 1 || p == 2 || p == 3 || p == 4 || p == 5 || p == 10; }
String navHint() {
  String dot = String("  ") + DOT + "  ";
  switch (page) {
    case 0: return boatCard >= 0 ? String("BOAT") + dot + "EXIT CLOSE" : String("ROUTE") + dot + "OK BOATS" + dot + "EXIT";
    case 1: return String("ROUTE") + dot + "EXIT";
    case 2: return String("VIEW") + dot + "EXIT";
    case 3: return String("MAP") + dot + "OK HOUR" + dot + "EXIT";
    case 4: return String("DAY") + dot + "EXIT";
    case 5: return String("VOICE") + dot + "EXIT";
    case 10: return String("MOTIVATE / DEMOTIVATE") + dot + "EXIT";       // UP motivates, DOWN demotivates
  }
  return "EXIT";
}
static void navLeave() {                                           // views that only make sense inside reset
  if (page == 4) calSel = -1;
  if (page == 2) fcView = 0;
  if (page == 0) boatCard = -1;
  navInside = false;
}
static void navHome() { navLeave(); page = firstPage(); fView = homeView(); radarHour = 0; quoteReveal = false; }
static void navStep(int d) {                                       // UP = -1, DOWN = +1, inside a page
  switch (page) {
    case 0:
      if (boatCard >= 0) { int list[8], n = ferryBoatsE(list, 8), at = 0; for (int i = 0; i < n; i++) if (list[i] == boatCard) at = i;
        if (n) boatCard = list[(at + d + n) % n]; boatCardMs = millis(); }
      else { static const int order[WSF_NROUTES] = {4, 5, 6, 7, 0, 1, 2, 3};   // home first, then south, then round from the north
        int cur = fView < 0 ? 4 : fView, at = 0; for (int i = 0; i < WSF_NROUTES; i++) if (order[i] == cur) at = i;
        fView = order[(at + d + WSF_NROUTES) % WSF_NROUTES]; fViewMs = millis();
        if (fView != 4) for (int k = 0; k < WSF_ROUTES[fView].nTerm; k++) if (!tdepMs[WSF_ROUTES[fView].term[k]]) { taskDue[T_FERRY] = millis() + 300; break; } }
      break;
    case 1:
      routeSel = (routeSel + d + NROUTES) % NROUTES; saveSettings();
      if (!routeCacheLoad(routeSel)) { nSchedA = nSchedB = 0; schedOk = false; }
      taskDue[T_FERRY] = millis() + 1500; break;
    case 2: fcView = d > 0 ? 1 : 0; break;
    case 3: { int k = rainZoom * 3 + (rainLayer == 1 || rainLayer == 2 ? rainLayer : 0); k = (k + d + 6) % 6; rainZoom = k / 3; rainLayer = k % 3; } break;
    case 4: { long today = nowWall() / 86400L; calSel = constrain(calSel + d, today, today + 13); calSelMs = millis(); } break;
    case 5: { long dn = localDayNumber(); if (dn != voiceBumpDay) { voiceBumpDay = dn; voiceBump = 0; } voiceBump += d > 0 ? 1 : 3; } break;   // 4 voices: +3 = back one
    case 10: if (quoteSwap(d < 0 ? 1 : 0)) quoteReveal = false; break;
  }
}
// Returns true when the event was used here.
bool navEvent(int ev) {
  if (!NAV5 || managerOn) return false;
  static uint32_t lastMenuMs = 0;
  uint32_t now = millis();
  if (ev == EV_HOME) {
    if (now - lastMenuMs < 700) { lastMenuMs = 0; navHome(); pendingDraw = true; drawAt = now; return true; }   // MENU twice: home
    lastMenuMs = now;
    if (!navInside && pageHasInside(page)) { navInside = true; if (page == 4) { calSel = nowWall() / 86400L; calSelMs = now; } }
    pendingDraw = true; drawAt = now + 450;                         // wait out a second MENU press before drawing
    return true;
  }
  if (ev == EV_EXIT) {
    if (navInside && page == 0 && boatCard >= 0) boatCard = -1;   // a boat card closes first
    else if (navInside) navLeave();
    else navHome();
    pendingDraw = true; drawAt = now + 60; return true;
  }
  if (ev == EV_OK) {
    if (!navInside) { if (pageHasInside(page)) { navInside = true; if (page == 4) { calSel = nowWall() / 86400L; calSelMs = now; } } }
    else if (page == 0) {                                           // boat cards, one boat per press
      int list[8], n = ferryBoatsE(list, 8), at = -1; for (int i = 0; i < n; i++) if (list[i] == boatCard) at = i;
      boatCard = boatCard < 0 ? (n ? list[0] : -1) : at >= 0 && at + 1 < n ? list[at + 1] : -1; boatCardMs = now;
    }
    else if (page == 3) radarHour = (radarHour + 1) % 4;
    pendingDraw = true; drawAt = now + 60; return true;
  }
  if (navInside && (ev == EV_NEXT || ev == EV_PREV)) { navStep(ev == EV_NEXT ? 1 : -1); pendingDraw = true; drawAt = now + 120; return true; }
  return false;
}
#else
bool navInside = false;                                            // the P4 is touch-only: no inside mode
String navHint() { return ""; }
bool navEvent(int) { return false; }
static void navLeave() { navInside = false; }
#endif

// Touches, button presses and redraws. Runs from loop() and also while a network request is in flight
// (uiPump, from netGet), so a slow server never freezes the screen; nested = called from uiPump.
void uiStep(bool nested) {
  int ev = remapEvent(pollEvent());
  if (ev == EV_SETUP && nested) ev = EV_NONE;                   // setup takes over the screen: only from the main loop
  if (ev == EV_SETUP) { managerOn = false; runSetup(""); startHomeServer(); startOTA(); drawNow(true); ev = EV_NONE; }
  if (ev != EV_NONE && ev != EV_SETUP && updPromptShown()) { if (!nested) updPromptKey(ev); ev = EV_NONE; }   // update prompt: OK / Install, else later
  if (ev != EV_NONE && wifiWarnOn && !managerOn) { wifiWarnOn = false; wifiWarnDismissed = true; pendingDraw = true; drawAt = millis(); ev = EV_NONE; }   // any key / tap closes the Wi-Fi warning
  if (ev != EV_NONE && navEvent(ev)) ev = EV_NONE;                // 5-button e-paper: pages / inside a page
  if (ev != EV_NONE) {
    if (managerOn) handleManager(ev);
    else if (ev == EV_NEXT || ev == EV_PREV) {
      static uint32_t lastNavMs = 0; uint32_t gap = millis() - lastNavMs; lastNavMs = millis();
      page = stepPage(page, ev == EV_NEXT ? 1 : -1); radarHour = 0; quoteReveal = false;
      pendingDraw = true;
      drawAt = millis() + (BOARD_TOUCH || (gap > 600 && navQueue == 0) ? 0 : NAV_SETTLE_MS);   // single press / swipe: draw now; quick rocker repeats collapse
    } else if (ev == EV_HOME && page == 10) { if (quoteSwap(1)) { quoteReveal = false; pendingDraw = true; drawAt = millis(); } }   // quote: MENU = motivate me
    else if (ev == EV_EXIT && page == 10) { if (quoteSwap(0)) { quoteReveal = false; pendingDraw = true; drawAt = millis(); } }   // quote: EXIT = demotivate me
    else if (ev == EV_HOME) { page = firstPage(); radarHour = 0; pendingDraw = true; drawAt = millis() + NAV_SETTLE_MS; }
    else if (ev == EV_MENULONG) { pendingDraw = false; enterManager(); }
    else if (ev == EV_GOTO) { if (evArg != page && pageOn(evArg)) { page = evArg; radarHour = 0; pendingDraw = true; drawAt = millis(); } }
    else if (ev == EV_FVIEW) {                                   // ferry map: all routes / a route
      int v = constrain(evArg, -1, WSF_NROUTES - 1);
      if (v != fView) { fView = v; pendingDraw = true; drawAt = millis();
        if (v >= 0 && v != 4) for (int k = 0; k < WSF_ROUTES[v].nTerm; k++) if (!tdepMs[WSF_ROUTES[v].term[k]]) { taskDue[T_FERRY] = millis() + 300; break; } }
    }
    else if (ev == EV_HOUR) { if (evArg != radarHour) { radarHour = evArg; pendingDraw = true; drawAt = millis(); } }
#if BOARD_NATIVE
    else if (ev == EV_RZOOM) { if (evArg != rainZoom) { rainZoom = evArg; pendingDraw = true; drawAt = millis(); } }
    else if (ev == EV_RLAYER) { if (evArg != rainLayer) { rainLayer = evArg; pendingDraw = true; drawAt = millis(); } }
    else if (ev == EV_BOAT) { boatCard = evArg; boatCardMs = millis(); pendingDraw = true; drawAt = millis(); }
    else if (ev == EV_CARDX) { boatCard = -1; pendingDraw = true; drawAt = millis(); }
    else if (ev == EV_FCVIEW) { fcView = evArg; pendingDraw = true; drawAt = millis(); }
    else if (ev == EV_GEAR) { pendingDraw = false; enterManager(); }          // settings gear (Mat, 2026-12-08): the page manager
#endif
    else if (ev == EV_DAY && page == 4) {                          // calendar (P4): tap a day; tap it again for "coming up"
      struct tm lt; getLocalTime(&lt, 50); long d = daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, evArg);
      calSel = d == calSel ? -1 : d; calSelMs = millis(); pendingDraw = true; drawAt = millis();
    }
#if !BOARD_NATIVE                                                  // the P4 build has no ferryBoatsE (ferry_e.ino): compile this only here
    else if ((ev == EV_OK || ev == EV_EXIT) && page == 0 && !BOARD_NATIVE) {   // ferry: OK next route, EXIT boat cards (2026-12-09)
      if (boatCard >= 0 && ev == EV_OK) boatCard = -1;                         // a card is open: OK closes it
      else if (ev == EV_OK) {
        static const int order[WSF_NROUTES] = {5, 6, 7, 0, 1, 2, 3, 4};      // from Bainbridge, south, then round from the north
        int cur = fView < 0 ? 4 : fView, nx = 4; for (int i = 0; i < WSF_NROUTES; i++) if (order[i] == cur) nx = order[(i + 1) % WSF_NROUTES];
        fView = nx; fViewMs = millis();
        if (nx != 4) for (int k = 0; k < WSF_ROUTES[nx].nTerm; k++) if (!tdepMs[WSF_ROUTES[nx].term[k]]) { taskDue[T_FERRY] = millis() + 300; break; }
      } else {
        int list[8], n = ferryBoatsE(list, 8), at = -1; for (int i = 0; i < n; i++) if (list[i] == boatCard) at = i;
        boatCard = boatCard < 0 ? (n ? list[0] : -1) : at >= 0 && at + 1 < n ? list[at + 1] : -1;
        boatCardMs = millis();
      }
      pendingDraw = true; drawAt = millis() + 60;
    }
#endif
    else if ((ev == EV_OK || ev == EV_EXIT) && page == 2 && !BOARD_NATIVE) {   // weather: today <-> 3 days + days 4-10
      fcView = ev == EV_EXIT ? 0 : 1 - fcView; pendingDraw = true; drawAt = millis() + 60;
    }
    else if ((ev == EV_OK || ev == EV_EXIT) && page == 4) {        // calendar: OK steps through the next two weeks, EXIT goes back
      long today = nowWall() / 86400L;
      if (ev == EV_EXIT) calSel = -1;
      else calSel = calSel < 0 ? today : calSel + 1 > today + 13 ? -1 : calSel + 1;
      calSelMs = millis(); pendingDraw = true; drawAt = millis() + 120;
    }
    else if (ev == EV_ROUTE) {
      if (evArg != routeSel) { routeSel = constrain(evArg, 0, NROUTES - 1); saveSettings();
        if (!routeCacheLoad(routeSel)) { nSchedA = nSchedB = 0; schedOk = false; }   // cached: shows at once
        taskDue[T_FERRY] = millis() + 1500; pendingDraw = true; drawAt = millis(); }
    }
    else if (ev == EV_EXIT && page == 3 && !BOARD_NATIVE) {         // weather map: next map (Kitsap rain, temp, wind, then the Sound)
      int k = rainZoom * 3 + (rainLayer == 1 || rainLayer == 2 ? rainLayer : 0); k = (k + 1) % 6;
      rainZoom = k / 3; rainLayer = k % 3; pendingDraw = true; drawAt = millis() + 60;
    }
    else if (ev == EV_OK || ev == EV_EXIT) {                       // EXIT does the same as OK (firmer button)
      if (page == 3) { radarHour = (radarHour + 1) % 4; pendingDraw = true; drawAt = millis() + 120; }
      else if (page == 5) { long dn = localDayNumber(); if (dn != voiceBumpDay) { voiceBumpDay = dn; voiceBump = 0; } voiceBump++; pendingDraw = true; drawAt = millis() + 60; }   // horoscope: next voice
      else if (page == 1) {                                       // sailings page: next route
        routeSel = (routeSel + 1) % NROUTES; saveSettings();
        if (!routeCacheLoad(routeSel)) { nSchedA = nSchedB = 0; schedOk = false; }   // cached: shows at once
        taskDue[T_FERRY] = millis() + 1500;                         // then fresh car spaces
        pendingDraw = true; drawAt = millis();
      }
    }
  }
  if (boatCard >= 0 && millis() - boatCardMs > 30000UL) { boatCard = -1; pendingDraw = true; drawAt = millis(); }   // card closes itself after 30 s
#if !BOARD_NATIVE
  if (fView != homeView() && page == 0 && millis() - fViewMs > 300000UL && millis() - lastKeyMs > 300000UL) { fView = homeView(); pendingDraw = true; drawAt = millis(); }   // back to the home route after 5 min
#endif
  { static int lastPage = -1; if (page != lastPage) { lastPage = page; calSel = -1; navInside = false; if (!BOARD_NATIVE) fcView = 0; } }   // page views reset when leaving            // a picked day resets when leaving the calendar
  if (calSel >= 0 && !navInside && millis() - calSelMs > 120000UL) { calSel = -1; pendingDraw = true; drawAt = millis(); }   // and after 2 min
  if (navInside && millis() - lastKeyMs > 120000UL) { navLeave(); pendingDraw = true; drawAt = millis(); }   // inside a page: back out after 2 min idle
  if (pendingDraw && (int32_t)(millis() - drawAt) >= 0) { pendingDraw = false; refreshIfChanged(); }
  blPoll();                                                          // backlight: night dim, sleep, tap to wake
}
bool inPump = false;
void uiPump() { if (inPump) return; inPump = true; uiStep(true); inPump = false; }

// Wi-Fi in the background (Mat, 2026-12-18): retry every 20 s without blocking; the header icon is crossed out after
// 5 s down; the warning pops up after 1 min and goes away by itself when Wi-Fi is back.
void wifiMonitor() {
  static uint32_t downSince = 0, lastTry = 0;
  static bool wasUp = WiFi.status() == WL_CONNECTED;
  bool up = WiFi.status() == WL_CONNECTED;
  if (up) {
    if (!wasUp) {                                                 // back: servers, clock, and fresh data now
      Serial.println("WiFi back: " + WiFi.localIP().toString());
      startHomeServer(); startOTA(); configTzTime(TZ_PACIFIC, "pool.ntp.org", "time.nist.gov");
      for (int i = 0; i < NTASKS; i++) taskDue[i] = millis() + i * 1500UL;
      if (!wifiEverUp) esp_ota_mark_app_valid_cancel_rollback();
      wifiEverUp = true;
    }
    downSince = 0; wifiWarnDismissed = false;
    if (!wifiUpUI || wifiWarnOn) { wifiUpUI = true; wifiWarnOn = false; pendingDraw = true; drawAt = millis(); }
  } else {
    if (!downSince) { downSince = millis(); wifiLostAt = timeOk() ? (uint32_t)nowWall() : 0; }
    if (wifiUpUI && millis() - downSince > 5000) { wifiUpUI = false; pendingDraw = true; drawAt = millis(); }
    if (!wifiWarnOn && !wifiWarnDismissed && cfgSsid.length() && millis() - downSince > WIFI_WARN_MS && !inSetup) { wifiWarnOn = true; pendingDraw = true; drawAt = millis(); }
    if (cfgSsid.length() && millis() - lastTry > WIFI_RETRY_MS) {
      lastTry = millis();
      WiFi.mode(WIFI_STA);
      WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());             // returns at once; the connection comes in the background
    }
  }
  wasUp = up;
}

void loop() {
  wifiMonitor();
  serviceServer();
  ArduinoOTA.handle();
  uiStep(false);
  if (!managerOn) runTasks();
  if (!managerOn) updTick();
  if (extrasPoll(false) && !pendingDraw) refreshIfChanged();      // indoor sensor / battery changed
  if (!pendingDraw) maintainPanel();
  delay(15);
}
