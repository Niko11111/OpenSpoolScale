#include "snapmaker_tag.h"

#include <stdio.h>
#include <string.h>

#include "bambu/bambu_tag.h"
#include "services/spool_color.h"

// The record keeps the longest name whole, "PETG-CF Full Spectrum".
static_assert(sizeof(BambuTagData::material) >= SNAPMAKER_MATERIAL_MAX,
              "g_tag.material cuts Snapmaker names");

// What a spool can carry, the same windows as bambu/bambu_tag.cpp: outside
// them the block did not read what it should, and the field stays 0.
#define SNAPMAKER_DIAMETER_MIN_X100   100
#define SNAPMAKER_DIAMETER_MAX_X100   350
#define SNAPMAKER_LENGTH_MIN_M         10
#define SNAPMAKER_LENGTH_MAX_M       2000
#define SNAPMAKER_DRY_TEMP_MIN_C       30
#define SNAPMAKER_DRY_TEMP_MAX_C      120
#define SNAPMAKER_DRY_HOURS_MAX        48
#define SNAPMAKER_ALPHA_INVERT       0xFF

// A sector that authenticates with keys derived from Snapmaker's salt is
// Snapmaker's, whatever the vendor block says.
#define SNAPMAKER_VENDOR_DEFAULT  "Snapmaker"
#define SNAPMAKER_MATERIAL_UNKNOWN "Unknown"

struct SnapmakerName {
  uint16_t id;
  const char* name;
};

// FILAMENT_PROTO_MAIN_TYPE_* of filament_protocol.py.
static const SnapmakerName MAIN_TYPES[] = {
  { 1, "PLA" },      { 2, "PETG" },     { 3, "ABS" },      { 4, "TPU" },
  { 5, "PVA" },      { 6, "ASA" },      { 9, "PA" },       { 10, "PA-CF" },
  { 11, "PA-GF" },   { 12, "PC" },      { 17, "PETG-CF" }, { 20, "PLA-CF" },
  { 22, "PEBA" },    { 23, "TPE" },     { 24, "PAHT-CF" }, { 25, "PA6-CF" },
  { 26, "PA6-GF" },  { 27, "ASA-CF" },
};

// FILAMENT_PROTO_SUB_TYPE_*; 0 is no line at all ("ASA").
static const SnapmakerName SUB_TYPES[] = {
  { 1, "Basic" },        { 2, "Matte" },        { 3, "SnapSpeed" },
  { 4, "Silk" },         { 5, "Support" },      { 6, "HF" },
  { 7, "95A" },          { 8, "95A HF" },       { 9, "90A" },
  { 10, "85A" },         { 11, "Wood" },        { 12, "Translucent" },
  { 13, "Full Spectrum" }, { 14, "Glow" },      { 15, "Rainbow" },
  { 16, "Marble" },      { 17, "Starlight" },   { 18, "Aero" },
};

template <size_t N>
static const char* nameFor(const SnapmakerName (&table)[N], uint16_t id, const char* fallback) {
  for (const SnapmakerName& n : table) {
    if (n.id == id) return n.name;
  }
  return fallback;
}

static uint16_t le16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static uint32_t rgbAt(const uint8_t* p) {
  return ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
}

// A block of ASCII, NUL-padded, ending at the first byte that is not
// printable. Never longer than the block, whatever follows it.
static void copyText(char* out, const uint8_t* block) {
  size_t n = 0;
  while (n < SNAPMAKER_TEXT_MAX && block[n] >= 0x20 && block[n] <= 0x7E) {
    out[n] = (char)block[n];
    n++;
  }
  out[n] = '\0';
}

// "YYYYMMDD" or nothing: a tag without a date leaves zeros there.
static void copyDate(char* out, const uint8_t* block) {
  out[0] = '\0';
  for (int i = 0; i < SNAPMAKER_DATE_LEN; i++) {
    if (block[i] < '0' || block[i] > '9') return;
  }
  memcpy(out, block, SNAPMAKER_DATE_LEN);
  out[SNAPMAKER_DATE_LEN] = '\0';
}

static void decodeSector1(const SnapmakerSector& s, SnapmakerTag* out) {
  const uint8_t* b4 = s[0];
  out->version = le16(b4);
  out->main_type = le16(b4 + 2);
  out->sub_type = le16(b4 + 4);
  out->color_count = b4[8];
  out->alpha = (uint8_t)(SNAPMAKER_ALPHA_INVERT - b4[9]);
  out->multi_mode = b4[10];
  for (int i = 0; i < SNAPMAKER_COLOURS_MAX; i++) out->rgb[i] = rgbAt(s[1] + 3 * i);
  out->sku = (uint32_t)s[2][0] | ((uint32_t)s[2][1] << 8) | ((uint32_t)s[2][2] << 16) |
             ((uint32_t)s[2][3] << 24);

  const char* material = nameFor(MAIN_TYPES, out->main_type, SNAPMAKER_MATERIAL_UNKNOWN);
  const char* line = nameFor(SUB_TYPES, out->sub_type, "");
  if (line[0]) {
    snprintf(out->material, sizeof(out->material), "%s %s", material, line);
  } else {
    snprintf(out->material, sizeof(out->material), "%s", material);
  }
}

