// Phone setup (2026-11-30). No app and no server: the display runs its own hotspot and setup page.
//
//   1. First boot, or WiFi fails for 30 s, or MENU+OK held 5 s  -> setup mode.
//      The display shows a QR code; scanning it joins the hotspot and the phone opens the setup page by itself.
//   2. The page asks for the display's name, home WiFi, town/ZIP, WSDOT key, optional calendar link and
//      horoscope key, pages and home route. Everything is saved on the device (Preferences "cfg").
//   3. The display joins the home WiFi, looks up the town, tests the WSDOT key and shows the result
//      with a second QR code for the settings page on the home network (http://<name>.local, PIN on screen).
//   4. That settings page changes the same things later and takes firmware updates (.bin upload).
//
// Hold EXIT while plugging in (5 s) = factory reset (clears settings, opens setup).
// Values in secrets.h (if present) are only used as first-boot defaults, so an existing unit keeps working.

#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include "qr.h"

WebServer server(80);
DNSServer dns;
bool serverOn = false, inSetup = false, pendingJoin = false;
String setupSsid, setupPass, setupMsg;
int nScan = 0; String scanNames[16]; int scanRssi[16];
const uint32_t SETUP_TIMEOUT_MS = 15UL * 60 * 1000;

// ---------- stored settings ----------
void loadConfig() {
  Preferences p; p.begin("cfg", true);
  cfgName  = p.getString("name", "Next Boat");
  cfgSsid  = p.getString("ssid", WIFI_SSID);
  cfgPass  = p.getString("pass", WIFI_PASS);
  cfgPlace = p.getString("place", "Bainbridge Island");
  cfgWsdot = p.getString("wsdot", WSDOT_CODE);
  cfgIcal  = p.getString("ical", ICAL_URL);
  cfgAstro = p.getString("astro", FREE_ASTRO_KEY);
  HOME_LAT = p.getFloat("lat", 47.6262f);
  HOME_LON = p.getFloat("lon", -122.5212f);
  cfgDark  = p.getUChar("dark", 1);
  cfgPin   = p.getString("pin", "");
  cfgNudges = p.getUChar("nudges", 1);
  cfgMapRoute = constrain((int)p.getUChar("maproute", 4), 0, WSF_NROUTES - 1);
  cfgUpdCh = constrain((int)p.getUChar("updch", 0), 0, 2);
  cfgBday  = p.getString("bday", "");
  cfgBtime = p.getString("btime", "");
  cfgSign  = p.getUChar("sign", 3);
  cfgVoice = p.getUChar("voice", 0);
  cfgBlDay = p.getUChar("blday", 100); cfgBlNight = p.getUChar("blnight", 15); cfgBlMode = p.getUChar("blmode", 1);
  cfgBlWake = p.getUChar("blwake", 60); cfgBlSleep = p.getUChar("blsleep", 0);
  cfgBlFrom = p.getString("blfrom", "21:00"); cfgBlTo = p.getString("blto", "06:30");
  cfgSlFrom = p.getString("slfrom", "23:00"); cfgSlTo = p.getString("slto", "06:00");
  p.end();
  if (cfgPin.length() != 4) { cfgPin = String(1000 + esp_random() % 9000); Preferences q; q.begin("cfg", false); q.putString("pin", cfgPin); q.end(); }
  LOC_NAME = cfgPlace; LOC_NAME.toUpperCase();
  int comma = LOC_NAME.indexOf(','); if (comma > 0) LOC_NAME = LOC_NAME.substring(0, comma);
}
void saveConfig() {
  Preferences p; p.begin("cfg", false);
  p.putString("name", cfgName); p.putString("ssid", cfgSsid); p.putString("pass", cfgPass);
  p.putString("place", cfgPlace); p.putString("wsdot", cfgWsdot); p.putString("ical", cfgIcal); p.putString("astro", cfgAstro);
  p.putFloat("lat", HOME_LAT); p.putFloat("lon", HOME_LON); p.putUChar("dark", cfgDark);
  p.putString("bday", cfgBday); p.putString("btime", cfgBtime); p.putUChar("sign", cfgSign); p.putUChar("voice", cfgVoice);
  p.putUChar("nudges", cfgNudges); p.putUChar("maproute", cfgMapRoute); p.putUChar("updch", cfgUpdCh); p.putUChar("blday", cfgBlDay); p.putUChar("blnight", cfgBlNight); p.putUChar("blmode", cfgBlMode);
  p.putUChar("blwake", cfgBlWake); p.putUChar("blsleep", cfgBlSleep);
  p.putString("blfrom", cfgBlFrom); p.putString("blto", cfgBlTo); p.putString("slfrom", cfgSlFrom); p.putString("slto", cfgSlTo);
  p.end();
}
void factoryReset() {
  Preferences p; p.begin("cfg", false); p.clear(); p.end();
  Preferences q; q.begin("disp", false); q.clear(); q.end();
}

// "Living Room 2" -> "living-room-2" (for kitchen.local style addresses and the hotspot name)
String slugName(const String& s, bool lower) {
  String o; bool dash = false;
  for (unsigned i = 0; i < s.length() && o.length() < 20; i++) {
    char c = s.charAt(i);
    if (isalnum((unsigned char)c)) { o += lower ? (char)tolower(c) : c; dash = false; }
    else if (!dash && o.length()) { o += '-'; dash = true; }
  }
  while (o.endsWith("-")) o.remove(o.length() - 1);
  return o.length() ? o : String("nextboat");
}
String htmlEsc(const String& s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c;
  }
  return o;
}
String urlEnc(const String& s) {
  const char* hex = "0123456789ABCDEF"; String o;
  for (unsigned i = 0; i < s.length(); i++) {
    uint8_t c = s.charAt(i);
    if (isalnum(c) || c == '-' || c == '.' || c == '_') o += (char)c; else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
  }
  return o;
}
String masked(const String& s) { return s.length() ? String("saved, ends ") + s.substring(s.length() > 4 ? s.length() - 4 : 0) : String("not set"); }

