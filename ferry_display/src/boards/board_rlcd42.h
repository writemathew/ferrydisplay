// Waveshare ESP32-S3-RLCD-4.2: ESP32-S3 N16R8, 4.2" 300x400 reflective LCD (ST7305, used as 400x300
// landscape), SHTC3 temperature/humidity, PCF85063A RTC, battery ADC, speaker/mic (not used yet).
// Pins from Waveshare's RLCD tutorial and the ESPHome device page (2026-12-06); on-board positions of
// the two buttons still to check against the real board.
// Arduino: ESP32S3 Dev Module, arduino-esp32 3.3.0 or later, Flash 16MB, PSRAM OPI,
// Partition "8M with spiffs (3MB APP/1.5MB SPIFFS)" (works on 16 MB), USB CDC On Boot as needed.
// Needs the U8g2 library (ST7305 support) from Library Manager.
#pragma once
#define BOARD_ID      "rlcd42"
#define BOARD_NAME    "Waveshare RLCD 4.2"
#define BOARD_EPAPER  0          // reflective LCD: every redraw is instant and clean, no flashing or ghosting
#define BOARD_BUTTONS 2

// buttons: only KEY and BOOT. KEY press = next page, hold = page manager; BOOT press = the page's action
// (quote page: motivate), hold = the second action (quote: demotivate). KEY+BOOT 5 s = setup hotspot.
#define KEY_HOME 18              // KEY
#define KEY_OK    0              // BOOT (fine to use once running; held at power-up it enters download mode)
#define KEY_EXIT -1
#define KEY_PREV -1
#define KEY_NEXT -1
#define RESET_KEY  KEY_HOME      // hold KEY at power-up 5 s = factory reset (not BOOT: that starts download mode)
#define CANCEL_KEY KEY_HOME

#define BTN_MENU  "KEY"
#define BTN_OK    "BOOT"
#define BTN_BACK  "HOLD BOOT"               // second page action (2026-12-09)
#define HINT_MGR       "KEY  NEXT    BOOT  SHOW/HIDE    HOLD BOOT  REORDER"
#define HINT_MGR_GRAB  "MOVING: KEY, BOOT TO DROP"
#define HINT_MGR_SAVE  "HOLD KEY  SAVE"
#define HINT_SETUP     "KEY+BOOT 5 S  SETUP"
#define HINT_CANCEL    "KEY  CANCEL"
#define HINT_WIFI_RETRY "press KEY to keep trying"
#define HINT_QUOTE     "BOOT  MOTIVATE ME   " DOT "   HOLD  DEMOTIVATE ME"
#define QUOTE_EDGE_LABELS 0      // labels as text in the footer until the button positions are confirmed
#define VOICE_HINT     "BOOT  NEXT VOICE"
#define VOICE_ARROW    0

// extras
#define HAS_SHTC3       1        // indoor temperature/humidity on the weather page
#define SHTC3_SDA 13
#define SHTC3_SCL 14
#define HAS_BATTERY_ADC 1        // battery level in the page manager (only meaningful with a cell fitted)
#define BATT_PIN 4
#define BATT_SCALE 3.0f          // divider, per the ESPHome config

// screen
#include "rlcd_panel.h"
RlcdPanel display;
inline void boardInit() {
  SPI.begin(11, -1, 12, 40);     // SCK, MISO, MOSI, CS
  display.begin(40, 5, 41);      // CS, DC, RST
}
inline void boardPowerOffPanel() {}
