#include "spoolman_actions.h"
#include "services/tag_field.h"
#include "services/filaman_api.h"
#include "services/tag_uid.h"
#include "services/user_options.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <ctype.h>
#include <lvgl.h>
#include <string.h>
#include <time.h>

#include "app_config.h"
#include "app/deferred_actions.h"
#include "backend.h"
#include "backend_api.h"
#include "bambuddy_api.h"
#include "ui/spoolman_lookup.h"
#include "hardware/sd_logger.h"
#include "user_options.h"
#include "ui/date_display.h"
#include "lang.h"
#include "services/backend.h"
#include "services/backend_profiles.h"
#include "services/load_cell.h"
#include "services/server_reach.h"
#include "services/spool_cache.h"
#include "services/time_service.h"
#include "services/weight_write_rules.h"
#include "ui/main_screen_helpers.h"
#include "ui/info_popup.h"
#include "openprinttag/opt_write.h"
#include "services/tag_tiger.h"




// Holds one tag UID on its way from extra.tag into the card_uids list. The
// longest the scale carries is a Bambu tray uuid at 32 characters, the colon
// form of a 7 byte UID is 20. Same size as sm_tag, which is where it comes from.
#define TAG_MIGRATE_MAX  48

bool reactivateSpool(float remaining) {
  if (!wifi_ok) { Serial.println("reactivateSpool: no WiFi"); return false; }
  if (!sm_found || sm_id == 0) { Serial.println("reactivateSpool: no spool"); return false; }
  if (remaining < 0) remaining = 0;

  // Gross for the backends that subtract the tare themselves, exactly the way
  // the weight path does it: the callers computed remaining as pad minus
  // sm_spool_weight, so adding it back is what the pad showed.
  const float gross = remaining + sm_spool_weight;
  // A weight read outside the load cell's range brings nothing back: it is
  // the weight the spool would come back with (services/load_cell.h).
  if (!loadCellMayWrite(gross, "reactivation")) return false;
  int code = serverReachNote(backendReactivateSpool(cfg_spoolman_base, sm_id, remaining, gross), true);
  logSDf("REACTIVATE ID=%d remaining=%.1fg gross=%.1fg HTTP %d",
         sm_id, remaining, gross, code);
  if (code < 200 || code >= 300) return false;

  // One more active spool than the kept list knows. The stamp would notice at
  // the next link - where there is one; BamBuddy has none.
  spoolCacheForget("spool reactivated");

  // Reloading rather than patching the globals by hand: the spool comes back
  // with a used_weight the server recalculated, and guessing it here is how
  // the display and the database drift apart.
  sm_archived = false;
  querySpoolmanById(sm_id);
  return true;
}

