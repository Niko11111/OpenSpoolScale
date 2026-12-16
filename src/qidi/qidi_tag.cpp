#include "qidi_tag.h"

#include <string.h>

// The printer's colordict, index 1 to 24 (officiall_filas_list.cfg). A color
// byte is the index of the nearest of these.
static const uint8_t QIDI_PALETTE[24][3] = {
  {0xFA, 0xFA, 0xFA}, {0x06, 0x06, 0x06}, {0xD9, 0xE3, 0xED}, {0x5C, 0xF3, 0x0F},
  {0x63, 0xE4, 0x92}, {0x28, 0x50, 0xFF}, {0xFE, 0x98, 0xFE}, {0xDF, 0xD6, 0x28},
  {0x22, 0x83, 0x32}, {0x99, 0xDE, 0xFF}, {0x17, 0x14, 0xB0}, {0xCE, 0xC0, 0xFE},
  {0xCA, 0xDE, 0x4B}, {0x13, 0x53, 0xAB}, {0x5E, 0xA9, 0xFD}, {0xA8, 0x78, 0xFF},
  {0xFE, 0x71, 0x7A}, {0xFF, 0x36, 0x2D}, {0xE2, 0xDF, 0xCD}, {0x89, 0x8F, 0x9B},
  {0x6E, 0x38, 0x12}, {0xCA, 0xC5, 0x9F}, {0xF2, 0x86, 0x36}, {0xB8, 0x7F, 0x2B},
};

// The filaments of that list, by the material name a spool carries. The printer
// has no generic entry per material, so this is the plain one of each family
// ("PLA Basic", "PETG Basic") and the specific ones where the name says so.
// Whole names first, then the family a name starts with.
struct MaterialIndex { const char *name; uint8_t index; };

static const MaterialIndex QIDI_EXACT[] = {
  { "PLA-CF", 5 },   { "ABS-GF", 12 },  { "ASA-CF", 20 },  { "PAHT-CF", 30 },
  { "PAHT-GF", 31 }, { "PC/ABS", 34 },  { "PET-CF", 37 },  { "PET-GF", 38 },
  { "PETG-CF", 42 }, { "PETG-GF", 43 },
};

static const MaterialIndex QIDI_FAMILY[] = {
  { "PETG", 39 }, { "PLA", 7 }, { "ABS", 11 }, { "ASA", 18 }, { "PVA", 47 },
  { "TPU", 50 },  { "PC", 23 }, { "PA", 24 },
};

// officiall_filas_list.cfg, [fila1] to [fila50]; the printer leaves some empty.
static const char *const QIDI_NAMES[50] = {
  "PLA Rapido", "PLA Matte", "PLA Metal", "PLA Silk", "PLA-CF", "PLA-Wood", "PLA Basic",
  "PLA Matte Basic", "", "Support For PLA", "ABS Rapido", "ABS-GF", "ABS-Metal",
  "ABS-Odorless", "TPU-GF", "", "", "ASA", "ASA-Aero", "ASA-CF", "", "", "PC", "UltraPA",
  "PA6-CF", "UltraPA-CF25", "PA12-CF", "", "", "PAHT-CF", "PAHT-GF", "Support For PAHT",
  "Support For PET/PA", "PC/ABS-FR", "TPEE", "PEBA", "PET-CF", "PET-GF", "PETG Basic",
  "PETG-Tough", "PETG Rapido", "PETG-CF", "PETG-GF", "PPS-CF", "PETG Translucent", "PPS-GF",
  "PVA", "TPU-AERO 64D", "TPU-Aero", "TPU 95A-HF",
};

const char *qidiTagFilamentName(uint8_t index) {
  return (index >= 1 && index <= 50) ? QIDI_NAMES[index - 1] : "";
}

bool qidiTagPaletteColor(uint8_t index, uint8_t rgb[3]) {
  if (index < 1 || index > 24) return false;
  memcpy(rgb, QIDI_PALETTE[index - 1], 3);
  return true;
}

static void upper(const char *in, char *out, size_t n) {
  size_t i = 0;
  for (; in && in[i] && i + 1 < n; i++)
    out[i] = (in[i] >= 'a' && in[i] <= 'z') ? (char)(in[i] - 32) : in[i];
  out[i] = '\0';
}

