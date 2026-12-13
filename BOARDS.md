# Next Boat: one firmware, several displays

Pages and features are shared. Everything that differs between displays lives in one file per board:
`ferry_display/src/boards/board_<id>.h`. Pages never touch pins or the screen driver directly.

## Boards
| id | board | screen | buttons | extras |
|---|---|---|---|---|
| `crowpanel42` | Elecrow CrowPanel ESP32 4.2" e-paper (reference) | 400x300 e-paper, GxEPD2 SE0420NQ04 | MENU, rocker up/down/press, EXIT | - |
| `p4_5` | Elecrow CrowPanel Advance 5.0 ESP32-P4 (DHE04005D) | 800x480 colour IPS: native colour pages (Ferry, Sailings, Weather, Rain, Calendar, Tides, Today, Quote, page manager, setup) with tabs; the three older pages enlarged 1.4x | touch: PREV, NEXT, MENU, OK strips | WiFi via on-board ESP32-C6 |
| `rlcd42` | Waveshare ESP32-S3-RLCD-4.2 | 400x300 reflective LCD, ST7305 via U8g2 | KEY, BOOT | indoor temp/humidity (SHTC3), battery level |
| `p4_10` | Elecrow CrowPanel Advanced 10.1 ESP32-P4 (DHE04310D) | 1024x600 colour IPS, MIPI-DSI: every native page laid out for 1024x600, plus Recipes | touch | WiFi via ESP32-C6. **Simulator only** (2026-12-13) |

