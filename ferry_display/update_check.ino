// ---------- update check (Mat, 2026-12-19: option 2) ----------
// The display looks for new firmware once a day in the public firmware repo (code stays private), and asks before
// installing. Channel (phone settings): stable, beta or off.
//   manifest: https://raw.githubusercontent.com/<FW_PUBLIC_REPO>/main/<stable|beta>.json, written by the Make release
//   workflow:  {"version":"1.12.0","boards":{"crowpanel42":{"url":"...","size":123,"sha256":"<hex>","sig":"<hex DER>"},...}}
// Safety: every .bin is signed on GitHub (ECDSA P-256 over its SHA-256, key in the FIRMWARE_SIGNING_KEY secret) and the
// display checks the signature with FW_SIGN_PUBKEY before switching to it. The download itself needs no certificate
// check: a tampered file fails the signature. The file must also carry this board's tag and a newer "NBVER:" than the
// running one, so an older signed build can't be pushed back on (downgrade).
#ifndef SIM_HOST
#include "mbedtls/sha256.h"
#include "mbedtls/pk.h"
#endif

// state: ferry_display.ino (updLatest, updAvail, updStatus, ...), so the phone page can use it

// a.b.c[-pre.N]: <0 if a is older than b. A release beats its own betas.
int verCmp(const String& a, const String& b) {
  auto part = [](const String& v, int i) -> long {
    String core = v.indexOf('-') >= 0 ? v.substring(0, v.indexOf('-')) : v;
    int p = 0; for (int k = 0; k < i; k++) { p = core.indexOf('.', p); if (p < 0) return 0; p++; }
    return core.substring(p).toInt();
  };
  for (int i = 0; i < 3; i++) { long x = part(a, i), y = part(b, i); if (x != y) return x < y ? -1 : 1; }
  int da = a.indexOf('-'), db = b.indexOf('-');
  if (da < 0 && db < 0) return 0;
  if (da < 0) return 1;
  if (db < 0) return -1;
  long na = a.substring(a.lastIndexOf('.') + 1).toInt(), nb = b.substring(b.lastIndexOf('.') + 1).toInt();
  String pa = a.substring(da + 1, a.lastIndexOf('.')), pb = b.substring(db + 1, b.lastIndexOf('.'));
  if (pa != pb) return pa < pb ? -1 : 1;
  return na == nb ? 0 : na < nb ? -1 : 1;
}

static String jStr(const String& s, const char* key, int from) {    // "key":"value" or "key":123 after 'from'
  String k = String("\"") + key + "\"";
  int p = s.indexOf(k, from); if (p < 0) return "";
  p = s.indexOf(':', p + k.length()); if (p < 0) return "";
  p++; while (p < (int)s.length() && s[p] == ' ') p++;
  if (p < (int)s.length() && s[p] == '"') { int e = s.indexOf('"', p + 1); return e < 0 ? String("") : s.substring(p + 1, e); }
  int e = p; while (e < (int)s.length() && (isdigit((unsigned char)s[e]) || s[e] == '.')) e++;
  return s.substring(p, e);
}

String updManifestUrl() { return String("https://raw.githubusercontent.com/") + FW_PUBLIC_REPO + "/main/" + (cfgUpdCh == 1 ? "beta" : "stable") + ".json"; }

bool updCheck() {
  if (cfgUpdCh == 2) { updStatus = "Off"; updAvail = false; return false; }
  int code = 0;
  String m = netGet(updManifestUrl(), "Accept", "application/json", 15000, &code);
  String when = timeOk() ? String(" (") + nowStr() + ")" : String("");
  if (code == 404) { updStatus = String("No ") + (cfgUpdCh == 1 ? "beta" : "stable") + " release yet" + when; updAvail = false; return false; }
  if (code != 200 || m.isEmpty()) { updStatus = "Couldn't check" + when; return false; }
  String v = jStr(m, "version", 0);
  int b = m.indexOf(String("\"") + BOARD_ID + "\"");
  if (!v.length() || b < 0) { updStatus = "No build for this display" + when; updAvail = false; return false; }
  updLatest = v; updUrl = jStr(m, "url", b); updSha = jStr(m, "sha256", b); updSig = jStr(m, "sig", b); updSize = jStr(m, "size", b).toInt();
  updAvail = verCmp(v, FW_VERSION) > 0 && updUrl.startsWith("https://") && updSha.length() == 64 && updSig.length() > 16 && updSize > 0;
  updStatus = updAvail ? v + " available" + when : String("Up to date") + when;
  Serial.println("update check: " + updStatus);
  return updAvail;
}

bool updPromptShown() { return updAvail && updLatest != updSnoozed && !managerOn && !inSetup && !wifiWarnOn; }