int patchSpoolmanWeight(float remaining, bool skip_cap_check) {
  if (!wifi_ok) { Serial.println("patchSpoolmanWeight: no WiFi"); return PATCH_WEIGHT_NO_TARGET; }
  if (!sm_found || sm_id == 0) { Serial.println("patchSpoolmanWeight: no spool"); return PATCH_WEIGHT_NO_TARGET; }

  // Every weighing reaches a backend through here - the popup, the automatic
  // weighing, the AMS report, the label question - on Spoolman, FilaMan,
  // BamBuddy and the online service alike, so the load cell's range is
  // checked here once rather than at every button. remaining + the empty
  // spool is the reading the value came from, the same sum `measured` below
  // hands the backends.
  if (!loadCellMayWrite(remaining + sm_spool_weight, "weight")) return PATCH_WEIGHT_OVERLOAD;

  // Giving an archived spool a weight is asking for it back. Writing the weight
  // alone would leave it archived AND full, a state no backend has a name for
  // and nothing else in the firmware expects. Reactivating is the honest
  // reading of the gesture, and the green button in the popup is the way that
  // announces it beforehand.
  if (sm_archived) {
    logSDf("Weight on archived spool %d, reactivating instead", sm_id);
    if (!reactivateSpool(remaining)) return PATCH_WEIGHT_NO_TARGET;
    optWeightWritePark(remaining < 0 ? 0 : remaining);
    tagTigerWeightPark(remaining < 0 ? 0 : remaining);
    return 200;
  }

  // BamBuddy's own inventory stores what was consumed and derives the rest
  // from the label weight, so it cannot represent a spool holding more than
  // the label says - the value would read as full again on the next scan.
  // Spoolman behind BamBuddy does the same: it keeps only
  // used_weight = max(initial_weight - remaining, 0), so 1035.9 g on a
  // 1000 g label reads back as 1000 g. Ask rather than let that happen
  // silently, in both inventory modes.
  // The tolerance keeps rounding noise on a genuinely full spool from asking.
  if (!skip_cap_check && backendIsBamBuddy() &&
      sm_total > 0.0f && remaining > sm_total + BB_CAP_TOLERANCE_G) {
    bb_cap_measured_g = remaining;
    bb_cap_label_g    = sm_total;
    show_bb_cap_pending = true;      // the popup is built from appLoop()
    logSDf("BamBuddy: %.0fg measured against a %.0fg label, asking first",
           remaining, sm_total);
    return PATCH_WEIGHT_ASKING;
  }

  // A full UTC time, not the local date it used to be: Spoolman reads a value
  // without a zone as midnight on the server's own clock, so the date could
  // land on the day before. Left out while the clock is not set; nowIsoUtc()
  // then holds a placeholder that must never reach a server.
  char now_iso[32] = "";
  if (last_used_mode == 1 && !nowIsoUtc(now_iso, sizeof(now_iso))) now_iso[0] = '\0';
  Serial.printf("PATCH weight: %.1fg\n", remaining);
  // FilaMan wants the gross weight and subtracts the empty spool weight
  // itself. The callers computed remaining as scale minus sm_spool_weight,
  // so adding it back gives exactly what the scale showed.
  float measured = remaining + sm_spool_weight;
  int code = serverReachNote(backendPatchSpoolRemaining(cfg_spoolman_base, sm_id, remaining,
                                        now_iso[0] ? now_iso : nullptr, nullptr, measured), true);
  logSDf("PATCH weight=%.1fg ID=%d HTTP %d", remaining, sm_id, code);
  if (backendWriteOk(code)) {
    sm_remaining = remaining;
    // The grams the kept spool list shows for this spool. Display only: a row
    // is read from the server again before anything is written to it.
    spoolCacheSetRemaining(sm_id, remaining);
    showSpoolRemaining();
    // The same weight onto an OpenPrintTag, when its switch is on: parked,
    // the loop writes it (opt_write.h).
    optWeightWritePark(remaining);
    // And onto a TigerTag, when its mode allows it for this tag (tag_tiger.h).
    tagTigerWeightPark(remaining);
    struct tm* t = nullptr;
    if (last_used_mode == 1 && lbl_last_used) {
      time_t now = time(nullptr);
      t = localtime(&now);
    }
    if (t) {
      char today_iso[12];
      snprintf(today_iso, sizeof(today_iso), "%04d-%02d-%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
      char today_local[12];
      isoToDe(today_iso, today_local, sizeof(today_local));
      strncpy(sm_last_used, today_local, sizeof(sm_last_used) - 1);
      sm_last_used[sizeof(sm_last_used)-1] = '\0';
      char disp[48];
      driedDisplayStr(today_local, disp, sizeof(disp));
      lv_label_set_text(lbl_last_used, disp);
    }
    Serial.printf("OK: %.1fg saved\n", remaining);
  } else {
    Serial.printf("PATCH error: %d\n", code);
    weight_write_problem_pending = weightWriteProblemOf(code, backendMode() == BACKEND_SPOOLMAN);
  }
  return code;
}

bool patchArchiveSpool() {
  if (!wifi_ok) { Serial.println("patchArchiveSpool: no WiFi"); return false; }
  if (!sm_found || sm_id == 0) { Serial.println("patchArchiveSpool: no spool"); return false; }
  Serial.printf("PATCH archive: spool ID %d\n", sm_id);
  int code = serverReachNote(backendPatchArchiveSpool(cfg_spoolman_base, sm_id), true);
  logSDf("PATCH archive ID=%d HTTP %d", sm_id, code);
  if (!backendWriteOk(code)) {
    Serial.printf("PATCH archive error: %d\n", code);
    lv_label_set_text(lbl_spoolman_weight, T(STR_ERR_SAVE));
    return false;
  }

  Serial.println("Spool archived!");
  sm_remaining = 0;
  // Gone from the active inventory, so gone from the list a link would show.
  spoolCacheForget("spool archived");

  // Show the archived state straight away. Without this the labels kept the
  // values from before and only caught up when the tag was scanned again.
  // Mirrors what the scan path shows for an archived spool, so both routes
  // end up looking the same.
  char arch_buf[32];
  backendText(T(STR_ARCHIVED), arch_buf, sizeof(arch_buf));
  lv_label_set_text(lbl_spoolman_weight, arch_buf);
  lv_obj_set_style_text_color(lbl_spoolman_weight, lv_color_hex(0x808080), 0);
  lv_label_set_text(lbl_spoolman_pct, "");
  lv_label_set_text(lbl_spoolman_dried_val, "-");
  if (lbl_dried_sym) lv_obj_add_flag(lbl_dried_sym, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(lbl_last_used, "-");
  lv_label_set_text(lbl_detail, "-");
  lv_label_set_text(lbl_filament_name, "-");
  if (lbl_scale_diff)      lv_obj_set_width(lbl_scale_diff, 0);
  if (lbl_spoolman_dried)  lv_label_set_text(lbl_spoolman_dried, "");
  if (lbl_keys)            lv_label_set_text(lbl_keys, "");

  // Out of the active inventory, but still the spool in hand: it stays on the
  // screen so the user can see what happened and undo it. sm_archived is what
  // holds off everything that writes - see app_state.h - and it makes this
  // route end up looking exactly like scanning an archived spool, which is
  // what the block above was already trying to do.
  sm_archived = true;
  updateLinkButton();
  return true;
}

// Empties the field a UID was migrated out of, once it is safely in the
// selected one. Only ever in that order: the reverse can lose the binding
// altogether if the second write fails.
//
// Refused when the source is a list holding more than one UID. Clearing it
// would drop the tag on the other flange, and nobody would notice until that
// tag stopped working. The spool then stays bound through both fields, which
// the fallback search in querySpoolman() covers.
static void clearMigrationSource(int spool_id, uint8_t src, const char* value) {
  const TagFieldSpec& s = tagFieldSpec(src);
  if (s.is_list) {
    const int held = cardUidsCount(value);
    if (held > 1) {
      logSDf("MIGRATE ID=%d kept %s, it still holds %d UIDs", spool_id, s.key, held);
      return;
    }
  }
  int c = backendPatchExtraField(cfg_spoolman_base, spool_id, s.key, "");
  logSDf("MIGRATE ID=%d moved '%s' from %s to %s, cleared %s HTTP %d",
         spool_id, value ? value : "", s.key, tagFieldKeyName(), s.key, c);
}


// Whether a request of the current link or unlink failed to reach the server.
// Cleared when patchSpoolTag() or unlinkCardUid() starts, set by noteCode().
// The screen reads it through tagBindingFailedOnNetwork(), so the UI never
// deals in HTTP codes.
static bool s_net_failed = false;

// Wrapped around every request a link or an unlink sends: passes the code
// through, remembers a connection that failed for the message on the status
// line, and reports it for the popup, see server_reach.h.
static int noteCode(int code) {
  if (serverReachIsNetworkFailure(code)) s_net_failed = true;
  return serverReachNote(code, true);
}

bool tagBindingFailedOnNetwork() { return s_net_failed; }

// Drops every native tag the spool holds, taken from the list the lookup
// captured, and falls back to the one identity in hand when nothing was.
//
// Shared on purpose: there are two ways into an unlink - patchSpoolTag() with
// an empty uuid, and unlinkCardUid() - and they are reached from different
// backends. Fixing this in one of them and not the other is exactly what left
// a spool findable after the screen said it was unlinked.
static void unlinkAllNativeTags(int spool_id, const char* fallback_uid) {
  char list[CARD_UIDS_MAX];
  strncpy(list, sm_tag_values[TAG_FIELD_NATIVE], sizeof(list) - 1);
  list[sizeof(list) - 1] = '\0';

  if (!list[0]) {
    if (!fallback_uid || !fallback_uid[0]) {
      logSDf("UNLINK native ID=%d: nothing captured and no uid in hand", spool_id);
      return;
    }
    int c = noteCode(backendUnlinkTag(cfg_spoolman_base, spool_id, fallback_uid));
    logSDf("UNLINK native ID=%d uuid='%s' (no list captured) HTTP %d",
           spool_id, fallback_uid, c);
    return;
  }

  char* save = nullptr;
  for (char* one = strtok_r(list, ",", &save); one;
       one = strtok_r(nullptr, ",", &save)) {
    int c = noteCode(backendUnlinkTag(cfg_spoolman_base, spool_id, one));
    logSDf("UNLINK native ID=%d uuid='%s' HTTP %d", spool_id, one, c);
  }
}

// ============================================================
//  THE HARDWARE UID, FOR READERS THAT SEE NOTHING ELSE
// ============================================================
// The two lengths a reader ever reports, normalised: a 4 byte uid and a 7 byte
// one. Everything the scale scans is one of them.
#define HW_UID_LEN_4B   8
#define HW_UID_LEN_7B  14

// Only a hardware uid belongs in the Happy Hare field, and this is what keeps
// a tray uuid out of it.
//
// Happy Hare builds a reverse map of uid to spool, and a uid it finds on a
// second spool it MOVES, stripping it from the first. A tray uuid is not a
// tag: both chips of a spool carry it, and every duplicate a Bambu import left
// behind carries it too. Two such spools would take it off each other for as
// long as both are scanned. It is 32 characters and refused here.
static bool hwUidIsHardware(const char* norm) {
  const size_t n = strlen(norm);
  return n == HW_UID_LEN_4B || n == HW_UID_LEN_7B;
}

// Raised when a link had to go into the default field because the selected
// source does not exist on this server, taken once by the screen. A flag
// rather than a popup from here: this module is the service layer, and an
// overlay must never be built out of the callback a link was started from.
static bool s_native_missing = false;

bool patchSpoolTagTakeNativeMissing() {
  const bool was = s_native_missing;
  s_native_missing = false;
  return was;
}

bool syncHwUidField(int spool_id, const char* scanned) {
  // Everything that can say no without touching the network, before anything
  // that cannot. This runs on every lookup that found a spool, so a spool
  // whose uids are already on file has to cost nothing at all.
  if (!g_hw_uid_write || spool_id <= 0)  return false;
  if (backendProfileFixedTags())         return false;   // no Happy Hare reads there
  if (backendMode() != BACKEND_SPOOLMAN) return false;
  if (!wifi_ok)                          return false;
  // Nothing on the reader. There is no uid to report and no spool this could
  // be about.
  if (!scanned || !scanned[0])           return false;

  // The chip, never the tray uuid: tagNativeUid() answers with g_tag.uid_str
  // for a Bambu tag and with `scanned` itself for everything else, so an NTAG
  // and a plain card need no special case here.
  char uid[CARD_UIDS_MAX];
  tagUidNormalize(tagNativeUid(scanned), uid, sizeof(uid));
  if (!hwUidIsHardware(uid)) {
    logSDf("HW uid: '%s' is not a hardware uid, %s not written", uid, RFID_TAG_FIELD);
    return false;
  }

  // The gate that keeps a settled spool free, and it sits ahead of the field
  // probe on purpose - that one reaches the network on its first call for a
  // server. sm_hw_uid_value was filled by captureBindings() out of the very
  // document this lookup parsed, so it cannot be stale.
  if (cardUidsContain(sm_hw_uid_value, uid)) return false;

  // A missing field is created by the write below: the switch is the ask.

  char merged[CARD_UIDS_MAX];
  CardUidsResult r = cardUidsAppend(sm_hw_uid_value, uid, merged, sizeof(merged));
  if (r == CARD_UIDS_FULL) {
    // Refused rather than shortened. The list may hold a uid Happy Hare put
    // there itself, and dropping one takes a spool off a printer.
    logSDf("HW uid ID=%d '%s' REFUSED, %s full ('%s')",
           spool_id, uid, RFID_TAG_FIELD, sm_hw_uid_value);
    return false;
  }
  if (r == CARD_UIDS_ALREADY_PRESENT) return false;

  int c = backendPatchExtraField(cfg_spoolman_base, spool_id, RFID_TAG_FIELD, merged);
  logSDf("HW uid ID=%d %s='%s' (%d) HTTP %d",
         spool_id, RFID_TAG_FIELD, merged, cardUidsCount(merged), c);
  if (c < 200 || c >= 300) return false;

  // Keeps the captured value in step with what was just written, the same way
  // AutoLink::remember() does for the native list and for the same reason: the
  // unlink reads this buffer, and it was read before this entry existed. A
  // spool the user was told is unlinked would otherwise still answer at a gate.
  strncpy(sm_hw_uid_value, merged, CARD_UIDS_MAX - 1);
  sm_hw_uid_value[CARD_UIDS_MAX - 1] = '\0';
  return true;
}

// Takes the tag on the reader back out of the Happy Hare field, or empties it.
//
// Not gated on the switch. It may have been turned off after values were
// written, and an unlink that leaves them behind keeps the spool answering at
// the gate after the screen said it is gone. The captured value is the guard
// instead: a field holding nothing costs no request, which is also what keeps
// an HTTP 400 off a server that never had the field.
static void unlinkHwUidField(int spool_id, const char* scanned, bool all) {
  if (!sm_hw_uid_value[0]) return;

  if (all) {
    // The whole binding means all of it, including the chip on the other
    // flange - which this scale can name only because captureBindings() read
    // the list. Leaving that one behind is exactly the half-unlink the tag
    // fields go out of their way to avoid.
    int c = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, RFID_TAG_FIELD, ""));
    logSDf("UNLINK ID=%d cleared %s ('%s'), HTTP %d",
           spool_id, RFID_TAG_FIELD, sm_hw_uid_value, c);
    if (c >= 200 && c < 300) sm_hw_uid_value[0] = '\0';
    return;
  }

  char uid[CARD_UIDS_MAX];
  tagUidNormalize(tagNativeUid(scanned), uid, sizeof(uid));

  char rest[CARD_UIDS_MAX];
  if (!cardUidsRemove(sm_hw_uid_value, uid, rest, sizeof(rest))) return;

  int c = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, RFID_TAG_FIELD, rest));
  logSDf("UNLINK one ID=%d uid='%s' left %s='%s' HTTP %d",
         spool_id, uid, RFID_TAG_FIELD, rest, c);
  if (c >= 200 && c < 300) {
    strncpy(sm_hw_uid_value, rest, CARD_UIDS_MAX - 1);
    sm_hw_uid_value[CARD_UIDS_MAX - 1] = '\0';
  }
}

