// split_data: arrays live in kitsap_map_data.cpp
// Kitsap rain/cloud page base layers, 400x300, 1 bit/pixel, MSB first.
// Coastline (c) OpenStreetMap contributors, ODbL. Generated 2026-11-29.
// Projection: x = (lon + 123.36) * 266.67 ; y = (48.00 - lat) * 384.6
#pragma once
#include <Arduino.h>
// 1 = land, 0 = water (Puget Sound, Hood Canal, Lake Washington/Union/Sammamish)
extern const uint8_t KITSAP_LAND[15000];
// 1 = coastline stroke (about 2 px)
extern const uint8_t KITSAP_COAST[15000];
