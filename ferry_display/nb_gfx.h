// Adafruit GFX for every board: the library, or (P4) the copy in src/gfx. Include this, not <Adafruit_GFX.h>.
#pragma once
#include <Arduino.h>
#include "board.h"
#if defined(BOARD_OWN_GFX) && !defined(SIM_HOST)
#include "src/gfx/Adafruit_GFX.h"
#else
#include <Adafruit_GFX.h>
#endif