bool patchSpoolTag(int spool_id, const char* uuid, const char* const* field_values,
                   bool additional, bool bambu_chip_uid) {
  // No WiFi is the plainest way of not reaching the server.
  s_net_failed = !wifi_ok;
  if (!wifi_ok) return false;
  const bool clearing = (!uuid || !uuid[0]);
  sm_tag_conflict_spool = 0;   // stale from an earlier attempt would mislead
  sm_tag_conflict_filament = 0;

  const TagFieldSpec& spec = tagFieldSelected();

  // A further tag beside the binding, before any of the paths below get to
  // decide anything. An unlink is never "additional" - clearing goes through
  // unlinkCardUid(), which knows about every field at once.
  if (additional && !clearing) {
    if (backendIsFilaMan()) {
      // Its own column, not the one the first tag sits in. Everything below
      // would aim at rfid_uid and take the first chip off the spool.
      const int code = noteCode(backendPatchSpoolTagSlot2(cfg_spoolman_base, spool_id, uuid));
      logSDf("LINK slot2 ID=%d uuid='%s' HTTP %d", spool_id, uuid, code);
      return code >= 200 && code < 300;
    }
    // Everything else has to be a source that holds several by itself. The
    // settings row is hidden where that is not true, so this is a guard
    // against a code path, not against a user - but a silent overwrite of the
    // first tag is exactly the damage worth a line of code.
    if (!spec.is_native && !(spec.is_list && g_card_uids_write)) {
      logSDf("LINK second: %s holds one tag, '%s' not written",
             tagFieldKeyName(), uuid);
      return false;
    }
  }

  // Spoolman's own tag relation, where a spool holds several tags without any
  // of the list handling below. Checked before anything reads field_values,
  // because there is no field to read for this source.
  if (spec.is_native) {
    // What this call is named by: the uid handed in, or the one the spool was
    // found under when it is an unlink and carries none.
    const char* scanned    = clearing ? g_tag.tray_uuid : uuid;
    const char* native_uid = tagNativeUid(scanned);
    // A chip uid has no tray uuid to tell its format by.
    const char* format     = (bambu_chip_uid && !clearing) ? "bambu" : tagFormatName(scanned);

    if (clearing) {
      unlinkAllNativeTags(spool_id, native_uid);
      return true;
    }

    // The chip that is on the reader. Every reader can report this one, from a
    // phone to an ESPHome box to Spoolman's own Add tag dialog, so it is the
    // identity that makes the spool findable outside this firmware.
    int conflict = 0, conflict_filament = 0;
    int code = noteCode(backendLinkTag(cfg_spoolman_base, spool_id, native_uid,
                              format, &conflict,
                              BACKEND_LINK_TIMEOUT_MS, &conflict_filament));
    logSDf("LINK native ID=%d uuid='%s' format=%s HTTP %d%s",
           spool_id, native_uid, format, code,
           code == 409 ? " CONFLICT" : "");

    if (code == 409) {
      // A tag belongs to exactly one spool. Saying which one holds it beats a
      // bare failure - it is the whole reason Spoolman puts the id in the body.
      sm_tag_conflict_spool    = conflict;
      sm_tag_conflict_filament = conflict_filament;
      if (conflict_filament > 0)
        logSDf("LINK native: uuid='%s' belongs to filament %d", native_uid, conflict_filament);
      else
        logSDf("LINK native: uuid='%s' already on spool %d", native_uid, conflict);
      return false;
    }

    // Warn, do not block. What is wrong here is the stored source, not the
    // link. tagFieldEffective() answers "native" on every Spoolman because it
    // is not allowed to reach the network, so a scale that once talked to a
    // v0.27 server keeps that choice when it is pointed back at an older one -
    // and the user cannot see the setting failing. Refusing the link would
    // punish them for that.
    //
    // The binding goes into the default field instead, the one place every
    // Spoolman has. It heals itself: the fallback pass in querySpoolman()
    // finds a spool bound this way, and the migration further down this
    // function moves it into the relation the first time a link runs against a
    // server that has one.
    if (code == BACKEND_NOT_SUPPORTED) {
      // Created by the write when the server does not have it either.
      const TagFieldSpec& fb = tagFieldSpec(TAG_FIELD_TAG);
      char val[CARD_UIDS_MAX];
      tagFieldFormat(fb, scanned, val, sizeof(val));
      const int c = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, fb.key, val));
      logSDf("LINK native: this server has no tag relation, wrote %s='%s' "
             "instead, HTTP %d", fb.key, val, c);
      if (c < 200 || c >= 300) return false;
      s_native_missing = true;   // said once, by the screen
      return true;
    }
    if (code < 200 || code >= 300) return false;

    // A Bambu tag carries a second identity: the tray uuid out of its
    // contents, which both chips of the spool hold. Linked alongside, it finds
    // the spool from either side straight away, instead of only once the other
    // chip has been on the reader too. It is no substitute for the chip uid
    // above - only a reader that can decrypt Bambu contents ever sees it.
    // Skipped for a further tag: the first link already put the tray uuid in,
    // and both chips of the spool carry the same one. Asking again would be a
    // request whose only possible answers are "already yours" and 409.
    if (tagIsBambu(scanned) && !additional) {
      int c2 = backendLinkTag(cfg_spoolman_base, spool_id, scanned, "bambu", nullptr);
      // A 409 here means another spool claims this tray uuid, which is a
      // duplicate in the library rather than something this link did wrong.
      // The chip is linked either way, so it stays a log line.
      logSDf("LINK native ID=%d tray uuid='%s' HTTP %d%s",
             spool_id, scanned, c2, c2 == 409 ? " CONFLICT" : "");
    }

    // Tools that read a field rather than the relation would stop
    // recognising a spool linked only natively, and the user would have to
    // relink it by hand there. OpenSpoolman reads the tray uuid out of
    // extra.tag to know which spool to subtract a print from; other setups
    // poll their printers and read extra.nfc_id. Writing the value costs one
    // PATCH on an action the user asked for.
    //
    // Behind its choice (g_tag_comp), and the field is created on the first
    // write when the server does not have it yet. Skipped for a further tag:
    // the field holds one value, and the first link already put it there.
    char comp_val[40];
    if (!additional && tagCompanionValue(scanned, comp_val, sizeof(comp_val))) {
      const TagFieldSpec& companion = tagFieldSpec((uint8_t)tagCompanionField());
      int c = backendPatchExtraField(cfg_spoolman_base, spool_id,
                                     companion.key, comp_val);
      logSDf("LINK native ID=%d kept uid in companion %s='%s' HTTP %d",
             spool_id, companion.key, comp_val, c);
    }

    // What an extra field held before stays there (Nikolai, 25.09.2026): other
    // tools may read it, and the spool is the same one either way. An unlink
    // still clears every field, see unlinkCardUid(), so nothing keeps a spool
    // findable after the user was told it is gone.
    (void)field_values;
    return true;
  }
  const uint8_t eff = tagFieldEffective();
  const char* selected = (!clearing && field_values) ? field_values[eff] : nullptr;
  const bool  has_value = (selected && selected[0]);

  // Where the binding sits now, if it is not already in the selected field.
  // Moving it over is what keeps the choice meaningful: without it a spool
  // linked before the switch would stay reachable only through the fallback
  // search, and the field the user picked would never fill up.
  //
  // Spoolman only - the other backends have one place each for a tag and
  // nothing to migrate between.
  int src = -1;
  if (!clearing && !has_value && field_values && backendMode() == BACKEND_SPOOLMAN) {
    for (uint8_t i = 0; i < TAG_FIELD_EXTRA_COUNT; i++) {
      if (i == eff) continue;
      if (field_values[i] && field_values[i][0]) { src = (int)i; break; }
    }
  }

  // The list path: append instead of replace. Only a field with a list format
  // can do it, and only with the switch on - see g_card_uids_write.
  const bool use_list = !clearing && spec.is_list && g_card_uids_write &&
                        backendHasExtraField(spec.key);

  if (use_list) {
    // The base is the list the spool already has. A spool bound elsewhere
    // brings that single UID along as the first entry, and a fresh one starts
    // the list off - without that seed nothing would ever write entry one.
    //
    // Only ever seeded from a single valued source. Normalising a comma
    // separated list would fuse its UIDs into one identifier that belongs to
    // no tag at all. There is only one list field today, so src can never be
    // one - but the spec table is meant to grow, and this is not a mistake
    // anything downstream could catch.
    char seeded[TAG_MIGRATE_MAX] = "";
    if (!has_value && src >= 0 && !tagFieldSpec((uint8_t)src).is_list)
      tagFieldFormat(spec, field_values[src], seeded, sizeof(seeded));
    const char* base = has_value ? selected : seeded;

    char merged[CARD_UIDS_MAX];
    CardUidsResult r = cardUidsAppend(base, uuid, merged, sizeof(merged));

    if (r == CARD_UIDS_ALREADY_PRESENT) {
      // Linking a tag the spool already carries is not a failure, it just has
      // nothing to write. Saying so beats a PATCH that changes nothing.
      logSDf("PATCH %s ID=%d uuid='%s' already in list, no write",
             spec.key, spool_id, uuid);
      return true;
    }
    if (r == CARD_UIDS_FULL) {
      // Refusing is the whole point: a shortened list would drop a tag that
      // belongs to the other flange.
      logSDf("PATCH %s ID=%d uuid='%s' REFUSED, list full ('%s')",
             spec.key, spool_id, uuid, base);
      return false;
    }

    int code = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, spec.key, merged));
    Serial.printf("PATCH %s: '%s' HTTP %d\n", spec.key, merged, code);
    logSDf("PATCH %s ID=%d uuid='%s' -> '%s' HTTP %d",
           spec.key, spool_id, uuid, merged, code);
    if (!backendWriteOk(code)) return false;

    if (!has_value && src >= 0) clearMigrationSource(spool_id, (uint8_t)src, field_values[src]);
    return true;
  }

  // Single value. backendPatchSpoolTag() puts it where the active backend
  // keeps its tags - the selected extra field on Spoolman, rfid_uid on
  // FilaMan, the device protocol on BamBuddy - formatted for that field.
  Serial.printf("PATCH tag: '%s'%s\n", uuid ? uuid : "", clearing ? "  (UNLINK)" : "");
  int code = noteCode(backendPatchSpoolTag(cfg_spoolman_base, spool_id, uuid));
  Serial.printf("patchSpoolTag: HTTP %d\n", code);
  // The uuid is part of the log line on purpose. An empty one is a valid
  // unlink and a silent disaster for a link, and the old line could not tell
  // the two apart afterwards.
  logSDf("PATCH tag ID=%d field=%s uuid='%s'%s HTTP %d",
         spool_id, backendMode() == BACKEND_SPOOLMAN ? spec.key
                 : backendIsFilaMan() ? "rfid_uid" : "device protocol",
         uuid ? uuid : "", clearing ? " UNLINK" : "", code);

  // An unlink reports success either way: the caller has already decided the
  // binding is gone, and a failed clear is visible in the log.
  if (clearing) return true;
  if (code < 200 || code >= 300) return false;

  if (src >= 0) clearMigrationSource(spool_id, (uint8_t)src, field_values[src]);
  return true;
}

