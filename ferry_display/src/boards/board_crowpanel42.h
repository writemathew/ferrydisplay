// Elecrow CrowPanel ESP32 4.2" E-paper HMI (DIE07300S): ESP32-S3 N8R8, 400x300 1-bit e-paper,
// GxEPD2 class GxEPD2_420_SE0420NQ04 (UC8276C). Buttons on the right edge: MENU (top), rocker
// up/down/press, EXIT (bottom). Arduino: ESP32S3 Dev Module, Flash 8MB, PSRAM OPI,
// Partition "8M with spiffs (3MB APP/1.5MB SPIFFS)", USB CDC On Boot Disabled.
#pragma once
#define BOARD_ID      "crowpanel42"
#define BOARD_NAME    "CrowPanel 4.2 e-paper"
#define BOARD_EPAPER  1          // partial refresh, ghosting clean-up, panel power-down all apply
#define BOARD_BUTTONS 5

// buttons (-1 = not on this board)
#define KEY_HOME 2               // MENU: press = first page (quote page: motivate), hold = page manager
#define KEY_EXIT 1               // EXIT: same as OK on most pages (quote page: demotivate)
#define KEY_PREV 6               // rocker up
#define KEY_NEXT 4               // rocker down
#define KEY_OK   5               // rocker press
#define RESET_KEY  KEY_EXIT      // hold at power-up 5 s = factory reset
#define CANCEL_KEY KEY_EXIT      // leaves the setup hotspot

// button names used in on-screen hints
#define BTN_MENU  "MENU"
#define BTN_OK    "OK"
#define BTN_BACK  "EXIT"                    // second page action (2026-12-09)
#define HINT_MGR       "UP/DOWN  MOVE    OK  SHOW/HIDE    HOLD OK  REORDER"
#define HINT_MGR_GRAB  "MOVING: UP/DOWN, OK TO DROP"
#define HINT_MGR_SAVE  "EXIT  SAVE"
#define HINT_SETUP     "MENU+OK 5 S  SETUP"
#define HINT_CANCEL    "EXIT  CANCEL"
#define HINT_WIFI_RETRY "press EXIT to keep trying"
#define HINT_QUOTE     ""                     // not used: labels sit on the rules
#define QUOTE_EDGE_LABELS 1      // MOTIVATE / DEMOTIVATE sit on the rules, arrows at MENU / EXIT on the right edge
#define VOICE_HINT     "NEXT VOICE"
#define VOICE_ARROW    1

// extras this board doesn't have
#define HAS_SHTC3       0
#define HAS_BATTERY_ADC 0

// screen
#include <GxEPD2_BW.h>
#define PIN_PWR_MAIN 41
#define PIN_PWR_EPD   7
#define EPD_SPI_HZ 10000000      // panel SPI clock (was 4 MHz). To verify: if pages look garbled, set back to 4000000
GxEPD2_BW<GxEPD2_420_SE0420NQ04, GxEPD2_420_SE0420NQ04::HEIGHT>
  display(GxEPD2_420_SE0420NQ04(45, 46, 47, 48));   // CS, DC, RST, BUSY

inline void boardInit() {
  pinMode(PIN_PWR_MAIN, OUTPUT); digitalWrite(PIN_PWR_MAIN, HIGH);
  pinMode(PIN_PWR_EPD, OUTPUT);  digitalWrite(PIN_PWR_EPD, HIGH);
  delay(100);
  SPI.begin(12, -1, 11, 45);
  display.init(115200, true, 2, false);
  display.epd2.selectSPI(SPI, SPISettings(EPD_SPI_HZ, MSBFIRST, SPI_MODE0));
  display.setRotation(0);
}
inline void boardPowerOffPanel() { display.powerOff(); }
