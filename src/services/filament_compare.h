#pragma once

#include <stdint.h>

// ============================================================
//  WHETHER A TAG AND A SPOOL NAME THE SAME FILAMENT
//
//  One rule for every tag the scale can write: an NTAG record
//  (services/tag_inspect.cpp) and a Creality tag
//  (services/tag_write.cpp). Before this, Creality tags were judged by the
//  code in Creality's database, and a spool made from a "Hyper PLA" tag was
//  another filament because its name held the colour ("Hyper 9E007E",
//  16.12.2026).
//
//  Plain C++ without Arduino, so test/test_filament_compare.py compiles
//  exactly this file.
// ============================================================

struct FilamentLook {
  const char* brand;      // empty when nobody says
  const char* material;   // "PLA", "PETG-CF"; empty when nobody says
  bool        has_color;
  uint8_t     r, g, b;
};

// The sum of the three channel differences from which two colours count as
// different, the threshold the link flow uses as well.
#define FILAMENT_COLOR_DIST_MAX  120

// What a tag's material field holds at most, so a longer name in the backend
// does not read as another one.
#define FILAMENT_MATERIAL_MAX    16

// Compared are material, brand and colour, each only where both sides say
// something:
//  - material by family where both are known, so "PLA" and "PLA Basic" agree
//  - brand with the maker's short name resolved ("AC" is Anycubic); a spool
//    of "Generic" names no brand
//  - colour by distance, only where both have one (has_color). A caller
//    whose records show a missing colour as black or grey says so there.
bool filamentDiffers(const FilamentLook& tag, const FilamentLook& spool);