// Clears the tag field a spool is bound through, but only if it holds
// something.
//
// Writing a field that holds nothing is not harmless. Spoolman rejects an
// extra field it does not know with HTTP 400, so a user whose server never had
// that field would collect an error for a field that was never part of the
// binding. And touching data the scale did not put there is wrong even when it
// happens to work.
static bool clearBoundFieldIfSet(int spool_id, uint8_t field) {
  const char* v = sm_tag_values[field];
  if (!v[0]) return false;
  const TagFieldSpec& s = tagFieldSpec(field);
  int code = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, s.key, ""));
  logSDf("UNLINK ID=%d cleared %s ('%s'), HTTP %d", spool_id, s.key, v, code);
  return true;
}

// "Only this tag": its UID comes out of every tag field that names it, as the
// whole value or as one entry of a list, and nothing else is touched. The
// search finds a spool through any of these fields, so one left behind would
// bring the spool straight back on the next read - the companion field made
// that the normal case, since it holds the very UID the relation does.
//
// Compared by the chip, not by the tray uuid: both chips of a Bambu spool
// carry the same tray uuid, and the chip that stays still needs it. For every
// other tag the two are the same value. The comparison is normalised, so a
// field in colon notation matches the plain hex one just as well.
static void unlinkTagFromFields(int spool_id, const char* uid) {
  const char* tag_id = tagNativeUid(uid);
  bool did = false;
  for (uint8_t i = 0; i < TAG_FIELD_EXTRA_COUNT; i++) {
    const char* v = sm_tag_values[i];
    if (!v[0] || !cardUidsContain(v, tag_id)) continue;
    const TagFieldSpec& s = tagFieldSpec(i);
    if (!s.is_list) {
      did = clearBoundFieldIfSet(spool_id, i) || did;
      continue;
    }
    char rest[CARD_UIDS_MAX];
    if (!cardUidsRemove(v, tag_id, rest, sizeof(rest))) continue;
    int code = noteCode(backendPatchExtraField(cfg_spoolman_base, spool_id, s.key, rest));
    logSDf("UNLINK one ID=%d uuid='%s' left %s='%s' HTTP %d",
           spool_id, tag_id, s.key, rest, code);
    did = true;
  }
  if (!did) logSDf("UNLINK ID=%d uuid='%s' in no tag field", spool_id, tag_id ? tag_id : "");
}

