// Elecrow CrowPanel Advance 5.0 ESP32-P4 (DHE04005D, V1.x): 800x480 IPS RGB panel (ST7262), GT911 touch,
// WiFi through an on-board ESP32-C6 (ESP-Hosted over SDIO), backlight on an STC8 helper chip.
// Pins and settings from Elecrow's Arduino lessons (example/V1.0/Arduino_Code_5inch), 2026-12-06.
// No user buttons: touch strips down each side do MENU / PREV / NEXT / OK.
// Arduino: ESP32P4 Dev Module, Flash QIO 80MHz 16MB, Partition "16M Flash (3MB APP/9.9MB FATFS)",
// PSRAM Enabled, USB Mode "Hardware CDC and JTAG". Upload through the USB-C marked UART (CH340K).
// Libraries (Library Manager): ESP32_Display_Panel 1.0.4, esp-lib-utils 0.2.3, ESP32_IO_Expander 1.1.1.
// The POWER slide switch must be ON; the screen draws 8-10 W, so use a 2 A USB supply.
#pragma once
#define BOARD_ID      "p4_5"
#define BOARD_NAME    "CrowPanel Advance 5 P4"
#define BOARD_EPAPER  0
#define BOARD_BUTTONS 4          // four touch zones act as MENU, PREV, NEXT, OK
#define BOARD_TOUCH   1
#define BOARD_NATIVE  1          // full-resolution colour pages with tabs (native_pages.ino); other screens enlarged
#define BOARD_BACKLIGHT 1        // 0..100 through the STC8 chip; night dim, sleep, tap to wake (backlight.ino)

#define KEY_HOME -1
#define KEY_EXIT -1
#define KEY_PREV -1
#define KEY_NEXT -1
#define KEY_OK   -1
#define RESET_KEY  -1            // factory reset: from the phone settings page
#define CANCEL_KEY -1            // the MENU strip cancels the setup hotspot instead

#define BTN_MENU  "MENU"
#define BTN_OK    "OK"
#define BTN_BACK  "EXIT"                    // second page action (2026-12-09)
#define HINT_MGR       "UP / DOWN PICK A PAGE    SHOW / HIDE    MOVE"
#define HINT_MGR_GRAB  "MOVING: UP / DOWN, THEN DROP"
#define HINT_MGR_SAVE  "TAP SAVE"
#define HINT_SETUP     "HOLD TWO FINGERS 5 S  SETUP"
#define HINT_CANCEL    "TAP THE LEFT HALF  CANCEL"
#define HINT_WIFI_RETRY "tap the left half of the screen to keep trying"
#define HINT_QUOTE     "MENU  MOTIVATE   " DOT "   HOLD OK  DEMOTIVATE"
#define QUOTE_EDGE_LABELS 0
#define VOICE_HINT     "OK  NEXT VOICE"
#define VOICE_ARROW    0

#define HAS_SHTC3       0
#define HAS_BATTERY_ADC 0        // battery is read through the STC8 chip; not wired up yet

// touch zones for the setup screens (800x480 panel coordinates): left half = MENU (cancel), right half = OK
inline int boardZoneAt(int x, int y) { return x < 400 ? 3 : 4; }

#include "p4_panel.h"
P4Panel display;
inline void boardInit() {
  display.begin();
  display.backlight(100);                        // backlight.ino takes over from the first loop
#ifndef SIM_HOST
  Serial.println("p4: wifi pins"); Serial.flush();
  WiFi.setPins(53, 54, 52, 51, 50, 49, 20);      // ESP32-C6 link: CLK, CMD, D0..D3, RESET (Elecrow Lesson16)
#endif
}
inline void boardPowerOffPanel() {}
inline void boardBacklight(int pct) { display.backlight(pct); }
