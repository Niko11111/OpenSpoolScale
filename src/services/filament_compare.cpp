#include "filament_compare.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "material_family.h"
#include "tag_create_record.h"

// The stand-in for a spool with no vendor, not a brand.
#define BRAND_NONE  "Generic"

static bool materialDiffers(const char* tag, const char* spool) {
  if (!tag || !tag[0] || !spool || !spool[0]) return false;
  char a[FILAMENT_MATERIAL_MAX + 1], b[FILAMENT_MATERIAL_MAX + 1];
  snprintf(a, sizeof(a), "%s", tag);
  snprintf(b, sizeof(b), "%s", spool);
  const MatFamily* fa = matchFamily(a);
  const MatFamily* fb = matchFamily(b);
  // Two names outside the family list are only the same filament when they
  // are spelled the same.
  return (fa && fb) ? fa != fb : strcasecmp(a, b) != 0;
}

static bool brandDiffers(const char* tag, const char* spool) {
  if (!tag || !tag[0] || !spool || !spool[0] || strcasecmp(spool, BRAND_NONE) == 0) return false;
  if (strcasecmp(tag, spool) == 0) return false;
  char maker[TAG_RECORD_BRAND_MAX + 1];
  tagCreateMakerName(tag, maker, sizeof(maker));
  return !tagCreateVendorIs(spool, maker);
}

static bool colorDiffers(const FilamentLook& tag, const FilamentLook& spool) {
  if (!tag.has_color || !spool.has_color || (!spool.r && !spool.g && !spool.b)) return false;
  return abs(tag.r - spool.r) + abs(tag.g - spool.g) + abs(tag.b - spool.b) >
         FILAMENT_COLOR_DIST_MAX;
}

bool filamentDiffers(const FilamentLook& tag, const FilamentLook& spool) {
  return materialDiffers(tag.material, spool.material) || brandDiffers(tag.brand, spool.brand) ||
         colorDiffers(tag, spool);
}