void unlinkCardUid(int spool_id, const char* uid, bool all) {
  s_net_failed = !wifi_ok;
  if (!wifi_ok) return;

  // A natively bound spool keeps its tags in the relation, not in a field.
  // Everything below still runs afterwards, because a spool can carry both
  // while it is being migrated.
  if (backendHasNativeTags()) {
    // By the chip uid for a Bambu tag, because that is what the link was made
    // with. The hw uid field below still goes by `uid`, the tray uuid, which
    // is what it holds; "only this tag" compares the tag fields by the chip
    // as well, see unlinkTagFromFields().
    const char* native_uid = tagNativeUid(uid);
    if (all) {
      // A Bambu spool holds up to three entries, one per chip plus the tray
      // uuid. "Unlink everything" has to mean all of them, or the spool comes
      // straight back on the next placement.
      unlinkAllNativeTags(spool_id, native_uid);
    } else {
      // Just the tag that is physically on the reader. The others stay, which
      // is the whole point of the popup's second answer.
      int c = noteCode(backendUnlinkTag(cfg_spoolman_base, spool_id, native_uid));
      logSDf("UNLINK native ID=%d uuid='%s' HTTP %d", spool_id, native_uid, c);
    }
  }

  // The companion field, whichever way the popup was answered. It is not one
  // of the tag fields below, so the loop over them would never reach it.
  unlinkHwUidField(spool_id, uid, all);

  // The list of MIFARE tags a scale wrote (Creality CFS). The lookup searches
  // every extra field, so a UID left there links the spool again at once.
  spoolNfcUidForget(spool_id, uid, all);

  if (all) {
    // Every field that holds something has to go. Leaving one behind would
    // keep the spool findable after the user was told it is gone, and the
    // fallback search makes that more likely, not less.
    bool did = false;
    for (uint8_t i = 0; i < TAG_FIELD_EXTRA_COUNT; i++)
      if (clearBoundFieldIfSet(spool_id, i)) did = true;
    if (!did) logSDf("UNLINK ID=%d nothing to clear, no field set", spool_id);
    return;
  }

  unlinkTagFromFields(spool_id, uid);
}

