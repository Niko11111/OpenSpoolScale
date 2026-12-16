#include "services/cfs_offer.h"

#include <stdio.h>
#include <string.h>

#include "creality/creality_scan.h"
#include "creality/creality_tag.h"
#include "qidi/qidi_tag.h"
#include "services/mifare_data_rules.h"
#include "services/mifare_write.h"
#include "services/tag_family.h"
#include "services/tag_write.h"
#include "services/user_options.h"
// Last: T() is a macro, and ArduinoJson uses T as a template parameter.
#include "lang.h"

// "AA:BB:CC:DD" as the four bytes of a MIFARE UID.
static bool uidBytes(const char* str, uint8_t uid[4]) {
  unsigned b[4];
  if (!str || sscanf(str, "%2x:%2x:%2x:%2x", &b[0], &b[1], &b[2], &b[3]) != 4) return false;
  for (int i = 0; i < 4; i++) uid[i] = (uint8_t)b[i];
  return true;
}

void cfsShownFormat(const char* uid_str, uint8_t kind, const char* cached_fmt,
                    char* out, size_t out_size) {
  uint8_t uid[4];
  const bool empty = kind == TAG_KIND_MIFARE && uidBytes(uid_str, uid) &&
                     (tagFamilyGet(uid) == TAG_FAMILY_BLANK || crealityTagEmpty(uid));
  const bool blank = cfsShowsBlank(kind == TAG_KIND_MIFARE, cached_fmt, empty);
  snprintf(out, out_size, "%s", blank ? "blank" : (cached_fmt ? cached_fmt : ""));
}

bool cfsHeldData(const char* uid_str) {
  uint8_t uid[4];
  uint8_t held[MIFARE_DATA_BLOCKS_MAX][MIFARE_BLOCK_BYTES];
  return uidBytes(uid_str, uid) && mifareFactoryHeld(uid, held);
}

// The cached tag's format as the card shows it.
static void readerFormat(char* out, size_t out_size) {
  cfsShownFormat(tagCachedUid(), tagCachedKindCode(), tagCachedInfo()->fmt, out, out_size);
}

bool cfsWritableOnReader() {
  char fmt[16];
  readerFormat(fmt, sizeof(fmt));
  return mifareWritableShown(tagCachedKindCode() == TAG_KIND_MIFARE, fmt,
                             cfsHeldData(tagCachedUid()));
}

bool mifareWritableShown(bool is_mifare, const char* shown_fmt, bool held) {
  return mifareWritable(g_qidi_tags, g_creality_tags, is_mifare, shown_fmt, held);
}

bool cfsErasableOnReader() {
  return mifareErasable(g_qidi_tags, g_creality_tags, tagCachedKindCode() == TAG_KIND_MIFARE,
                        tagCachedInfo()->fmt);
}

bool cfsReaderShowsBlank() {
  char fmt[16];
  readerFormat(fmt, sizeof(fmt));
  return !strcmp(fmt, "blank");
}

uint8_t cfsAskFor(int spool_id, const char* uid_str, const char* shown_fmt) {
  const bool is_creality = shown_fmt && !strcmp(shown_fmt, "Creality");
  bool checked = false, own = false, differs = false, serial_only = false;
  if (is_creality)
    checked = tagCrealityCheck(spool_id, uid_str, &own, &differs, &serial_only);
  const bool held = !is_creality && cfsHeldData(uid_str);
  return cfsAskVariant(is_creality, checked, own, serial_only, held);
}

bool cfsHeldText(const char* uid_str, char* out, size_t out_size) {
  uint8_t uid[4];
  uint8_t held[MIFARE_DATA_BLOCKS_MAX][MIFARE_BLOCK_BYTES];
  if (!uidBytes(uid_str, uid) || !mifareFactoryHeld(uid, held)) return false;
  // A QIDI Box record: what the Box would show for it, and the spool a scale
  // wrote onto it.
  QidiTag q;
  if (qidiTagDecode(held[0], &q)) {
    const char* name = qidiTagFilamentName(q.filament);
    char what[48];
    if (q.spool_id > 0)
      snprintf(what, sizeof(what), "%s, #%d", name[0] ? name : "?", q.spool_id);
    else
      snprintf(what, sizeof(what), "%s", name[0] ? name : "?");
    snprintf(out, out_size, T(STR_TW_QIDI_DATA), what);
    return true;
  }
  // A CFS write cut short before its trailer leaves the encrypted record under
  // the factory key: the commonest way to end up here.
  CrealityTag t;
  if (crealityDecode(held, &t)) {
    const char* mat = t.material && t.material[0] ? t.material : "?";
    char what[40];
    if (t.has_color) snprintf(what, sizeof(what), "%s, #%02X%02X%02X", mat, t.r, t.g, t.b);
    else             snprintf(what, sizeof(what), "%s", mat);
    snprintf(out, out_size, T(STR_TW_CFS_DATA_CFS), what);
    return true;
  }
  char text[24];
  if (mifareDataText(&held[0][0], sizeof(held), text, sizeof(text)))
    snprintf(out, out_size, T(STR_TW_CFS_DATA_TEXT), text);
  else
    copyT(out, out_size, STR_TW_CFS_DATA_UNKNOWN);
  return true;
}
