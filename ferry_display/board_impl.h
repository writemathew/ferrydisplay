// Pulls in the selected board file. Edit board.h, not this file.
#pragma once
#include "board.h"
#if defined(BOARD_CROWPANEL42)
#include "src/boards/board_crowpanel42.h"
#elif defined(BOARD_RLCD42)
#include "src/boards/board_rlcd42.h"
#elif defined(BOARD_CROWPANEL_P4_5)
#include "src/boards/board_crowpanel_p4_5.h"
#elif defined(BOARD_CROWPANEL_P4_10)
#include "src/boards/board_crowpanel_p4_10.h"
#endif
#ifndef BOARD_RECIPES
#define BOARD_RECIPES 0            // 1 = Recipes page (10.1")
#endif
#ifndef BOARD_TOUCH
#define BOARD_TOUCH 0
#endif
#ifndef BOARD_NATIVE
#define BOARD_NATIVE 0             // 1 = native colour pages (native_pages.ino, native_ui.h)
#endif
#ifndef BOARD_BACKLIGHT
#define BOARD_BACKLIGHT 0          // 1 = dimmable backlight: boardBacklight(0..100)
#endif

// Every firmware carries this tag; the phone update page refuses a .bin built for another board.
#define BOARD_TAG_STR "NBBOARD:" BOARD_ID ";"