void unlinkTagOnReader(int spool_id, bool all) {
  if (backendMode() == BACKEND_SPOOLMAN) {
    // Only Spoolman has more than one place a binding can sit, so only there
    // does the unlink have to look. unlinkCardUid() clears whichever fields
    // hold something and leaves the rest alone - writing a field that is
    // already empty costs a request and, on a server that does not know the
    // field, an HTTP 400.
    //
    // g_tag.tray_uuid is the identifier the spool was found under: app_loop
    // puts the plain UID there for NTAGs and for cards with no Bambu data, so
    // it is the entry to take out of a list.
    unlinkCardUid(spool_id, g_tag.tray_uuid, all);
  } else {
    // FilaMan and BamBuddy keep one tag each in a place of their own, and
    // patchSpoolTag() with an empty uuid is how both of them unlink.
    patchSpoolTag(spool_id, "");
    // FilaMan has more places a binding can hide. The Bambu plugin's fields
    // would otherwise find the spool on the very next scan and the migration
    // would write rfid_uid back, so an unlink that looked done did not hold.
    // Only what this scale itself writes is taken back, see the function.
    // Not after a request that found no server: this one would only wait out
    // the same timeout again.
    if (backendIsFilaMan() && !tagBindingFailedOnNetwork()) {
      char chip[24];
      tagUidNormalize(g_tag.uid_str, chip, sizeof(chip));
      filamanUnlinkBambuFields(backendBaseUrl(), filamanApiKey(), spool_id, chip);
    }
    logSDf("Unlink spool ID=%d", spool_id);
  }
}

