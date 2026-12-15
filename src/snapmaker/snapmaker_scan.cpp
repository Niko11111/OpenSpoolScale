#include "snapmaker_scan.h"
#include "snapmaker_kdf.h"
#include "snapmaker_tag.h"
#include "app/app_state.h"
#include "hardware/nfc.h"
#include "hardware/sd_logger.h"
#include "bambu/bambu_tag.h"
#include "services/mifare_write.h"
#include "services/tag_read_mode.h"
#include <Arduino.h>
#include <cstring>
#include <stdio.h>

// The last tag read, also partly, for what g_tag has no field for (SKU,
// maker, bed). Its UID is g_tag's while g_tag still holds this tag.
static SnapmakerTag s_last;
static char s_last_uid[24] = "";

// Everything the tag says, for the U1 users who send a log: they have no
// other way to show what their spool carries. Two lines, each under the
// 160 characters a line of the flash ring keeps (sd_logger.cpp); in one, a
// scale without a card lost the date and the "partial read".
static void logScan(const SnapmakerTag& t, const char* uid_str, SnapmakerScanResult result) {
  logSDf("NFC: Snapmaker tag %s, %s, #%06lX%02X x%u, %s/%s, SKU %lu%s", uid_str,
         t.material[0] ? t.material : "-", (unsigned long)t.rgb[0], t.alpha, t.color_count,
         t.vendor[0] ? t.vendor : "-", t.manufacturer[0] ? t.manufacturer : "-",
         (unsigned long)t.sku, result == SNAPMAKER_SCAN_OK ? "" : " (partial read)");
  logSDf("NFC: Snapmaker %s: %u g, %u m, %u.%02u mm, nozzle %u-%u, bed %u C (%u), "
         "dry %u C %u h, %s, rsa %u", uid_str, t.weight_g, t.length_m, t.diameter_x100 / 100u,
         t.diameter_x100 % 100u, t.nozzle_min_c, t.nozzle_max_c, t.bed_temp_c, t.bed_type,
         t.dry_temp_c, t.dry_hours, t.production_date[0] ? t.production_date : "-",
         t.rsa_key_version);
}

const SnapmakerTag* snapmakerLastTag(const char* uid_str) {
  if (!uid_str || !s_last_uid[0] || strcmp(uid_str, s_last_uid) != 0) return nullptr;
  return &s_last;
}

SnapmakerScanResult scanSnapmakerTag(uint8_t *uid, uint8_t uid_len) {
  if (uid_len != 4) return SNAPMAKER_SCAN_NO_AUTH;
  
  uint8_t keyA[16][6];
  if (!deriveSnapmakerKeys(uid, keyA)) {
    return SNAPMAKER_SCAN_NO_AUTH;
  }
  
  char uid_str[24];
  snprintf(uid_str, sizeof(uid_str), "%02X:%02X:%02X:%02X", uid[0], uid[1], uid[2], uid[3]);

  uint8_t sec0_blocks[4][16];
  
  uint8_t dummy_uid[NFC_UID_MAX];
  uint8_t dummy_uid_len = 0;
  nfcReadPassiveTarget(dummy_uid, &dummy_uid_len, 150); // Wake from HALT

  // No key in any log: logs get passed around, and a line to the card holds
  // the loop for some 26 ms. A tag that is not Snapmaker's says nothing at all
  // here, the caller already logged that it is no Bambu tag either.
  if (!nfcReadMifareSector(0, keyA[0], uid, sec0_blocks, NFC_KEY_A)) {
    return SNAPMAKER_SCAN_NO_AUTH; // Fast fail
  }
  tagReadNoteSeen(TAG_READ_SNAPMAKER);   // a key that opens cannot be mistaken

  uint8_t sec1_blocks[4][16];
  bool sec1_ok = nfcReadMifareSector(1, keyA[1], uid, sec1_blocks, NFC_KEY_A);

  uint8_t sec2_blocks[4][16];
  bool sec2_ok = nfcReadMifareSector(2, keyA[2], uid, sec2_blocks, NFC_KEY_A);
  
  SnapmakerScanResult result = (sec1_ok && sec2_ok) ? SNAPMAKER_SCAN_OK : SNAPMAKER_SCAN_PARTIAL;
  
  memset(&g_tag, 0, sizeof(g_tag));
  memcpy(g_tag.uid, uid, 4);
  snprintf(g_tag.uid_str, sizeof(g_tag.uid_str), "%s", uid_str);
  snapmakerDecode(&sec0_blocks, sec1_ok ? &sec1_blocks : nullptr, sec2_ok ? &sec2_blocks : nullptr,
                  &s_last);
  snprintf(s_last_uid, sizeof(s_last_uid), "%s", uid_str);
  snapmakerFillTagData(s_last, &g_tag);
  snprintf(g_tag.tray_uuid, sizeof(g_tag.tray_uuid), "%s", uid_str);
  logScan(s_last, uid_str, result);

  g_tag_ready = true;
  return result;
}

// The sector the probe asks: the first one, which holds the vendor.
static constexpr int SNAPMAKER_PROBE_SECTOR = 0;

SnapmakerScanResult probeSnapmakerTag(uint8_t *uid, uint8_t uid_len) {
  if (uid_len != 4) return SNAPMAKER_SCAN_NO_AUTH;
  uint8_t keyA[16][6];
  if (!deriveSnapmakerKeys(uid, keyA)) return SNAPMAKER_SCAN_NO_AUTH;
  char uid_str[24];
  snprintf(uid_str, sizeof(uid_str), "%02X:%02X:%02X:%02X", uid[0], uid[1], uid[2], uid[3]);
  const bool opened =
      nfcAuthMifareSector(SNAPMAKER_PROBE_SECTOR, keyA[SNAPMAKER_PROBE_SECTOR], uid, NFC_KEY_A);
  const char* answer = nfcLastAuthWord();
  // Woken either way: an authenticated card does not answer the next poll
  // (creality_scan.cpp), a refused one is off the reader for a while. The
  // same wake the Creality path uses after its reads.
  bool silent = false;
  const int woke = mifareWakeCard(uid, uid_str, &silent);
  if (opened) return scanSnapmakerTag(uid, uid_len);
  logSDf("NFC: %s not opened with the Snapmaker keys, one try, %s (woke=%d)", uid_str, answer,
         woke);
  return SNAPMAKER_SCAN_NO_AUTH;
}
