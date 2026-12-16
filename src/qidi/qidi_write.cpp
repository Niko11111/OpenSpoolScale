#include "qidi_write.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "app/app_state.h"
#include "bambu/bambu_tag.h"
#include "hardware/sd_logger.h"
#include "qidi/qidi_tag.h"
#include "services/spool_color.h"
#include "services/tag_family.h"
#include "services/tag_read_mode.h"

// Block 4 is the first block of sector 1, the one the Box reads.
static constexpr uint8_t QIDI_SECTOR = QIDI_TAG_BLOCK / 4;
static_assert(QIDI_TAG_BLOCK % 4 == 0, "the record is the first block of its sector");
static_assert(QIDI_TAG_LEN == MIFARE_BLOCK_BYTES, "one block");

static const uint8_t FACTORY_KEY[MIFARE_KEY_BYTES] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// The Box opens the tag with the factory key, so that is the format's key too.
static bool qidiKey(const uint8_t[4], uint8_t key[MIFARE_KEY_BYTES]) {
  memcpy(key, FACTORY_KEY, MIFARE_KEY_BYTES);
  return true;
}

static bool isQidiRecord(const uint8_t blocks[MIFARE_DATA_BLOCKS_MAX][MIFARE_BLOCK_BYTES]) {
  return qidiTagDecode(blocks[0], nullptr);
}

void qidiEraseJob(MifareWriteJob* job) {
  memset(job, 0, sizeof(*job));
  job->label         = "QIDI";
  job->sector        = QIDI_SECTOR;
  job->data_blocks   = 1;
  job->own_key       = qidiKey;
  job->is_own_record = isQidiRecord;
  job->set_trailer   = false;   // the Box needs the factory key
  job->family        = TAG_FAMILY_QIDI;
}

bool qidiBuildJob(JsonObjectConst sp, int spool_id, MifareWriteJob* job,
                  char* text, size_t text_len) {
  if (spool_id <= 0) return false;
  qidiEraseJob(job);
  qidiTagBuild(job->data[0], spool_id, sp["filament"]["material"] | "",
               sp["filament"]["color_hex"] | "", sp["filament"]["vendor"]["name"] | "");
  const uint8_t* b = job->data[0];
  snprintf(text, text_len, "spool %d, filament %u (%s), color %u, vendor %u", spool_id,
           (unsigned)b[0], qidiTagFilamentName(b[0])[0] ? qidiTagFilamentName(b[0]) : "-",
           (unsigned)b[1], (unsigned)b[2]);
  return true;
}

void qidiWritten(const uint8_t uid[4], const char*) {
  // On the factory key, so mifareWrite() could not tell it from any other
  // tag that holds data: the record says it is QIDI's.
  tagFamilySet(uid, TAG_FAMILY_QIDI);
}

bool qidiHeldRecord(const uint8_t uid[4], uint8_t block[MIFARE_BLOCK_BYTES]) {
  uint8_t held[MIFARE_DATA_BLOCKS_MAX][MIFARE_BLOCK_BYTES];
  if (!mifareFactoryHeld(uid, held) || !qidiTagDecode(held[0], nullptr)) return false;
  memcpy(block, held[0], MIFARE_BLOCK_BYTES);
  return true;
}

bool qidiFillFromProbe(const uint8_t uid[4], const char* uid_str) {
  uint8_t block[MIFARE_BLOCK_BYTES];
  QidiTag t;
  if (!qidiHeldRecord(uid, block) || !qidiTagDecode(block, &t)) return false;

  snprintf(g_tag.decoder, sizeof(g_tag.decoder), "QIDI");
  snprintf(g_tag.vendor, sizeof(g_tag.vendor), "%s", t.vendor ? "QIDI" : "Generic");
  const char* name = qidiTagFilamentName(t.filament);
  if (name[0]) {
    snprintf(g_tag.detailed_filament, sizeof(g_tag.detailed_filament), "%s", name);
    // "PETG Basic" -> material "PETG": the family is what the backend and the
    // link list compare; the full name stays in detailed_filament.
    char mat[sizeof(g_tag.material)];
    snprintf(mat, sizeof(mat), "%s", name);
    char* sp = strchr(mat, ' ');
    if (sp && strncmp(mat, "Support", 7) != 0) *sp = '\0';
    snprintf(g_tag.material, sizeof(g_tag.material), "%s", mat);
    snprintf(g_tag.filament_type, sizeof(g_tag.filament_type), "%s", mat);
  }
  uint8_t rgb[3];
  if (qidiTagPaletteColor(t.color, rgb)) {
    snprintf(g_tag.color_hex, sizeof(g_tag.color_hex), "#%02X%02X%02X", rgb[0], rgb[1], rgb[2]);
    g_tag.color = spoolColorFromRgba(rgb[0], rgb[1], rgb[2], 0xFF);
    g_tag.color_count = 1;
  }
  g_tag.diameter_mm = 1.75f;
  if (t.spool_id > 0) snprintf(g_tag.serial, sizeof(g_tag.serial), "%d", t.spool_id);

  tagFamilySet(uid, TAG_FAMILY_QIDI);
  tagReadNoteSeen(TAG_READ_QIDI);
  logSDf("QIDI: %s filament %u (%s), color %u %s, vendor %s%s%s", uid_str, (unsigned)t.filament,
         name[0] ? name : "-", (unsigned)t.color, g_tag.color_hex, g_tag.vendor,
         t.spool_id > 0 ? ", written by a scale for spool " : ", QIDI's own tag",
         t.spool_id > 0 ? g_tag.serial : "");
  return true;
}