void patchInitialWeight(float initial_w) {
  if (!wifi_ok) { Serial.println("patchInitialWeight: kein WiFi"); return; }
  if (!sm_found || sm_id == 0) { Serial.println("patchInitialWeight: keine Spule"); return; }
  // Every caller hands a value read off the pad, or one that follows from a
  // reading: a new spool taken as full, the label raised to what was weighed.
  if (!loadCellMayWrite(-1.0f, "initial weight")) return;
  Serial.printf("PATCH initial_weight: %.1fg\n", initial_w);
  int code = serverReachNote(backendPatchInitialWeight(cfg_spoolman_base, sm_id, initial_w), true);
  if (backendWriteOk(code)) {
    sm_remaining = initial_w;
    sm_total = initial_w;
    // Repainted here like the weight write does: the main screen kept the
    // old grams, percent and bar until the tag was scanned again.
    spoolCacheSetRemaining(sm_id, initial_w);
    showSpoolRemaining();
    Serial.printf("initial_weight OK: %.1fg\n", initial_w);
  } else {
    logSDf("PATCH initial_weight=%.1fg ID=%d HTTP %d", initial_w, sm_id, code);
    // A server that could not be reached already has its popup from
    // serverReachNote(). A refusal (4xx, or -2 for an answer that did not
    // parse) had nothing: the display kept the old weight and nobody said
    // why. Runs from the loop, like every caller of this.
    if (!serverReachIsNetworkFailure(code)) {
      showInfoPopup(STR_AMSD_WRITE_FAIL, STR_INIT_W_FAIL_TEXT, INFO_WARN);
    }
  }
}

void patchSpoolWeight(float spool_w) {
  if (!wifi_ok) { Serial.println("patchSpoolWeight: no WiFi"); return; }
  if (!sm_found || sm_id == 0) { Serial.println("patchSpoolWeight: no spool"); return; }
  Serial.printf("PATCH spool_weight: %.1fg\n", spool_w);
  int code = serverReachNote(backendPatchSpoolWeight(cfg_spoolman_base, sm_id, spool_w), true);
  logSDf("PATCH spool_weight=%.1fg ID=%d HTTP %d", spool_w, sm_id, code);
  if (backendWriteOk(code)) {
    sm_spool_weight = spool_w;
    // The value now comes from this spool, so drop any inherited source.
    // Without this the details screen keeps claiming "(filament)" over a
    // number that was just measured here.
    sm_tare_source = TARE_SPOOL;
    Serial.printf("spool_weight OK: %.1fg\n", spool_w);
  } else {
    Serial.printf("PATCH spool_weight Fehler: %d\n", code);
  }
}

void patchFilamentSpoolWeight(float spool_w) {
  if (!wifi_ok) return;
  if (sm_filament_id == 0) { Serial.println("patchFilamentSpoolWeight: keine filament_id"); return; }
  Serial.printf("PATCH filament spool_weight: ID=%d %.1fg\n", sm_filament_id, spool_w);
  int code = serverReachNote(backendPatchFilamentSpoolWeight(cfg_spoolman_base, sm_filament_id, spool_w), true);
  Serial.printf("patchFilamentSpoolWeight: HTTP %d\n", code);
  logSDf("PATCH filament_spool_weight=%.1fg fil_ID=%d HTTP %d", spool_w, sm_filament_id, code);
  // Every spool of this filament may carry another tare now, and the stamp
  // cannot see that: it proves which spools there are, not what they hold.
  if (code >= 200 && code < 300) {
    spoolCacheForget("filament tare changed");
    // The spool on the pad inherits it unless it carries its own, and the
    // next weighing is computed against sm_spool_weight - so without this it
    // would still use the old tare until the tag is read again.
    if (sm_tare_source != TARE_SPOOL) {
      sm_spool_weight = spool_w;
      sm_tare_source = TARE_FILAMENT;
    }
  }
}

