# ferry_display: household display firmware (2026-11-29)

Pages: 0 = ferry, 1 = weather, 2 = Kitsap rain & cloud, 3 = Today, 4 = Sky now, 5 = Week ahead. NEXT (IO4) and PREV (IO6) flip pages; HOME (IO2) returns to ferry; OK (IO5) steps the rain page through now / +1 / +2 / +3 h.

## Astro pages: Sky now and Week ahead (2026-11-29)
- Layout follows Mat's SVG pages (sky-wheel.svg, week-ahead.svg) in 1-bit. Glyphs are traced from those SVGs (`astro_glyphs.h`).
- Planet positions are computed on the device (Paul Schlyter's low-precision method; `astro.ino`), so there's no API, no key and no daily request limit.
- Checked on PC: J2000 positions match published values to about 0.1 degree; the Mercury retrograde stations of Nov 25 and Dec 15 2024 come out right; the C++ matches the Python reference exactly; the Moon in Leo on Nov 28 2026 matches the FreeAstroAPI sample on Mat's Today page.
- Sky now: the ring has element triangles, with Aries at 9 o'clock running counter-clockwise. Sun to Saturn sit inside the ring (Jupiter and Saturn added; Uranus, Neptune and Pluto left off as agreed). The list shows sign, a degree-in-sign bar and Rx.
- Week ahead: today's column is inverted; each day shows the Moon's sign at local noon. Below that are the next exact major aspects (conjunction, sextile, square, trine, opposition) among Sun to Saturn over 7 days. Each bar ends at the moment of exactness, with the day on the right.
- Not yet drawn on the panel, so the layout still needs a look at real size.
- Today page (`horoscope.ino`): FreeAstroAPI daily horoscope for Cancer.
  - Decision (Mat, 2026-11-29): the key lives on the display as `FREE_ASTRO_KEY` in secrets.h. This replaces the helper-server plan, which is kept as rollback.
  - Fetches once per local day, with `tz_str=America/Los_Angeles` to avoid the UTC-date bug.
  - Field names come from the docs, tested against a hand-made sample. To verify on the first real reply: whether the lucky time window is in UTC.
  - The Moon phase icon is computed on the device. If the API call fails, the Moon sign falls back to the computed one.
  - Today page 2 (strongest score + reasons) waits for a real response, to see where the reasons are.

## Kitsap rain & cloud page (2026-11-29)
- Outline from OpenStreetMap coastline (`kitsap_map.h`: land mask + coastline, 15 KB each).
- Water is dashed horizontal lines (Mat chose option B). Options A (solid lines) and C (dots on land) are kept as rollback in the mockups.
- Rain (>= 0.01 in/h) is solid black. Cloud (>= 60 %) is diagonal hatching, which replaces the water texture. The coastline is drawn white where it crosses rain.
- Data: one Open-Meteo request for a 12 x 9 grid (108 points), every 10 min. This is a forecast model, not radar.
- Summary line is about home (placeholder Winslow, `HOME_LAT`/`HOME_LON`): "Rain here by 3:00", "Rain here, easing by ...", "Rain nearby, not here", "Cloudy, no rain".
- Tested on PC with a hand-made sample in Open-Meteo's multi-location format; not yet against a live reply.

## Weather page (2026-11-29)
- Mat approved the mockup. It shows current conditions (big temp, high/low, conditions, icon, pressure in inHg with a 3-h trend arrow), a 12-h temperature line with rain-chance bars, and a bottom panel with 2-h rain in 15-min cells plus today's expected total.
- Data: Open-Meteo, fetched by the display every 10 min, no key (non-commercial).
- Location: placeholder is Winslow (`WX_LAT`/`WX_LON` in weather.ino). Set it to the house.
- Future (Mat): current temp, humidity and pressure come from a weather station at the house; the forecast stays on Open-Meteo. `WeatherData.source` and `humidity` are already in place for that.
- Tested on PC with a hand-made sample in Open-Meteo's format, not a live response. `past_hours` / `forecast_minutely_15` are to verify on the first run; if Open-Meteo rejects them, Serial shows `weather HTTP 400` and the reason.

## Ferry page: Option 1 firmware

Decision (Mat, 2026-11-29): the display fetches WSDOT itself, with no helper server. This replaces the helper-server plan (2026-11-27) for the ferry page; Home Assistant still needs a box later. Rollback: the Python pipeline in `ferry-map-osm.zip` (`live/`).
Trade-off accepted: the WSDOT access code lives in `secrets.h` on the device.

## Setup
1. Open `ferry_display.ino`. Keep all files in the same folder.
2. In `secrets.h`, fill in `WIFI_SSID` and `WIFI_PASS` (a 2.4 GHz network).
3. Tools settings: ESP32S3 Dev Module, USB CDC On Boot Disabled, PSRAM OPI PSRAM, Flash 8MB, Partition Huge APP.
4. Libraries: GxEPD2, Adafruit GFX (already installed).
5. Upload, then open Serial Monitor at 115200. Expect `WiFi OK`, then five `GET ... -> 200` lines, then `redraw`.

## Behaviour
- Fetches every 60 s. The screen redraws only when something visible changes: a boat moves, the times or car counts change, or 5 minutes pass for the clock.
- If a fetch fails, the last good data stays up and the clock chip reads NO DATA.
- Boats are drawn only if in service, on route `sea-bi`, and departing from 7 or 3. A dashed hollow marker means the position is estimated (WSF's location fix is more than 10 min old).

## Tested / not tested
- Parsing was tested on a PC against the real WSDOT responses from 8:25 AM. It gives the same results as the Python version: 8:55/175, 9:35/197, 10:40/197 from Seattle; 8:45/155, 9:45/197, 10:25/197 from Bainbridge; Wenatchee estimated.
- Not compiled with the ESP32 toolchain, and not run on the board yet. The first upload is the real test.

## Known limits / next
- `client.setInsecure()` skips HTTPS certificate checks. Fine for a first test of public read-only data; switch to certificate validation afterwards.
- Every redraw is a full refresh (a visible flash). Partial refresh for moving boats is next, if the UC8276C driver supports it (to verify).
- WSF service alerts are not shown yet.

## Style A port (2026-11-30)
Pages: Ferry map, Sailings (OK = next route), Weather, Rain & cloud (OK = hour), Calendar (ICAL_URL in secrets.h),
Horoscope, Tides/sun/moon (NOAA station 9445882). Hold MENU 1.2 s = page manager (OK show/hide, hold OK grab+move, EXIT save).
Refresh: partial window for page changes and data updates, full refresh every 6 partials or 10 min (see FULL_EVERY / FULL_MS /
USE_PARTIAL at the top of ferry_display.ino). Data for every page is fetched in the background while the buttons are idle.
Verify on hardware: partial refresh on this panel variant; WSDOT terminal ids for non-Seattle/Bainbridge routes (ROUTES table).
Host render check: tools/build_host.py then g++ sim/main.cpp (outputs PBMs in out/).
secrets.h needs WIFI_SSID, WIFI_PASS, WSDOT_CODE; optional FREE_ASTRO_KEY, ICAL_URL.