## p4_10: 10.1" port, step 1 (2026-12-13, Mat)
Mat's choices: every page plus Recipes; recipe look A (navy); start the port in the firmware so the tour shows real renders.
- **Size-independent native pages.** `native_ui.h` takes the screen size from the board (`NB_W`, `NB_H`, default 800x480) and gives `SW`, `SH`, `DX`, `DY` (extra room over the 5"). Every hard-coded 800/480 in `znative_pages.ino` now uses them, so the 5" renders are byte-identical to before (checked in the simulator against the pre-change renders).
- **Text stays the same pixel size**; the 10.1" uses its extra room for bigger maps and more rows (9 sailings, 8 forecast hours, 6 calendar items, taller tide curve and day cells). Fonts are not scaled up: 118 px/in vs 187 px/in already makes text 1.6x larger.
- **Maps.** Bainbridge 1-bit map enlarged 2.56x (shows more water north and south). `tools/genwsfmaps.py --10` writes `wsf_maps10_data.cpp` (overview 443x514, routes 1024x370, region 685x514, same geographic box as the 5" so the weather grid request is unchanged). Each data file compiles only for its own size.
- **Recipes page** (`znative_recipes.ino`, `recipes_data.h`, page 11, only where `BOARD_RECIPES`): library with category chips and pages of 12 tiles, recipe view (ingredients with 1/2x 1x 2x and tap to tick, method, START COOKING), the card as written, cooking one step at a time (no night dim or sleep while cooking). Sample data: the 21 card titles and one full recipe (hot crab dip), not yet checked against the card. Real recipes will load from recipe.json on the TF card (RECIPES.md).
- **Family cookbook on the Recipes page (later the same day, Mat).** The page shows the Maxwell Family Cookbook v10 draft: 25 recipes by the book's three sections, ingredients as printed (sub-headings kept, amounts rescaled for 1/2x and 2x), directions, cook's notes and photo captions, timer button on steps that name a time. `tools/genrecipes.py tools/private/recipes/<book>.json` writes `ferry_display/recipes_book.h`. Both stay out of git (family content, like the private quotes); without them the page falls back to a one-recipe sample, so public builds compile. Flags: preserving recipes keepsake only (not checked against a tested source), Dilly Beans incomplete, Bran Muffins check food safety (six-week batter). Card photos are not shown yet (need JPEG decoding from the TF card). Replaces the 21-title sample from RECIPE-CARDS.md.
- **Hardware not written.** `p4_panel10.h` stops a hardware build with an error: the MIPI-DSI panel, GT911 and backlight need Elecrow's V1.2 example once the unit arrives. `p4_10` is not in the GitHub build matrix yet.
- Tour of the simulator renders: "Next Boat · 10.1\" display tour", https://claude.ai/artifact/42F7LPHt44ckhXMZqrpfLK
- **Fixed (5" too):** "DAYS 4–10" on the 3-day forecast showed as "DAYS 4?". Cause: the C string "\\x9310" reads as one hex escape; split as "\\x93" "10". Not the font, as first noted.

## What a board file holds
- `BOARD_ID`, `BOARD_NAME`
- `BOARD_EPAPER`: 1 turns on partial refresh, ghost clean-up and panel power-down; 0 (LCD) skips all of it
- button pins (`-1` = not on this board), `RESET_KEY`, `CANCEL_KEY`, and the button names used in on-screen hints
- `BOARD_NATIVE` (P4, 1.5.0, 2026-12-07): full-resolution colour pages in `znative_pages.ino` drawn with `native_ui.h` and anti-aliased Inter/Lora fonts (`native_fonts_data.cpp`, made by `tools/genaafonts.py`). Tap a tab, swipe for next/previous, hold the tabs for the page manager, two fingers 5 s for setup. Replaces the 1.3.0 side touch strips (kept for other touch boards).
- Ferry page on the P4 (1.7.0, 2026-12-07): all-routes overview (map + list) and a view per WSF route; tap a route, swipe up/down between routes, pinch in for all routes. Maps from `tools/genwsfmaps.py` (OSM coastline exports in `tools/osm/`, ODbL); Bainbridge keeps its detailed map. Terminal departures from `terminalsailingspace` (one request per terminal).
- `BOARD_BACKLIGHT`: dimmable backlight (`backlight.ino`): night dim, sleep hours, tap to wake.
- `BOARD_TOUCH`: 1 = no buttons; touch strips drawn beside the page (touch_strips.ino) send the same events
- `BOARD_BUTTONS`: on 2-button boards KEY press = next page, KEY hold = page manager, BOOT press = page action, BOOT hold = second action
- `QUOTE_EDGE_LABELS`, `VOICE_ARROW`: whether labels can point at buttons on the screen edge
- extras: `HAS_SHTC3`, `HAS_BATTERY_ADC` (code in `extras.ino`, compiled only where the flag is 1)
- the `display` object and `boardInit()`

## Building
- Pick the board in `ferry_display/board.h` (selection only); `board_impl.h` pulls in the board file.
- Always include `nb_gfx.h`, never `<Adafruit_GFX.h>`. The P4 uses its own copy of Adafruit GFX (`src/gfx`, 2.0.0 without BusIO) because the library drags in Wire (new I2C driver), and ESP32_Display_Panel 1.0.4 uses the old driver: both in one firmware abort at boot ("i2c: CONFLICT! driver_ng"). Found 2026-12-06.
- Arduino IDE: pick the board in `ferry_display/board.h` (one line), then build as usual.
- GitHub: `.github/workflows/build.yml` builds every board on each push; a `v*` tag publishes
  `nextboat-<board>-<version>.bin` for each board. If any board fails, nothing is released.

## Updates can't land on the wrong board
Every build contains `NBBOARD:<id>;`. The phone update page scans the uploaded file and refuses one built
for another board (older untagged files are accepted by the CrowPanel only). The IDE's wireless upload
doesn't check, so match `board.h` to the display you're flashing. A new build that fails to start still
falls back to the previous one.

## Adding a board
1. Copy a board file, set pins, buttons, flags, hints, `display` and `boardInit()`.
2. Add it to `board.h` and to the workflow matrix.
3. Render it in the simulator: `g++ ... -DBOARD_<ID> -DOUT_PREFIX='"out/<id>/"'`.
4. Flash one unit and check it before releasing.