void patchVendorSpoolWeight(float spool_w) {
  if (!wifi_ok) return;
  if (sm_vendor_id == 0) { Serial.println("patchVendorSpoolWeight: keine vendor_id"); return; }
  Serial.printf("PATCH vendor empty_spool_weight: ID=%d %.1fg\n", sm_vendor_id, spool_w);
  int code = serverReachNote(backendPatchVendorEmptySpoolWeight(cfg_spoolman_base, sm_vendor_id, spool_w), true);
  Serial.printf("patchVendorSpoolWeight: HTTP %d\n", code);
  logSDf("PATCH vendor_empty_spool=%.1fg vendor_ID=%d HTTP %d", spool_w, sm_vendor_id, code);
  // As above, only wider: every spool of this brand.
  if (code >= 200 && code < 300) {
    spoolCacheForget("vendor tare changed");
    // As above, one level further down the chain: only where neither the
    // spool nor its filament names a tare of its own.
    if (sm_tare_source == TARE_NONE || sm_tare_source == TARE_VENDOR) {
      sm_spool_weight = spool_w;
      sm_tare_source = TARE_VENDOR;
    }
  }
}

// ============================================================
//  nfc_uid: the tags a scale wrote itself
// ============================================================
// Separators as FilaStation reads them: comma, semicolon, slash, bar,
// newline; colons, dashes and spaces inside a UID are ignored.
#define NFC_UID_FIELD       "nfc_uid"
#define NFC_UID_LIST_BYTES  160

static bool nfcUidSeparator(char c) {
  return c == '\0' || c == ',' || c == ';' || c == '/' || c == '|' || c == '\n';
}

// The field's text without the quotes a text extra field is stored in.
static void nfcUidText(const char* value, char* out, size_t n) {
  out[0] = '\0';
  if (!value) return;
  size_t len = strlen(value);
  if (len >= 2 && value[0] == '"' && value[len - 1] == '"') { value++; len -= 2; }
  if (len >= n) len = n - 1;
  memcpy(out, value, len);
  out[len] = '\0';
}

// The list without `hex`, comma separated, into rest. False when the list
// does not hold it. `hex` empty: every entry is kept.
static bool nfcUidWithout(const char* list, const char* hex, char* rest, size_t n) {
  bool found = false;
  char tok[24];
  size_t t = 0;
  rest[0] = '\0';
  for (const char* p = list; ; p++) {
    const char c = *p;
    if (nfcUidSeparator(c)) {
      tok[t] = '\0';
      if (t && strcmp(tok, hex) == 0) {
        found = true;
      } else if (t) {
        const size_t r = strlen(rest);
        snprintf(rest + r, n - r, "%s%s", r ? ", " : "", tok);
      }
      t = 0;
      if (c == '\0') return found;
    } else if (isxdigit((unsigned char)c) && t < sizeof(tok) - 1) {
      tok[t++] = (char)toupper((unsigned char)c);
    }
  }
}

static void nfcUidHex(const uint8_t uid[4], char out[9]) {
  snprintf(out, 9, "%02X%02X%02X%02X", uid[0], uid[1], uid[2], uid[3]);
}

bool spoolNfcUidListed(const char* value, const uint8_t uid[4]) {
  char list[NFC_UID_LIST_BYTES], rest[NFC_UID_LIST_BYTES], hex[9];
  nfcUidText(value, list, sizeof(list));
  nfcUidHex(uid, hex);
  return nfcUidWithout(list, hex, rest, sizeof(rest));
}

void spoolNfcUidAdd(int spool_id, const char* value, const uint8_t uid[4]) {
  if (backendMode() != BACKEND_SPOOLMAN) return;
  if (spoolNfcUidListed(value, uid)) return;
  char list[NFC_UID_LIST_BYTES], hex[9], next[NFC_UID_LIST_BYTES + 12];
  nfcUidText(value, list, sizeof(list));
  nfcUidHex(uid, hex);
  if (list[0]) snprintf(next, sizeof(next), "%s, %s", list, hex);
  else         snprintf(next, sizeof(next), "%s", hex);
  int code = backendPatchExtraField(backendBaseUrl(), spool_id, NFC_UID_FIELD, next);
  if (code < 200 || code >= 300) {
    // FilaStation creates the field too when a server does not have it yet.
    backendCreateSpoolField(backendBaseUrl(), NFC_UID_FIELD);
    code = backendPatchExtraField(backendBaseUrl(), spool_id, NFC_UID_FIELD, next);
  }
  logSDf("Tag write: %s %s nfc_uid of spool %d (HTTP %d)", hex,
         (code >= 200 && code < 300) ? "added to" : "could not be added to", spool_id, code);
}

// An unlink has to: the lookup also searches every extra field, so a UID left
// in nfc_uid brought spool 9 straight back on 14.10.2026 ("Auto-link") a
// second after "Alle lösen".
// Only with Creality tags on: it costs every unlink a GET of the spool, and
// with the switch off an unlink must cost what it did before.
void spoolNfcUidForget(int spool_id, const char* uid, bool all) {
  if (!g_creality_tags || backendMode() != BACKEND_SPOOLMAN || spool_id <= 0) return;
  JsonDocument doc;
  if (backendGetSpoolJson(backendBaseUrl(), spool_id, doc) != 200 || doc.isNull()) return;
  char list[NFC_UID_LIST_BYTES];
  nfcUidText(doc["extra"][NFC_UID_FIELD] | (const char*)nullptr, list, sizeof(list));
  if (!list[0]) return;

  // The UID as the list holds it: hex digits only, upper case.
  char hex[24];
  size_t h = 0;
  for (const char* p = uid ? uid : ""; *p && h < sizeof(hex) - 1; p++)
    if (isxdigit((unsigned char)*p)) hex[h++] = (char)toupper((unsigned char)*p);
  hex[h] = '\0';

  char rest[NFC_UID_LIST_BYTES] = "";
  if (!all && (!h || !nfcUidWithout(list, hex, rest, sizeof(rest)))) return;
  const int code = backendPatchExtraField(backendBaseUrl(), spool_id, NFC_UID_FIELD, all ? "" : rest);
  logSDf("UNLINK ID=%d nfc_uid '%s' -> '%s' HTTP %d", spool_id, list, all ? "" : rest, code);
}
