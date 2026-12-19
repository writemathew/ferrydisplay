// Which display this build is for. Everything board-specific (pins, screen driver, buttons, extras,
// button names shown on screen) lives in src/boards/board_<id>.h; pages and features never touch hardware.
//
// Pick the board here when building in the Arduino IDE (one line). The GitHub build sets it with -D.
//   BOARD_CROWPANEL42  Elecrow CrowPanel ESP32 4.2" e-paper (reference build)
//   BOARD_RLCD42       Waveshare ESP32-S3-RLCD-4.2 reflective LCD
//   BOARD_CROWPANEL_P4_5  Elecrow CrowPanel Advance 5.0 ESP32-P4 (800x480 colour touch)
//   BOARD_CROWPANEL_P4_10 Elecrow CrowPanel Advanced 10.1 ESP32-P4 (1024x600; simulator only so far, 2026-12-13)
#pragma once
#if !defined(BOARD_CROWPANEL42) && !defined(BOARD_RLCD42) && !defined(BOARD_CROWPANEL_P4_5) && !defined(BOARD_CROWPANEL_P4_10)
#define BOARD_CROWPANEL42
#endif

// P4: own copy of Adafruit GFX (src/gfx) so the build never links Wire. Wire uses the new I2C driver;
// ESP32_Display_Panel 1.0.4 uses the old one, and the two in one firmware abort at boot.
#if defined(BOARD_CROWPANEL_P4_5) || defined(BOARD_CROWPANEL_P4_10)
#define BOARD_OWN_GFX 1
#endif