// ---------- QR drawing ----------
// Draws a QR code with its top-left at (x, y) and returns its width in pixels. Quiet zone included (2 modules).
int drawQR(const String& text, int x, int y, int maxPx) {
  static QR q;
  if (!q.encode(text.c_str())) { tx(x, y, "QR too long", F_BODY); return 0; }
  int n = q.size + 4, s = maxPx / n; if (s < 1) s = 1;
  display.fillRect(x, y, n * s, n * s, WHT);
  for (int r = 0; r < q.size; r++)
    for (int c = 0; c < q.size; c++)
      if (q.get(c, r)) display.fillRect(x + (c + 2) * s, y + (r + 2) * s, s, s, BLK);
  return n * s;
}
String wifiQR(const String& ssid, const String& pass) {   // WIFI:...; format; escape \ ; , : "
  auto esc = [](const String& s) { String o; for (unsigned i = 0; i < s.length(); i++) { char c = s.charAt(i); if (strchr("\\;,:\"", c)) o += '\\'; o += c; } return o; };
  return String("WIFI:T:WPA;S:") + esc(ssid) + ";P:" + esc(pass) + ";;";
}


// ---------- splash and welcome (mockups, Mat 2026-12-18: a fast splash, then a setup walkthrough) ----------
// A ferry seen side-on, s = scale (1 = 150 px long), in colour c on background bg.
void ferryIconA(int cx, int cy, float s, uint16_t c, uint16_t bg) {
  int L = 150 * s, H = 20 * s, x0 = cx - L / 2, y0 = cy;
  display.fillTriangle(x0, y0, x0 + L, y0, x0 + L - 12 * s, y0 + H, c);          // hull, raked at both ends
  display.fillTriangle(x0, y0, x0 + 12 * s, y0 + H, x0 + L - 12 * s, y0 + H, c);
  display.fillRect(x0 + 18 * s, y0 - 14 * s, L - 36 * s, 14 * s, c);             // car deck
  display.fillRect(x0 + 32 * s, y0 - 28 * s, L - 64 * s, 14 * s, c);             // passenger deck
  for (int i = 0; i < 7; i++) display.fillRect(x0 + 38 * s + i * 11 * s, y0 - 24 * s, 6 * s, 5 * s, bg);   // windows
  display.fillRect(cx - 14 * s, y0 - 40 * s, 28 * s, 12 * s, c);                  // wheelhouse
  display.fillRect(cx - 3 * s, y0 - 52 * s, 6 * s, 12 * s, c);                    // stack
  for (int k = 0; k < 3; k++)                                                      // water
    for (int x = x0 - 20; x < x0 + L + 20; x++) display.drawPixel(x, y0 + H + 8 * s + k * 7 * s + 2.5f * sinf((x + k * 9) * 0.12f), c);
}
// The Wi-Fi warning, drawn over whatever page is showing (2026-12-18)
void drawWifiWarnA() {
  int x = 60, y = 88, w = 280, h = 116;
  display.fillRect(x - 3, y - 3, w + 6, h + 6, WHT);
  display.drawRect(x, y, w, h, BLK); display.drawRect(x + 1, y + 1, w - 2, h - 2, BLK); display.drawRect(x + 2, y + 2, w - 4, h - 4, BLK);
  wifiIconA(x + 16, y + 17, false, BLK);
  tx(x + 42, y + 12, "Wi-Fi is down", F_T20);
  struct tm lt; localtime_r((time_t*)&wifiLostAt, &lt); int h12 = lt.tm_hour % 12 ? lt.tm_hour % 12 : 12;
  char tb[24]; snprintf(tb, sizeof tb, "%d:%02d %s", h12, lt.tm_min, lt.tm_hour < 12 ? "AM" : "PM");
  tx(x + 16, y + 46, wifiEverUp && wifiLostAt ? String("Showing what it had at ") + tb + "." : String("No data yet: it hasn't connected."), F_BODY);
  tx(x + 16, y + 60, "It reconnects by itself, and this", F_BODY);
  tx(x + 16, y + 74, "goes away when it's back.", F_BODY);
  tx(x + w - 14, y + h - 18, "ANY BUTTON  DISMISS", F_LAB, 'r', 1);
}
void drawSplashA() {
  ferryIconA(200, 118, 1.0f, BLK, WHT);
  tx(200, 172, "Next Boat", F_T30, 'm');
  tx(200, 212, String("FERRIES  ") + DOT + "  WEATHER  " + DOT + "  YOUR DAY", F_LAB, 'm', 1);
  tx(200, 280, String("VERSION ") + FW_VERSION, F_LAB, 'm', 1);
}
void drawWelcomeA() {
  hdrA(String("NEXT BOAT  ") + DOT + "  WELCOME", "STEP 1 OF 3");
  tx(12, 30, "Hello.", F_T30);
  ferryIconA(320, 66, 0.45f, BLK, WHT);
  tx(12, 76, "This device shows the next ferry,", F_T14);
  tx(12, 94, "the weather and your day at a glance.", F_T14);
  hline(12, 388, 122);
  tx(12, 132, "SETUP TAKES ABOUT 3 MINUTES. YOU'LL NEED:", F_LAB, 'l', 1);
  const char* need[3] = {"Your phone", "Your Wi-Fi password (2.4 GHz Wi-Fi)", "A free WSDOT ferry key (setup links to it)"};
  for (int i = 0; i < 3; i++) { display.fillRect(16, 156 + i * 24, 6, 6, BLK); tx(30, 150 + i * 24, need[i], F_T14); }
  hline(12, 388, 272);
  tx(12, 280, BTN_BACK "  LATER", F_LAB, 'l', 1);
  tx(388, 280, BTN_OK "  START", F_LAB, 'r', 1);
}

