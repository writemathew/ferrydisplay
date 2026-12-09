// Data types in their own header: the Arduino IDE auto-generates function prototypes
// above the sketch code, so structs used in function signatures must be declared first.
#pragma once
#include <Arduino.h>
#include <time.h>
#include "nb_gfx.h"
struct Boat { String name; float lat, lon, heading; bool estimated; int late = -1; String eta; };   // late: min behind schedule when underway (-1 = at dock / unknown); eta "6:09"
struct Sailing { String time; int cars; bool cancelled; String vessel; };   // cars = -1 if unknown
// Every in-service boat in the system (all-routes map, P4): route = WSDOT OpRouteAbbrev ("sea-bi", "f-v-s", ...)
struct VBoat { String route; float lat, lon, heading; int late; String eta; bool atDock; String name; };
// Next departures from one terminal (any destination), from terminalsailingspace: dests = destination initials
struct TDep { String time; String dests; int cars; bool cxl; };

// Weather page data. 'source' says where current conditions came from: "open-meteo" now,
// later the house weather station (temp, humidity, pressure) with Open-Meteo for the forecast.
struct WeatherData {
  String source;
  String nowTime;                 // "2026-11-29T13:00" local
  float temp, feels, wind, humidity, pressHpa, pressTrend;   // wind in mph
  int windDir;                    // degrees   // trend = hPa change over the last 3 h (NAN if unknown)
  int code;                       // WMO weather code
  float hi, lo, rainToday;        // today's forecast high/low (F) and total rain (in)
  int nH; String hTime[12]; float hTemp[12], hPop[12]; int hCode[12];   // next 12 hours
  int nQ; String qTime[8]; float qRain[8];               // next 2 hours in 15-min steps (in)
  // P4 forecast, 3-day view + 10-day outlook (Mat, 2026-12-08). Wind in kt, rain in inches, AQI = daily max US AQI
  int nD; String dDate[10]; int dCode[10], dWdir[10]; float dHi[10], dLo[10], dPop[10], dRain[10], dWind[10], dGust[10], dUv[10];
  String dRise[3], dSet[3]; float dAqi[3] = {NAN, NAN, NAN}, aqiNow = NAN;
};

// Kitsap rain/cloud page: Open-Meteo model values on a 12 x 9 grid, now and the next 3 hours.
#define RGX 12
#define RGY 9
struct RadarData {
  int nHours;
  String hourTime[4];             // "2026-11-29T13:00"
  float rain[4][RGY][RGX];        // in/h
  float cloud[4][RGY][RGX];       // %
  float wind[4][RGY][RGX], wdir[4][RGY][RGX];   // knots, degrees the wind comes from (P4 rain map arrows)
  float temp[4][RGY][RGX];        // deg F (P4 colour layers, prototype 2026-12-08)
  float aqi[RGY][RGX], sst[RGY][RGX];   // US AQI, sea surface deg F (prototype: not fetched yet)
};

// Today page (FreeAstroAPI daily sign horoscope), field names from its docs (2026-11-29).
struct Horoscope {
  String date, sign, theme, keywords, moonSign, moonPhase, luckyColor, luckyNumber, luckyTime;
  int overall, love, career, money, health;
};

// Week ahead page: one exact aspect. kind: 0 conj, 1 sextile, 2 square, 3 trine, 4 opposition.
struct AspectHit { double d; int a, b, kind; };

// ---- added for style A / retail build (2026-11-30) ----
struct Fnt { const GFXfont* f; int asc; int px; };          // pre-rendered font; asc = ascender line above the baseline
struct RouteDef { const char* code; const char* title; const char* a; const char* b; int idA, idB; };   // WSDOT terminal ids
struct TideEvt { time_t t; float v; char type; };            // type 'H' or 'L'
struct CalEvt { time_t t; bool allDay; char title[36]; };
struct CalItem { const CalEvt* e; bool little; };            // calendar list row: an event or a Little Thing    // t = local wall-clock seconds (not UTC), see calendar.ino
struct PageDef { const char* name; void (*draw)(); String (*sig)(); bool legacy; };
struct IcsEvt { long start; bool allDay, cancelled; String title, rrule; long ex[6]; int nEx; };   // calendar.ino parser state
// Rotation helper for the ferry map's boat shapes (ferry_b.ino): x forward, y to starboard.
struct Rot { float cx, cy, ca, sa; void p(float x, float y, float& ox, float& oy) const { ox = cx + x * ca - y * sa; oy = cy + x * sa + y * ca; } };