static void decodeSector2(const SnapmakerSector& s, SnapmakerTag* out) {
  const uint8_t* b8 = s[0];
  const uint8_t* b9 = s[1];
  out->diameter_x100 = le16(b8);
  out->weight_g = le16(b8 + 2);
  out->length_m = le16(b8 + 4);
  out->dry_temp_c = le16(b9);
  out->dry_hours = le16(b9 + 2);
  out->nozzle_max_c = le16(b9 + 4);
  out->nozzle_min_c = le16(b9 + 6);
  out->bed_type = le16(b9 + 8);
  out->bed_temp_c = le16(b9 + 10);
  out->first_layer_c = le16(b9 + 12);
  out->other_layer_c = le16(b9 + 14);
  copyDate(out->production_date, s[2]);
  out->rsa_key_version = le16(s[2] + 8);
}

void snapmakerDecode(const SnapmakerSector* sector0, const SnapmakerSector* sector1,
                     const SnapmakerSector* sector2, SnapmakerTag* out) {
  memset(out, 0, sizeof(*out));
  if (sector0) {
    copyText(out->vendor, (*sector0)[1]);
    copyText(out->manufacturer, (*sector0)[2]);
  }
  out->sector1_ok = sector1 != nullptr;
  out->sector2_ok = sector2 != nullptr;
  if (sector1) decodeSector1(*sector1, out);
  if (sector2) decodeSector2(*sector2, out);
}

// The first colour always, as before the count was read: a count of 0, or
// one past Snapmaker's five, says nothing the colour block does not.
static void fillColours(const SnapmakerTag& t, BambuTagData* tag) {
  const SpoolColor first = spoolColorFromRgba((uint8_t)(t.rgb[0] >> 16), (uint8_t)(t.rgb[0] >> 8),
                                              (uint8_t)t.rgb[0], t.alpha);
  tag->color = first;
  tag->color_hex[0] = '\0';
  // A clear filament names no hue; 000000 would make it black.
  if (spoolColorNamesHue(first)) {
    snprintf(tag->color_hex, sizeof(tag->color_hex), "#%06X", (unsigned)first.rgb);
  }
  const bool counted = t.color_count >= 1 && t.color_count <= SNAPMAKER_COLOURS_MAX;
  tag->color_count = counted ? t.color_count : 1;
  if (tag->color_count < 2) return;
  // One alpha for the whole spool; only the second colour has a place here.
  tag->color2 = spoolColorFromRgba((uint8_t)(t.rgb[1] >> 16), (uint8_t)(t.rgb[1] >> 8),
                                   (uint8_t)t.rgb[1], t.alpha);
}

static void fillSector2(const SnapmakerTag& t, BambuTagData* tag) {
  tag->spool_weight = t.weight_g;
  tag->temp_max = t.nozzle_max_c;
  tag->temp_min = t.nozzle_min_c;
  snprintf(tag->production_date, sizeof(tag->production_date), "%s", t.production_date);
  if (t.diameter_x100 >= SNAPMAKER_DIAMETER_MIN_X100 &&
      t.diameter_x100 <= SNAPMAKER_DIAMETER_MAX_X100) {
    tag->diameter_mm = t.diameter_x100 / 100.0f;
  }
  if (t.length_m >= SNAPMAKER_LENGTH_MIN_M && t.length_m <= SNAPMAKER_LENGTH_MAX_M) {
    tag->length_m = t.length_m;
  }
  if (t.dry_temp_c >= SNAPMAKER_DRY_TEMP_MIN_C && t.dry_temp_c <= SNAPMAKER_DRY_TEMP_MAX_C &&
      t.dry_hours >= 1 && t.dry_hours <= SNAPMAKER_DRY_HOURS_MAX) {
    tag->dry_temp_c = t.dry_temp_c;
    tag->dry_hours = t.dry_hours;
  }
}

void snapmakerFillTagData(const SnapmakerTag& t, BambuTagData* tag) {
  snprintf(tag->vendor, sizeof(tag->vendor), "%s",
           t.vendor[0] ? t.vendor : SNAPMAKER_VENDOR_DEFAULT);
  if (t.sector1_ok) {
    snprintf(tag->material, sizeof(tag->material), "%s", t.material);
    fillColours(t, tag);
  }
  if (t.sector2_ok) fillSector2(t, tag);
}