// ---------- display screens ----------
void drawSetupScreen() {
  hdrA(String("NEXT BOAT  ") + DOT + "  SETUP", "STEP 2 OF 3");
  drawQR(wifiQR(setupSsid, setupPass), 8, 28, 172);
  int x = 196;
  // wording: Mat, 2026-12-18
  tx(x, 30, String("1  ") + DOT + "  CONNECT YOUR PHONE", F_LAB, 'l', 1);
  tx(x, 44, "Scan with your phone's camera", F_BODY);
  tx(x, 56, "to connect, or join this Wi-Fi:", F_BODY);
  tx(x, 70, fitText(setupSsid, F_T17, 192), F_T17);
  { int w = tx(x, 92, "Password", F_BODY); tx(x + w + 8, 90, setupPass, F_T14M); }
  hline(x, 388, 110);
  tx(x, 118, String("2  ") + DOT + "  SETUP OPENS ON YOUR PHONE", F_LAB, 'l', 0);
  tx(x, 132, "If it doesn't, open a browser", F_BODY);
  { int w = tx(x, 146, "and go to", F_BODY); tx(x + w + 6, 144, "192.168.4.1", F_T14M); }
  if (setupMsg.length()) {
    hline(x, 388, 168);
    // wrap the status message over up to 4 lines
    String w = "", ln = ""; int y = 178, lines = 0; String t = setupMsg + " ";
    for (unsigned i = 0; i < t.length() && lines < 4; i++) {
      char c = t.charAt(i); if (c != ' ') { w += c; continue; }
      String cand = ln.length() ? ln + " " + w : w;
      if (tw(F_T11, cand) <= 192) ln = cand; else { tx(x, y, ln, F_T11); y += 16; lines++; ln = w; }
      w = "";
    }
    if (ln.length() && lines < 4) tx(x, y, ln, F_T11);
  }
  hline(12, 388, 272);
  tx(12, 280, HINT_CANCEL, F_LAB, 'l', 1);
  tx(388, 280, "CLOSES IN 15 MIN", F_LAB, 'r', 1);
}
bool doneKeyOk = false, doneGeoOk = false;
void drawDoneScreen() {
  String nm = cfgName; nm.toUpperCase();
  hdrA(nm + "  " + DOT + "  CONNECTED", "STEP 3 OF 3");
  tx(14, 40, "All set.", F_T30);
  const char* mark[2] = {"-", "OK"};
  int y = 92;
  auto row = [&](bool ok, const String& s) { tx(14, y, ok ? "OK" : "--", F_LAB, 'l', 1); tx(40, y - 2, fitText(s, F_T14, 170), F_T14); y += 24; };
  row(true, String("WiFi  ") + cfgSsid);
  row(doneKeyOk, doneKeyOk ? String("WSDOT key accepted") : String("WSDOT key not accepted"));
  row(doneGeoOk, doneGeoOk ? String("Weather for ") + cfgPlace : String("Town not found, using last"));
  row(cfgIcal.length() > 0, cfgIcal.length() ? String("Calendar link saved") : String("Calendar not set"));
  (void)mark;
  if (KEY_PREV >= 0) {                                               // the buttons, once (Mat, 2026-12-18)
    hline(14, 220, 196); tx(14, 204, "THE BUTTONS", F_LAB, 'l', 1);
    tx(14, 218, "UP / DOWN   change page", F_BODY); tx(14, 232, BTN_MENU "   go into a page", F_BODY); tx(14, 246, BTN_BACK "   back out, then home", F_BODY);
  }
  String host = slugName(cfgName, true) + ".local";
  int qw = drawQR(String("http://") + WiFi.localIP().toString() + "/?pin=" + cfgPin, 244, 28, 132);
  int cx = 244 + qw / 2;                                             // wording: Mat, 2026-12-18
  tx(cx, 32 + qw, "TO CHANGE SETTINGS", F_LAB, 'm', 1);
  tx(cx, 46 + qw, "later, scan this or go to", F_BODY, 'm');
  tx(cx, 58 + qw, host, F_BODY, 'm');
  tx(cx, 70 + qw, String("or ") + WiFi.localIP().toString(), F_BODY, 'm');
  tx(cx, 84 + qw, String("PIN ") + cfgPin, F_T14M, 'm');
  hline(12, 388, 272);
  tx(12, 280, "STARTING IN 30 S", F_LAB, 'l', 1);
  tx(388, 280, BTN_OK "  GO NOW", F_LAB, 'r', 1);
}
String updMsg;
void drawUpdateScreen() {
  hdrA(String("NEXT BOAT  ") + DOT + "  UPDATE", nowStr());
  tx(200, 110, "Updating firmware", F_T20, 'm');
  tx(200, 146, updMsg, F_T14, 'm');
  tx(200, 176, "Keep it plugged in", F_BODY, 'm');
}

// ---------- network checks after setup ----------
bool geocodePlace() {
  String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=" + urlEnc(cfgPlace);
  WiFiClientSecure c; c.setInsecure(); HTTPClient h; h.setTimeout(10000);
  if (!h.begin(c, url)) return false;
  int code = h.GET(); String b = code == 200 ? h.getString() : ""; h.end();
  Serial.printf("geocode '%s' -> %d\n", cfgPlace.c_str(), code);
  int a = b.indexOf("\"latitude\":"), o = b.indexOf("\"longitude\":");
  if (a < 0 || o < 0) return false;
  HOME_LAT = b.substring(a + 11).toFloat(); HOME_LON = b.substring(o + 12).toFloat();
  int n = b.indexOf("\"name\":\"");
  if (n >= 0) { String nm = b.substring(n + 8, b.indexOf('"', n + 8)); if (nm.length()) { LOC_NAME = nm; LOC_NAME.toUpperCase(); } }
  saveConfig();
  return true;
}
bool testWsdot() {
  String body = httpGet("/vessels/rest/cacheflushdate");
  return body.length() > 0 && body.indexOf("rror") < 0;
}