static int hexVal(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

// Finds "<key>value;" in a stream of chunks (a tag can straddle two chunks).
struct TagScan {
  const char* key; String tail, found;
  void feed(const uint8_t* p, size_t n) {
    if (found.length()) return;
    String c = tail; c.reserve(tail.length() + n);
    for (size_t i = 0; i < n; i++) c += (p[i] >= 32 && p[i] < 127) ? (char)p[i] : '\x01';
    int at = c.indexOf(key);
    while (at >= 0) {
      int e = c.indexOf(';', at); if (e < 0) break;
      String v = c.substring(at + strlen(key), e);
      if (v.length() > 0 && v.length() < 24 && v.indexOf('\x01') < 0) { found = v; return; }
      at = c.indexOf(key, at + 1);
    }
    tail = c.length() > 48 ? c.substring(c.length() - 48) : c;
  }
};

// Downloads, checks and installs. Returns only on failure (success restarts the display).
void updInstall() {
  if (!updAvail) return;
  updMsg = "Downloading " + updLatest; render(drawUpdateScreen, false, true);
  String err;
#ifndef SIM_HOST
  if (strlen(FW_SIGN_PUBKEY) < 40) err = "This build has no signing key, so it can't check downloads.";
  WiFiClientSecure c; c.setInsecure();                            // the signature check below is what protects the install
  HTTPClient h; h.setTimeout(20000);
  if (!err.length() && !h.begin(c, updUrl)) err = "Couldn't reach GitHub.";
  if (!err.length() && h.GET() != 200) err = "Download failed.";
  long len = err.length() ? 0 : h.getSize();
  if (!err.length() && len != updSize) err = "The file isn't the expected size.";
  if (!err.length() && !Update.begin(len)) err = "Not enough room for the update.";
  if (!err.length()) {
    mbedtls_sha256_context sh; mbedtls_sha256_init(&sh); mbedtls_sha256_starts(&sh, 0);
    TagScan board{"NBBOARD:"}, ver{"NBVER:"};
    WiFiClient* s = h.getStreamPtr(); static uint8_t buf[4096]; long got = 0; int lastPct = 0; uint32_t idle = millis();
    while (got < len && millis() - idle < 20000) {
      size_t n = s->available(); if (!n) { delay(5); continue; }
      n = s->readBytes(buf, min((long)sizeof(buf), min((long)n, len - got)));
      if (!n) continue;
      idle = millis(); got += n;
      mbedtls_sha256_update(&sh, buf, n); board.feed(buf, n); ver.feed(buf, n);
      if (Update.write(buf, n) != n) { err = "Writing the update failed."; break; }
      int pct = got * 100 / len;
      if (pct / 25 != lastPct / 25) { lastPct = pct; updMsg = "Downloading " + String(pct) + "%"; render(drawUpdateScreen, false, true); }
    }
    uint8_t dig[32]; mbedtls_sha256_finish(&sh, dig); mbedtls_sha256_free(&sh);
    if (!err.length() && got != len) err = "The download stopped part way.";
    String hex; for (int i = 0; i < 32; i++) { char t[3]; snprintf(t, 3, "%02x", dig[i]); hex += t; }
    if (!err.length() && !hex.equalsIgnoreCase(updSha)) err = "The file is damaged (checksum).";
    if (!err.length()) {                                            // signature over the SHA-256
      size_t sl = updSig.length() / 2; uint8_t sig[80]; bool okHex = sl <= sizeof(sig);
      for (size_t i = 0; i < sl && okHex; i++) { int a = hexVal(updSig[2 * i]), b = hexVal(updSig[2 * i + 1]); okHex = a >= 0 && b >= 0; sig[i] = a * 16 + b; }
      mbedtls_pk_context pk; mbedtls_pk_init(&pk);
      int r = okHex ? mbedtls_pk_parse_public_key(&pk, (const unsigned char*)FW_SIGN_PUBKEY, strlen(FW_SIGN_PUBKEY) + 1) : -1;
      if (r == 0) r = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, dig, 32, sig, sl);
      mbedtls_pk_free(&pk);
      if (r != 0) err = "The file isn't signed by the project, so it wasn't installed.";
    }
    if (!err.length() && board.found != BOARD_ID) err = "That file is for a different display.";
    if (!err.length() && (ver.found != updLatest || verCmp(ver.found, FW_VERSION) <= 0)) err = "That file isn't a newer version.";
    if (err.length()) Update.abort();
    else if (!Update.end(true)) err = String("Install failed: ") + Update.errorString();
  }
  h.end();
#else
  err = "Not in the simulator.";
#endif
  if (!err.length()) { updMsg = "Installed. Restarting"; render(drawUpdateScreen, false, true); delay(800); ESP.restart(); }
  Serial.println("update failed: " + err);
  updStatus = "Install failed: " + err; updSnoozed = updLatest;
  updMsg = "Not installed: nothing changed"; render(drawUpdateScreen, false, true); delay(2500);
  drawNow(true);
}

// loop(): daily check, requests from the phone page
void updTick() {
  if (WiFi.status() != WL_CONNECTED || inSetup) return;
  if (updInstallReq) { updInstallReq = false; if (updCheck()) updInstall(); return; }
  if (updCheckReq || (int32_t)(millis() - updNextCheck) >= 0) {
    bool was = updPromptShown();
    updCheckReq = false; updNextCheck = millis() + 24UL * 3600000UL;
    updCheck();
    if (updPromptShown() != was) { pendingDraw = true; drawAt = millis(); }
  }
}

// a key or tap while the prompt shows: OK (e-paper) or the Install button (touch) installs; anything else = later
void updPromptKey(int ev) {
  if (ev == EV_OK || ev == EV_UPDGO) updInstall();
  else updSnoozed = updLatest;
  pendingDraw = true; drawAt = millis();
}

void drawUpdPromptA() {                                              // over any e-paper page
  int x = 40, y = 62, w = 320, h = 156;
  display.fillRect(x - 3, y - 3, w + 6, h + 6, BLK); display.fillRect(x, y, w, h, WHT);
  tx(x + 16, y + 14, "Update available", F_T20);
  tx(x + 16, y + 48, "Version " + updLatest, F_T14M);
  tx(x + 16, y + 70, String("This display has ") + FW_VERSION + ".", F_BODY);
  tx(x + 16, y + 88, "Keep it plugged in. Settings stay.", F_BODY);
  hline(x + 16, x + w - 16, y + 116);
  tx(x + 16, y + 126, BTN_OK "  INSTALL", F_LAB, 'l', 1);
  tx(x + w - 16, y + 126, BTN_BACK "  LATER", F_LAB, 'r', 1);
}