uint8_t qidiTagFilamentIndex(const char *material) {
  char up[24];
  upper(material, up, sizeof(up));
  if (!up[0]) return 0;

  for (const MaterialIndex &m : QIDI_EXACT)
    if (strcmp(up, m.name) == 0) return m.index;

  // A prefix that ends at a boundary: "PLA+" and "PETG HF" are PLA and PETG,
  // "PCTG" is not PC.
  for (const MaterialIndex &m : QIDI_FAMILY) {
    const size_t n = strlen(m.name);
    if (strncmp(up, m.name, n) != 0) continue;
    const char c = up[n];
    if (c == '\0' || c == '-' || c == '+' || c == ' ' || c == '_' || (c >= '0' && c <= '9'))
      return m.index;
  }
  return 0;
}

static int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

uint8_t qidiTagColorIndex(const char *color_hex) {
  if (!color_hex) return 1;
  if (*color_hex == '#') color_hex++;
  int v[6];
  for (int i = 0; i < 6; i++) {
    v[i] = hexNibble(color_hex[i]);
    if (v[i] < 0) return 1;           // not a colour: the first one, white
  }
  const int r = v[0] * 16 + v[1], g = v[2] * 16 + v[3], b = v[4] * 16 + v[5];

  uint8_t best = 1;
  long best_d = -1;
  for (int i = 0; i < 24; i++) {
    const long dr = r - QIDI_PALETTE[i][0];
    const long dg = g - QIDI_PALETTE[i][1];
    const long db = b - QIDI_PALETTE[i][2];
    // Weighted like the eye, cheaply: green counts most, blue least.
    const long d = 2 * dr * dr + 4 * dg * dg + 3 * db * db;
    if (best_d < 0 || d < best_d) { best_d = d; best = (uint8_t)(i + 1); }
  }
  return best;
}

static bool isQidi(const char *vendor) {
  char up[8];
  upper(vendor, up, sizeof(up));
  return strncmp(up, "QIDI", 4) == 0;
}

void qidiTagBuild(uint8_t out[QIDI_TAG_LEN], int spool_id, const char *material,
                  const char *color_hex, const char *vendor) {
  memset(out, 0, QIDI_TAG_LEN);
  out[0] = qidiTagFilamentIndex(material);
  out[1] = qidiTagColorIndex(color_hex);
  out[2] = isQidi(vendor) ? 1 : 0;
  out[4] = 'S';
  out[5] = 'M';
  const uint32_t id = spool_id > 0 ? (uint32_t)spool_id : 0;
  out[6] = (uint8_t)(id >> 24);
  out[7] = (uint8_t)(id >> 16);
  out[8] = (uint8_t)(id >> 8);
  out[9] = (uint8_t)id;
}

int qidiTagSpoolId(const uint8_t block[QIDI_TAG_LEN]) {
  if (block[4] != 'S' || block[5] != 'M') return 0;
  const uint32_t id = ((uint32_t)block[6] << 24) | ((uint32_t)block[7] << 16) |
                      ((uint32_t)block[8] << 8) | block[9];
  return id <= 0x7FFFFFFF ? (int)id : 0;
}

// The vendor list on the printer has two entries, Generic and QIDI.
static constexpr uint8_t QIDI_VENDOR_MAX = 1;

static bool zeroFrom(const uint8_t *b, int from, int to) {
  for (int i = from; i < to; i++) if (b[i]) return false;
  return true;
}

bool qidiTagDecode(const uint8_t block[QIDI_TAG_LEN], QidiTag *out) {
  const uint8_t fil = block[0], col = block[1], ven = block[2];
  if (col < 1 || col > 24 || ven > QIDI_VENDOR_MAX || block[3] != 0) return false;
  const int id = qidiTagSpoolId(block);
  if (id > 0) {
    // A scale's tag: the marker, the id, zeros behind. A material the list
    // does not know is written as 0.
    if (!zeroFrom(block, 10, QIDI_TAG_LEN)) return false;
    if (fil != 0 && !qidiTagFilamentName(fil)[0]) return false;
  } else {
    // QIDI's own: the three bytes and nothing else, a filament the list names.
    if (!zeroFrom(block, 3, QIDI_TAG_LEN) || !qidiTagFilamentName(fil)[0]) return false;
  }
  if (out) {
    out->filament = fil;
    out->color    = col;
    out->vendor   = ven;
    out->spool_id = id;
  }
  return true;
}
