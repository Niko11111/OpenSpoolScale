#include "services/tag_read_mode.h"

#include "hardware/sd_logger.h"
#include "services/prefs_store.h"
#include "services/tag_family.h"
#include "services/user_options.h"

namespace {

struct FamilyState {
  const char* name;         // for the log
  const char* mode_key;
  const char* seen_key;
  const char* switch_key;   // the old on/off switch
  bool*       gate;         // g_creality_tags, g_snapmaker_tags or g_qidi_tags
  TagReadMode mode;
  bool        seen;
  // The mode of a scale that never chose one. QIDI is on: this firmware is
  // built for the QIDI Box, and a tag on the factory key costs nothing to ask.
  TagReadMode first_mode;
};

FamilyState s_families[] = {
  {"Creality",  "creality_m",  "creality_l",  "creality",  &g_creality_tags,  TAG_READ_AUTO, false, TAG_READ_AUTO},
  {"Snapmaker", "snapmaker_m", "snapmaker_l", "snapmaker", &g_snapmaker_tags, TAG_READ_AUTO, false, TAG_READ_AUTO},
  {"QIDI",      "qidi_m",      "qidi_l",      "qidi",      &g_qidi_tags,      TAG_READ_ON,   false, TAG_READ_ON},
};

// The index of each family in s_families is its TagReadFamily.
static_assert(TAG_READ_QIDI == 2, "QIDI is the third row");

constexpr int FAMILY_COUNT = sizeof(s_families) / sizeof(s_families[0]);

FamilyState* familyState(TagReadFamily family) {
  return (int)family < FAMILY_COUNT ? &s_families[family] : nullptr;
}

const char* modeName(TagReadMode mode) {
  switch (mode) {
    case TAG_READ_ON:  return "on";
    case TAG_READ_OFF: return "off";
    default:           return "automatic";
  }
}

void applyGate(FamilyState& f) { *f.gate = tagReadActive(f.mode, f.seen); }

}  // namespace

void tagReadModeLoad() {
  for (FamilyState& f : s_families) {
    const bool has_mode = prefsHasKey(f.mode_key);
    const bool has_switch = prefsHasKey(f.switch_key);
    f.mode = tagReadModeFromPrefs(has_mode, has_mode ? prefsGetUChar(f.mode_key, 0) : 0,
                                  has_switch, has_switch && prefsGetBool(f.switch_key, false));
    if (!has_mode && !has_switch) f.mode = f.first_mode;
    f.seen = prefsGetBool(f.seen_key, false);
    applyGate(f);
    logSDf("NFC: %s tags %s%s", f.name, modeName(f.mode),
           f.mode == TAG_READ_AUTO ? (f.seen ? ", seen on this scale" : ", none seen yet") : "");
  }
}

TagReadMode tagReadModeOf(TagReadFamily family) {
  const FamilyState* f = familyState(family);
  return f ? f->mode : TAG_READ_OFF;
}

bool tagReadSeen(TagReadFamily family) {
  const FamilyState* f = familyState(family);
  return f && f->seen;
}

bool tagReadSetMode(TagReadFamily family, uint8_t mode) {
  FamilyState* f = familyState(family);
  if (!f || !tagReadModeValid(mode)) return false;
  f->mode = (TagReadMode)mode;
  prefsPutUChar(f->mode_key, mode);
  applyGate(*f);
  logSDf("Web: %s tags -> %s", f->name, modeName(f->mode));
  return true;
}

void tagReadNoteSeen(TagReadFamily family) {
  FamilyState* f = familyState(family);
  if (!f || f->seen) return;
  f->seen = true;
  prefsPutBool(f->seen_key, true);
  applyGate(*f);
  logSDf("NFC: first %s tag on this scale%s", f->name,
         f->mode == TAG_READ_AUTO ? " - its tags are read in full from now on" : "");
}

bool tagReadProbeAllowed(TagReadFamily family) {
  const FamilyState* f = familyState(family);
  return f && tagReadMayProbe(f->mode, f->seen);
}

void tagReadForgetSeen() {
  for (FamilyState& f : s_families) {
    f.seen = false;
    prefsRemoveKey(f.seen_key);
    applyGate(f);
  }
  const int creality = tagFamilyForgetAll(TAG_FAMILY_CREALITY);
  const int snapmaker = tagFamilyForgetAll(TAG_FAMILY_SNAPMAKER);
  const int qidi = tagFamilyForgetAll(TAG_FAMILY_QIDI);
  logSDf("Web: Creality, Snapmaker and QIDI tags back to none seen, %d + %d + %d remembered tags forgotten",
         creality, snapmaker, qidi);
}