// ---------- web pages ----------
const char CSS[] PROGMEM = R"(<meta name=viewport content="width=device-width,initial-scale=1"><style>
body{font:16px -apple-system,system-ui,sans-serif;margin:0;color:#111;background:#fff}
header{display:flex;justify-content:space-between;padding:14px 20px;border-bottom:1px solid #111;font-size:13px;font-weight:600;letter-spacing:2px}
main{padding:8px 20px 40px;max-width:520px}h1{font-weight:400;font-size:26px;margin:18px 0 6px}
h2{font-size:11px;letter-spacing:1.6px;color:#444;margin:26px 0 8px}label{display:block;margin:10px 0}
input[type=text],input[type=password],input[type=url]{box-sizing:border-box;width:100%;height:46px;border:1px solid #111;border-radius:6px;padding:0 12px;font-size:16px}
.row{display:flex;align-items:center;gap:12px;padding:11px 0;border-bottom:1px solid #e2e2e2}.row span{flex:1}
.note{font-size:13px;color:#555;line-height:1.5}button{width:100%;height:52px;border:0;border-radius:26px;background:#111;color:#fff;font-size:16px;font-weight:600;margin-top:24px}
.chips label{display:inline-block;margin:4px 6px 4px 0}a{color:#0b5e6b}.ok{color:#0b5e6b}.bad{color:#9b1c1c}
.pw{position:relative;margin-top:6px}.pw input{padding-right:54px!important}
.pw button.eye{position:absolute;right:3px;top:3px;width:44px;height:40px;margin:0;padding:0;border-radius:6px;background:none;color:#111;display:flex;align-items:center;justify-content:center}
.pw button.eye svg{width:24px;height:24px}.pw button.eye .off{display:none}.pw.show button.eye .on{display:none}.pw.show button.eye .off{display:block}
</style>)";

// A password box with an eye button that shows or hides what's typed (Mat, 2026-12-12).
String pwField(const char* name, const String& placeholder) {
  return String("<div class=pw><input type=password name=") + name + " autocomplete=off autocapitalize=off spellcheck=false placeholder=\"" + htmlEsc(placeholder) + "\">"
    "<button type=button class=eye aria-label=\"Show password\" onclick=\"var w=this.parentNode,i=w.firstChild,s=i.type=='password';"
    "i.type=s?'text':'password';w.classList.toggle('show',s);this.setAttribute('aria-label',s?'Hide password':'Show password')\">"
    "<svg class=on viewBox=\"0 0 24 24\" fill=none stroke=currentColor stroke-width=2><path d=\"M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12z\"/><circle cx=\"12\" cy=\"12\" r=\"3\" /></svg>"
    "<svg class=off viewBox=\"0 0 24 24\" fill=none stroke=currentColor stroke-width=2><path d=\"M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12z\"/><circle cx=\"12\" cy=\"12\" r=\"3\" /><path d=\"M3 3l18 18\"/></svg>"
    "</button></div>";
}

String pageHead(const String& right) {
  return String("<!doctype html><html lang=en><head><meta charset=utf-8><title>Next Boat</title>") + FPSTR(CSS) +
         "</head><body><header><span>NEXT BOAT</span><span>" + right + "</span></header><main>";
}

String settingsForm(bool setupMode) {
  String h = pageHead(setupMode ? String("SETUP") : htmlEsc(cfgName));
  String pinField = setupMode ? String("") : String("<input type=hidden name=pin value=") + cfgPin + ">";
  h += "<h1>" + String(setupMode ? "Set up your display" : "Settings") + "</h1>";
  if (!setupMode) h += "<div class=note><a href=#fw>Firmware update</a> &middot; version " FW_VERSION " &middot; " BOARD_NAME "</div>";
  h += "<form method=post action=/save>" + pinField;
  h += "<h2>DISPLAY NAME</h2><label><input type=text name=name maxlength=20 value=\"" + htmlEsc(cfgName) + "\"></label>";
  h += "<div class=note>Its address will be <b>" + slugName(cfgName, true) + ".local</b></div>";
  h += "<h2>HOME WIFI</h2>";
  for (int i = 0; i < nScan; i++) {
    String n = htmlEsc(scanNames[i]);
    h += "<label class=row><input type=radio name=ssid value=\"" + n + "\"" + (scanNames[i] == cfgSsid ? " checked" : "") + "><span>" + n +
         "</span><small>" + (scanRssi[i] > -60 ? "Strong" : scanRssi[i] > -75 ? "OK" : "Weak") + "</small></label>";
  }
  h += "<label class=row><input type=radio name=ssid value=\"\"" + String(nScan == 0 ? " checked" : "") + "><span>Other: <input type=text name=ssid2 placeholder=\"Network name\" style=\"height:36px\"></span></label>";
  h += "<label>Password" + pwField("pass", cfgPass.length() ? "Leave blank to keep the saved one" : "") + "</label>";
  h += "<div class=note>Only 2.4 GHz networks work. If yours is missing, check your router has 2.4 GHz turned on.</div>";
  h += "<h2>TOWN OR ZIP</h2><label><input type=text name=place value=\"" + htmlEsc(cfgPlace) + "\"></label>";
  h += "<h2>WSDOT FERRY KEY</h2><label><input type=text name=wsdot autocomplete=off placeholder=\"" + masked(cfgWsdot) + "\"></label>";
  h += "<div class=note><a href=\"https://wsdot.wa.gov/traffic/api/\">Get a free key</a> - about 2 minutes, emailed to you. Leave blank to keep the saved one.</div>";
  h += "<h2>CALENDAR LINK - OPTIONAL</h2><label><input type=url name=ical autocomplete=off placeholder=\"" + masked(cfgIcal) + "\"></label>";
  h += "<input type=hidden name=nudgeform value=1><label class=row><input type=checkbox name=nudges" + String(cfgNudges ? " checked" : "") +
       "><span>Little Things: one or two small suggestions a day</span></label>";
  h += "<div class=note>Google Calendar: Settings &rsaquo; your calendar &rsaquo; Secret address in iCal format. Type <b>none</b> to remove it.</div>";
  h += "<h2>HOROSCOPE</h2><label>Birthday<input type=date name=bday value=\"" + htmlEsc(cfgBday) + "\"></label>";
  h += "<label>Birth time - optional<input type=time name=btime value=\"" + htmlEsc(cfgBtime) + "\"></label>";
  h += "<div class=note>Sets your sign. Birth time only matters if you were born on the day the sign changes.</div>";
  h += "<label>Sign, if no birthday<select name=sign>";
  for (int i = 0; i < 12; i++) h += "<option value=" + String(i) + (i == cfgSign ? " selected" : "") + ">" + SIGN_NAME[i] + "</option>";
  h += "</select></label><h2>READING VOICE</h2><div class=chips>";
  const char* vn[5] = {"A different one each day", "Werner Herzog", "Brian Eno", "Rick Rubin", "Virginia Woolf"};
  for (int i = 0; i < 5; i++) h += "<label><input type=radio name=voice value=" + String(i) + (i == cfgVoice ? " checked" : "") + "> " + vn[i] + "</label>";
  h += "</div><h2>HOROSCOPE KEY - OPTIONAL</h2><label><input type=text name=astro autocomplete=off placeholder=\"" + masked(cfgAstro) + "\"></label>";
  h += "<div class=note>Readings and the sky are worked out on the display; no key needed. A FreeAstroAPI key adds their richer daily text and scores.</div>";
#if BOARD_BACKLIGHT
  {
    h += "<h2>SCREEN BRIGHTNESS</h2>";
    h += "<label>Daytime <b id=bd>" + String(cfgBlDay) + "%</b><input type=range name=blday min=10 max=100 step=5 value=" + String(cfgBlDay) + " oninput=\"bd.textContent=this.value+'%'\"></label>";
    h += "<label>Night <b id=bn>" + String(cfgBlNight) + "%</b><input type=range name=blnight min=0 max=100 step=5 value=" + String(cfgBlNight) + " oninput=\"bn.textContent=this.value+'%'\"></label>";
    h += "<div class=note>0% turns the screen off at night; a tap still wakes it.</div><div class=chips>";
    const char* mn[3] = {"No night dim", "1 hour after sunset to sunrise", "Set hours"};
    for (int i = 0; i < 3; i++) h += "<label><input type=radio name=blmode value=" + String(i) + (i == cfgBlMode ? " checked" : "") + "> " + mn[i] + "</label>";
    h += "</div><label>Night from<input type=time name=blfrom value=\"" + htmlEsc(cfgBlFrom) + "\"></label>";
    h += "<label>Night until<input type=time name=blto value=\"" + htmlEsc(cfgBlTo) + "\"></label>";
    h += "<label>A tap brightens it for<select name=blwake>";
    const int ws[5] = {15, 30, 60, 120, 240}; const char* wn[5] = {"15 seconds", "30 seconds", "1 minute", "2 minutes", "4 minutes"};
    for (int i = 0; i < 5; i++) h += "<option value=" + String(ws[i]) + (ws[i] == cfgBlWake ? " selected" : "") + ">" + wn[i] + "</option>";
    h += "</select></label><div class=note>When the screen is dimmed, the first tap only wakes it.</div>";
    h += "<label class=row><input type=checkbox name=blsleep" + String(cfgBlSleep ? " checked" : "") + "><span>Screen off overnight</span></label>";
    h += "<label>Off from<input type=time name=slfrom value=\"" + htmlEsc(cfgSlFrom) + "\"></label>";
    h += "<label>Off until<input type=time name=slto value=\"" + htmlEsc(cfgSlTo) + "\"></label>";
  }
#endif
  h += "<h2>SHOW THESE PAGES</h2>";
  for (int i = 0; i < NPG_LIVE; i++) {
    int pg = pgOrder[i];
    h += "<label class=row><input type=checkbox name=pg" + String(pg) + (pageOn(pg) ? " checked" : "") + "><span>" + PAGES[pg].name +
         (PAGES[pg].legacy ? " <small>(older page)</small>" : "") + "</span></label>";
  }
  h += "<div class=note>Reorder pages on the display: hold " BTN_MENU ".</div><h2>HOME ROUTE</h2><div class=chips>";
  for (int i = 0; i < NROUTES; i++)
    h += "<label><input type=radio name=route value=" + String(i) + (i == routeSel ? " checked" : "") + "> " + ROUTES[i].title + "</label>";
  h += "</div><h2>FERRY MAP</h2><div class=chips><label><input type=radio name=dark value=1" + String(cfgDark ? " checked" : "") +
       "> Dark water</label><label><input type=radio name=dark value=0" + String(cfgDark ? "" : " checked") + "> Light water</label></div>";
  h += "<label>Map opens on<select name=maproute>";                 // the ferry map's home route (2026-12-09)
  for (int i = 0; i < WSF_NROUTES; i++) h += "<option value=" + String(i) + (i == cfgMapRoute ? " selected" : "") + ">" + WSF_ROUTES[i].title + "</option>";
  h += "</select></label><div class=note>On the display, " BTN_OK " steps through the other routes.</div>";
  if (!setupMode) {                                                  // update check (2026-12-19)
    const char* chs[] = {"Stable releases", "Test builds too (beta)", "Off"};
    h += "<h2>UPDATES</h2><label>Look for new firmware<select name=updch>";
    for (int i = 0; i < 3; i++) h += "<option value=" + String(i) + (i == cfgUpdCh ? " selected" : "") + ">" + chs[i] + "</option>";
    h += "</select></label><div class=note>Once a day. When there's a new version, the display asks before installing.</div>";
  }
  h += "<button>" + String(setupMode ? "Save and connect" : "Save") + "</button></form>";
  if (!setupMode) {
    h += "<h2 id=fw>FIRMWARE</h2><div class=note>Version " FW_VERSION ". Update check: " + htmlEsc(updStatus) + ".</div>"
         "<form method=post action=/updcheck><input type=hidden name=pin value=" + cfgPin + "><button>Check now</button></form>";
    if (updAvail) h += "<form method=post action=/updinstall><input type=hidden name=pin value=" + cfgPin + "><button>Install " + htmlEsc(updLatest) + "</button></form>";
    h += "<div class=note>Or upload a <b>.bin</b> by hand. If a new version fails to start, the display goes back to this one by itself.</div>"
         "<form method=post action=\"/update?pin=" + cfgPin + "\" enctype=multipart/form-data><label><input type=file name=fw accept=.bin></label>"
         "<button>Upload and install</button></form>"
         "<h2>RESET</h2><form method=post action=/reset><input type=hidden name=pin value=" + cfgPin + ">"
         "<button style=\"background:#fff;color:#9b1c1c;border:1px solid #9b1c1c\" onclick=\"return confirm('Erase all settings?')\">Factory reset</button></form>";
  }
  return h + "</main></body></html>";
}

bool pinOk() {
  if (inSetup) return true;   // the hotspot already has its own password
  if (server.arg("pin") == cfgPin) { server.sendHeader("Set-Cookie", "pin=" + cfgPin + "; Path=/; Max-Age=31536000"); return true; }
  return server.header("Cookie").indexOf("pin=" + cfgPin) >= 0;
}
void sendPinPage(const String& msg) {
  server.send(200, "text/html", pageHead(htmlEsc(cfgName)) + "<h1>Enter the PIN</h1><div class=note>" + msg +
              "The PIN is on the display's page manager (hold " BTN_MENU ").</div><form method=get action=/><label><input type=text name=pin inputmode=numeric maxlength=4></label><button>Open settings</button></form></main></body></html>");
}
void handleRoot() {
  if (!pinOk()) { sendPinPage(server.hasArg("pin") ? "That PIN didn't match. " : ""); return; }
  server.send(200, "text/html", settingsForm(inSetup));
}
void handleSave() {
  if (!pinOk()) { sendPinPage(""); return; }
  String nm = server.arg("name"); nm.trim(); if (nm.length()) cfgName = nm.substring(0, 20);
  String ss = server.arg("ssid"); if (ss.length() == 0) { ss = server.arg("ssid2"); ss.trim(); }
  bool wifiChanged = false;
  if (ss.length() && ss != cfgSsid) { cfgSsid = ss; wifiChanged = true; }
  if (server.arg("pass").length()) { cfgPass = server.arg("pass"); wifiChanged = true; }
  String pl = server.arg("place"); pl.trim(); bool placeChanged = pl.length() && pl != cfgPlace; if (placeChanged) cfgPlace = pl;
  String k = server.arg("wsdot"); k.trim(); if (k.length()) cfgWsdot = k;
  String ic = server.arg("ical"); ic.trim(); if (ic == "none") cfgIcal = ""; else if (ic.length()) cfgIcal = ic;
  String as = server.arg("astro"); as.trim(); if (as == "none") cfgAstro = ""; else if (as.length()) cfgAstro = as;
  if (server.hasArg("nudgeform")) { cfgNudges = server.hasArg("nudges") ? 1 : 0; nudgeDay = -1; }   // checkbox: absent = off
  if (server.hasArg("bday")) { String b = server.arg("bday"); b.trim(); cfgBday = b.length() == 10 ? b : String(""); }
  if (server.hasArg("btime")) { String b = server.arg("btime"); b.trim(); cfgBtime = b.length() >= 5 ? b.substring(0, 5) : String(""); }
  if (server.hasArg("sign")) cfgSign = constrain((int)server.arg("sign").toInt(), 0, 11);
  if (server.hasArg("voice")) cfgVoice = constrain((int)server.arg("voice").toInt(), 0, 4);
#if BOARD_BACKLIGHT
  if (server.hasArg("blday")) cfgBlDay = constrain((int)server.arg("blday").toInt(), 10, 100);
  if (server.hasArg("blnight")) cfgBlNight = constrain((int)server.arg("blnight").toInt(), 0, 100);
  if (server.hasArg("blmode")) cfgBlMode = constrain((int)server.arg("blmode").toInt(), 0, 2);
  if (server.hasArg("blwake")) cfgBlWake = constrain((int)server.arg("blwake").toInt(), 5, 240);
  if (server.hasArg("blday")) cfgBlSleep = server.hasArg("blsleep") ? 1 : 0;      // checkbox: absent = off (only when the section was on the form)
  if (server.hasArg("blfrom") && server.arg("blfrom").length() >= 5) cfgBlFrom = server.arg("blfrom").substring(0, 5);
  if (server.hasArg("blto") && server.arg("blto").length() >= 5) cfgBlTo = server.arg("blto").substring(0, 5);
  if (server.hasArg("slfrom") && server.arg("slfrom").length() >= 5) cfgSlFrom = server.arg("slfrom").substring(0, 5);
  if (server.hasArg("slto") && server.arg("slto").length() >= 5) cfgSlTo = server.arg("slto").substring(0, 5);
#endif
  hsDay = -1; taskDue[T_HORO] = 0; if (!cfgAstro.length()) hsOk = false;                 // sign may have changed: fetch again if a key is set
  uint16_t mask = 0;
  for (int i = 0; i < NPG; i++) if (server.hasArg("pg" + String(i))) mask |= 1 << i;
  if (mask) pgMask = mask;
  if (server.hasArg("updch")) { uint8_t c = constrain((int)server.arg("updch").toInt(), 0, 2); if (c != cfgUpdCh) { cfgUpdCh = c; updAvail = false; updCheckReq = true; } }
  if (server.hasArg("maproute")) { cfgMapRoute = constrain((int)server.arg("maproute").toInt(), 0, WSF_NROUTES - 1); fView = cfgMapRoute; }
  if (server.hasArg("route")) routeSel = constrain((int)server.arg("route").toInt(), 0, NROUTES - 1);
  if (server.hasArg("dark")) cfgDark = server.arg("dark").toInt() ? 1 : 0;
  saveConfig(); saveSettings();
  LOC_NAME = cfgPlace; LOC_NAME.toUpperCase();
  if (inSetup) {
    server.send(200, "text/html", pageHead("SETUP") + "<h1>Saved</h1><p>Watch the display: it's joining <b>" + htmlEsc(cfgSsid) +
                "</b>.</p><div class=note>If the password was wrong, the display says so and this page will still be here. "
                "Reconnect to the display's WiFi and save again.</div></main></body></html>");
    pendingJoin = true;
  } else {
    server.send(200, "text/html", pageHead(htmlEsc(cfgName)) + "<h1>Saved</h1><p><a href=/>Back to settings</a></p>" +
                String(wifiChanged ? "<div class=note>WiFi changed: the display restarts to join the new network.</div>" : "") + "</main></body></html>");
    if (placeChanged) geocodePlace();
    taskDue[T_FERRY] = taskDue[T_WEATHER] = taskDue[T_TIDES] = taskDue[T_CAL] = 0;
    if (wifiChanged) { delay(500); ESP.restart(); }
  }
}
void handleReset() {
  if (!pinOk()) { sendPinPage(""); return; }
  server.send(200, "text/html", pageHead("RESET") + "<h1>Erased</h1><p>The display restarts into setup.</p></main></body></html>");
  delay(500); factoryReset(); ESP.restart();
}
bool updAuthorized = false;
// The uploaded .bin must be built for this board: every build carries "NBBOARD:<id>;" (see board.h).
// Files without a tag are older CrowPanel builds (before 1.2.0), accepted only by the CrowPanel.
String updBoard, updBoardErr; String updTail;
void scanBoardTag(const uint8_t* p, size_t n) {
  if (updBoard.length()) return;
  String chunk = updTail; chunk.reserve(updTail.length() + n);
  for (size_t i = 0; i < n; i++) chunk += (p[i] >= 32 && p[i] < 127) ? (char)p[i] : '\x01';
  int from = 0, at;
  while ((at = chunk.indexOf("NBBOARD:", from)) >= 0) {
    int end = chunk.indexOf(';', at + 8);
    if (end < 0) break;                                   // tag split across chunks: the tail carries it over
    String id = chunk.substring(at + 8, end);
    bool okId = id.length() > 0 && id.length() < 24;
    for (unsigned i = 0; i < id.length() && okId; i++) okId = isalnum((unsigned char)id[i]);
    if (okId) { updBoard = id; return; }
    from = at + 8;
  }
  updTail = chunk.length() > 40 ? chunk.substring(chunk.length() - 40) : chunk;
}
void handleUpdateUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    updAuthorized = server.arg("pin") == cfgPin;
    if (!updAuthorized) return;
    updBoard = ""; updBoardErr = ""; updTail = "";
    Serial.printf("update: %s\n", up.filename.c_str());
    updMsg = "Receiving " + up.filename; render(drawUpdateScreen, false, true);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_WRITE && updAuthorized) {
    scanBoardTag(up.buf, up.currentSize);
    if (updBoard.length() && updBoard != BOARD_ID && !updBoardErr.length()) {
      updBoardErr = "That file is for a different display (" + updBoard + "). This one is " BOARD_NAME " (" BOARD_ID ").";
      Update.abort();
    }
    if (!updBoardErr.length() && Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_END && updAuthorized) {
    if (!updBoardErr.length() && !updBoard.length() && String(BOARD_ID) != "crowpanel42")
      updBoardErr = "That file has no board tag, so it isn't a build for " BOARD_NAME ".";
    if (updBoardErr.length()) { Update.abort(); Serial.println("update refused: " + updBoardErr); }
    else if (Update.end(true)) Serial.printf("update: %u bytes OK\n", (unsigned)up.totalSize); else Update.printError(Serial);
  }
}
void handleUpdateDone() {
  if (!updAuthorized) { sendPinPage("The update needs the PIN. "); return; }
  bool ok = !Update.hasError() && !updBoardErr.length();
  server.send(200, "text/html", pageHead(htmlEsc(cfgName)) + (ok ? "<h1>Installed</h1><p>The display is restarting with the new firmware.</p>"
                                                               : "<h1>Update failed</h1><p>" + htmlEsc(updBoardErr.length() ? updBoardErr : String(Update.errorString())) + "</p><p><a href=/>Back</a></p>") + "</main></body></html>");
  updMsg = ok ? "Installed. Restarting" : "Failed: nothing changed"; render(drawUpdateScreen, false, true);
  delay(800);
  if (ok) ESP.restart(); else drawNow(true);
}
void handleUpdCheck() {
  if (!pinOk()) { sendPinPage(""); return; }
  bool install = server.uri() == "/updinstall";
  if (install) updInstallReq = true; else updCheckReq = true;
  server.send(200, "text/html", pageHead(htmlEsc(cfgName)) + (install ? String("<h1>Installing</h1><p>The display downloads the update, checks it, then restarts. Keep it plugged in.</p>")
                                                                     : String("<meta http-equiv=refresh content=\"8;url=/#fw\"><h1>Checking</h1><p>Back to settings in a few seconds.</p>")) + "</main></body></html>");
}
void captiveRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}
void startServer() {
  if (serverOn) return;
  const char* hk[] = {"Cookie"}; server.collectHeaders(hk, 1);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reset", HTTP_POST, handleReset);
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.on("/updcheck", HTTP_POST, handleUpdCheck); server.on("/updinstall", HTTP_POST, handleUpdCheck);
  // phones probe these to detect a sign-in page; answering with a redirect makes the setup page pop up
  server.on("/generate_204", captiveRedirect); server.on("/hotspot-detect.html", captiveRedirect);
  server.on("/connecttest.txt", captiveRedirect); server.on("/ncsi.txt", captiveRedirect);
  server.onNotFound([]() { if (inSetup) captiveRedirect(); else server.send(404, "text/plain", "Not found"); });
  server.begin(); serverOn = true;
}
// Called after the display joins the home network in normal use.
void startHomeServer() {
  if (WiFi.status() != WL_CONNECTED) return;
  String host = slugName(cfgName, true);
  if (MDNS.begin(host.c_str())) { MDNS.addService("http", "tcp", 80); MDNS.enableArduino(3232, true); }   // 3232 = wireless upload from the IDE
  startServer();
  Serial.printf("settings: http://%s.local  (http://%s)  PIN %s\n", host.c_str(), WiFi.localIP().toString().c_str(), cfgPin.c_str());
}
void serviceServer() { if (serverOn) server.handleClient(); }

// ---------- setup mode ----------
void scanWifi() {
  int n = WiFi.scanNetworks();
  nScan = 0;
  for (int i = 0; i < n && nScan < 16; i++) {
    String s = WiFi.SSID(i); if (!s.length()) continue;
    bool dup = false; for (int j = 0; j < nScan; j++) if (scanNames[j] == s) dup = true;
    if (dup) continue;
    scanNames[nScan] = s; scanRssi[nScan] = WiFi.RSSI(i); nScan++;
  }
  WiFi.scanDelete();
}
String makeApPass() {
  const char* words[8] = {"tide", "ferry", "salt", "kelp", "wake", "orca", "dock", "gull"};
  return String(words[esp_random() % 8]) + "-" + String(1000 + esp_random() % 9000);
}
// Runs until setup succeeds (restarts), EXIT is pressed (returns false) or 15 minutes pass (restarts).
// First start, no Wi-Fi saved: the welcome screen. OK / right half = start setup, EXIT / left half = later (the pages,
// without Wi-Fi). Returns true to start setup. (Mat, 2026-12-18)
bool runWelcome() {
  noWifiIcon = true;
  render(drawWelcomeA, false, true);
  uint32_t t0 = millis();
  while (millis() - t0 < SETUP_TIMEOUT_MS) {
    if (okPressed()) { delay(30); while (okPressed()) delay(5); noWifiIcon = false; return true; }
    if (cancelPressed()) { delay(30); while (cancelPressed()) delay(5); noWifiIcon = false; return false; }
    delay(10);
  }
  return false;
}

bool runSetup(const String& reason) {
  inSetup = true; setupMsg = reason; noWifiIcon = true;
  WiFi.disconnect(true); delay(100);
  WiFi.mode(WIFI_AP_STA);
  scanWifi();
  String base = cfgName == "Next Boat" ? String("NextBoat") : String("NextBoat-") + slugName(cfgName, false);
  setupSsid = base.substring(0, 31); setupPass = makeApPass();
  WiFi.softAP(setupSsid.c_str(), setupPass.c_str());
  dns.start(53, "*", WiFi.softAPIP());
  startServer();
  Serial.printf("setup: hotspot %s / %s\n", setupSsid.c_str(), setupPass.c_str());
  render(drawSetupScreen, false, true);
  uint32_t t0 = millis();
  while (millis() - t0 < SETUP_TIMEOUT_MS) {
    dns.processNextRequest(); server.handleClient();
    if (cancelPressed()) {
      delay(30); while (cancelPressed()) delay(5);
      dns.stop(); WiFi.softAPdisconnect(true); inSetup = false;
      WiFi.mode(WIFI_STA);
      noWifiIcon = false;
      if (cfgSsid.length()) connectWifiWait(10000);  // the rest happens in the background (wifiMonitor)
      return false;                                  // no Wi-Fi saved yet: the pages, without Wi-Fi (Mat, 2026-12-18)
    }
    if (pendingJoin) {
      pendingJoin = false;
      setupMsg = String("Joining ") + cfgSsid + "...";
      render(drawSetupScreen, false, false);
      WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());
      uint32_t j0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - j0 < 25000) { dns.processNextRequest(); server.handleClient(); delay(20); }
      if (WiFi.status() != WL_CONNECTED) {
        setupMsg = String("Couldn't join ") + cfgSsid + ". Check the password, then save again on your phone.";
        WiFi.disconnect(false);
        render(drawSetupScreen, false, true);
        t0 = millis();
        continue;
      }
      configTzTime(TZ_PACIFIC, "pool.ntp.org", "time.nist.gov");
      for (int i = 0; i < 20 && !timeOk(); i++) delay(250);
      doneGeoOk = geocodePlace();
      doneKeyOk = testWsdot();
      render(drawDoneScreen, false, true);
      uint32_t d0 = millis();
      while (millis() - d0 < 30000) {
        dns.processNextRequest(); server.handleClient();
        if (okPressed()) break;
        delay(20);
      }
      ESP.restart();                                  // clean start in normal mode
    }
    delay(5);
  }
  ESP.restart();
  return false;
}

// MENU + OK (KEY + BOOT on 2-button boards) held together for 5 s. Called from pollEvent while either key is down.
bool setupComboHeld() {
  if (!(keyDown(KEY_HOME) && keyDown(KEY_OK))) return false;
  uint32_t t0 = millis();
  while (keyDown(KEY_HOME) && keyDown(KEY_OK)) {
    if (millis() - t0 >= 5000) return true;              // act now; pollEvent ignores both keys until they're let go
    delay(10);
  }
  return false;                                          // let go early: nothing happens (pollEvent ignores the rest of the press)
}

// Hold RESET_KEY (EXIT; KEY on 2-button boards) while powering on for 5 s: factory reset.
bool resetHeldAtBoot() {
  if (!keyDown(RESET_KEY)) return false;
  uint32_t t0 = millis();
  while (keyDown(RESET_KEY)) { if (millis() - t0 > 5000) return true; delay(10); }
  return false;
}
