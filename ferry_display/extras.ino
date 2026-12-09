// Board extras, used only where the board has them (src/boards/board_<id>.h):
//  - SHTC3 temperature/humidity (Waveshare RLCD): indoor reading on the weather page
//  - battery ADC (Waveshare RLCD): battery level in the page manager
uint32_t extrasNextMs = 0;   // indoorC, indoorRH, battPct are declared in ferry_display.ino

#if HAS_SHTC3
#include <Wire.h>
static bool shtCmd(uint16_t c) { Wire.beginTransmission(0x70); Wire.write(c >> 8); Wire.write(c & 0xFF); return Wire.endTransmission() == 0; }
static bool readShtc3(float& tC, float& rh) {
  if (!shtCmd(0x3517)) return false;                 // wake
  delayMicroseconds(300);
  if (!shtCmd(0x7866)) return false;                 // measure, T first, no clock stretching
  delay(15);
  if (Wire.requestFrom(0x70, 6) != 6) return false;
  uint8_t b[6]; for (int i = 0; i < 6; i++) b[i] = Wire.read();
  shtCmd(0xB098);                                    // sleep
  tC = -45 + 175 * ((b[0] << 8) | b[1]) / 65536.0f;
  rh = 100 * ((b[3] << 8) | b[4]) / 65536.0f;
  return true;
}
#endif

void extrasInit() {
#if HAS_SHTC3
  Wire.begin(SHTC3_SDA, SHTC3_SCL);
#endif
#if HAS_BATTERY_ADC
  analogSetPinAttenuation(BATT_PIN, ADC_11db);
#endif
  extrasPoll(true);
}
// Every 60 s (or now): returns true if a reading changed, so the page can redraw.
bool extrasPoll(bool now) {
  if (!now && (int32_t)(millis() - extrasNextMs) < 0) return false;
  extrasNextMs = millis() + 60000UL;
  bool changed = false;
#if HAS_SHTC3
  float t, h;
  if (readShtc3(t, h)) { changed |= isnan(indoorC) || fabsf(t - indoorC) >= 0.3f || fabsf(h - indoorRH) >= 1; indoorC = t; indoorRH = h; }
#endif
#if HAS_BATTERY_ADC
  float v = analogReadMilliVolts(BATT_PIN) * BATT_SCALE / 1000.0f;
  int pct = v < 2.0f ? -1 : (int)constrain((v - 3.3f) / (4.2f - 3.3f) * 100, 0, 100);   // under 2 V: no cell fitted
  changed |= pct != battPct; battPct = pct;
#endif
  return changed;
}
String indoorText() {          // "INSIDE 68° 45%", or "" when the board has no sensor
  if (isnan(indoorC)) return "";
  return String("INSIDE ") + (int)roundf(indoorC * 9 / 5 + 32) + DEG + "  " + (int)roundf(indoorRH) + "%";
}
