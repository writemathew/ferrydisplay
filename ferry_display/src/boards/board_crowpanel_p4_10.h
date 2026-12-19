// Elecrow CrowPanel Advanced 10.1 ESP32-P4 (DHE04310D, V1.2 expected): 1024x600 IPS, MIPI-DSI, GT911 touch,
// WiFi through an on-board ESP32-C6. Added 2026-12-13 (Mat bought one). Sim only so far: the hardware
// driver is not written (p4_panel10.h stops a hardware build). Not in the GitHub build matrix yet.
// Reported for V1.2, to verify on the unit (github.com/Garionhk/ESP32-P4-10-inch-Photo-Frame-Elecrow):
// GT911 SDA 45 / SCL 46 / RST 40 / INT 42, backlight PWM GPIO 31, microSD CLK 43 / CMD 44 / D0 39.
#pragma once
#define BOARD_ID      "p4_10"
#define BOARD_NAME    "CrowPanel Advanced 10.1 P4"
#define BOARD_EPAPER  0
#define BOARD_BUTTONS 4
#define BOARD_TOUCH   1
#define BOARD_NATIVE  1
#define BOARD_BACKLIGHT 1
#define BOARD_RECIPES 1          // Recipes page (Mat, 2026-12-13: every page plus Recipes on the 10.1")
#define NB_W 1024                // native frame size (native_ui.h)
#define NB_H 600
#define SCHED_ROWS 9             // sailings page rows

#define KEY_HOME -1
#define KEY_EXIT -1
#define KEY_PREV -1
#define KEY_NEXT -1
#define KEY_OK   -1
#define RESET_KEY  -1
#define CANCEL_KEY -1

#define BTN_MENU  "MENU"
#define BTN_OK    "OK"
#define BTN_BACK  "EXIT"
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
#define HAS_BATTERY_ADC 0

inline int boardZoneAt(int x, int y) { return x < 512 ? 3 : 4; }

#include "p4_panel10.h"
P4Panel10 display;
inline void boardInit() { display.begin(); display.backlight(100); }
inline void boardPowerOffPanel() {}
inline void boardBacklight(int pct) { display.backlight(pct); }
