#pragma once

#include <stdint.h>

struct BambuTagData;

// ============================================================
//  SNAPMAKER TAG: THE BYTES
//
//  What sectors 0 to 2 of a Snapmaker spool tag (MIFARE Classic 1K) say,
//  decoded without the reader, so a host test can hold it against tags read
//  on a Snapmaker U1. The layout is Snapmaker's own parser
//  (Snapmaker/u1-klipper, klippy/extras/filament_protocol.py, GPL-3.0,
//  m1_proto_data_parse and its M1_PROTO_*_POS); every number is little
//  endian unless it says otherwise.
//
//    block 1   vendor, ASCII            block 2   manufacturer, ASCII
//    block 4   0-1 version, 2-3 material, 4-5 line, 6-7 tray,
//              8 colour count, 9 alpha stored as 0xFF minus it, 10 mode
//    block 5   up to five colours, RGB, three bytes each
//    block 6   0-3 SKU
//    block 8   0-1 diameter in 1/100 mm, 2-3 net weight g, 4-5 length m
//    block 9   0-1 drying C, 2-3 drying h, 4-5 nozzle max, 6-7 nozzle min,
//              8-9 bed type, 10-11 bed C, 12-13 first layer, 14-15 others
//    block 10  0-7 manufacture date "YYYYMMDD", 8-9 RSA key version
//
//  Sectors 10 to 15 hold an RSA signature over sectors 0 to 9; the scale
//  does not check it. Snapmaker's parser never reads the date, which is why
//  the U1 shows 1970-01-01; the tags carry a real one.
// ============================================================

#define SNAPMAKER_COLOURS_MAX     5
#define SNAPMAKER_TEXT_MAX       16   // one block of ASCII
#define SNAPMAKER_DATE_LEN        8   // "YYYYMMDD"
#define SNAPMAKER_MATERIAL_MAX   24   // "PETG-CF Full Spectrum" and its NUL

struct SnapmakerTag {
  char     vendor[SNAPMAKER_TEXT_MAX + 1];
  char     manufacturer[SNAPMAKER_TEXT_MAX + 1];
  uint16_t version;
  uint16_t main_type;
  uint16_t sub_type;
  // "PLA SnapSpeed", "ASA" for a tag without a line, "Unknown" for a
  // material id the table does not hold. Empty when sector 1 did not read.
  char     material[SNAPMAKER_MATERIAL_MAX];
  uint8_t  alpha;           // 0xFF opaque, already turned back
  uint8_t  color_count;     // as the tag says, Snapmaker allows 0 to 5
  uint8_t  multi_mode;      // undefined in Snapmaker's code, passed through
  uint32_t rgb[SNAPMAKER_COLOURS_MAX];   // 0xRRGGBB
  uint32_t sku;
  uint16_t diameter_x100;
  uint16_t weight_g;
  uint16_t length_m;
  uint16_t dry_temp_c;
  uint16_t dry_hours;
  uint16_t nozzle_max_c;
  uint16_t nozzle_min_c;
  uint16_t bed_type;
  uint16_t bed_temp_c;
  uint16_t first_layer_c;
  uint16_t other_layer_c;
  char     production_date[SNAPMAKER_DATE_LEN + 1];  // empty unless 8 digits
  uint16_t rsa_key_version;
  bool     sector1_ok;
  bool     sector2_ok;
};

// One sector as read, its four blocks trailer included. A sector that did
// not read is passed as null and its fields stay 0.
typedef uint8_t SnapmakerSector[4][16];

void snapmakerDecode(const SnapmakerSector* sector0, const SnapmakerSector* sector1,
                     const SnapmakerSector* sector2, SnapmakerTag* out);

// Carries what the tag says into the record the screens and "new from tag"
// read. Leaves the UID and everything else in tag alone. Values outside what
// a spool can carry stay 0, as on a Bambu tag (bambu/bambu_tag.cpp).
void snapmakerFillTagData(const SnapmakerTag& t, BambuTagData* tag);
