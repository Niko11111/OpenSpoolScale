#include "ui/spool_flow_internal.h"
#include "spool_flow.h"
#include "ui_common.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include <cmath>
#include <cstring>

#include "app_config.h"
#include "app/backend_switch.h"
#include "bambu/bambu_tag.h"
#include "bambu/material_match.h"
#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/backend.h"
#include "services/backend_api.h"
#include "services/backend_job.h"
#include "services/breadcrumb.h"
#include "services/list_limits.h"
#include "services/load_cell.h"
#include "services/server_reach.h"
#include "services/spool_start.h"
#include "services/spool_cache.h"
#include "services/spoolman_actions.h"
#include "services/tag_field.h"
#include "ui/info_popup.h"
#include "ui/link_wait_card.h"
#include "ui/list_row.h"
#include "ui/loading_overlay.h"
#include "ui/main_screen_helpers.h"
#include "ui/navigation.h"
#include "ui/price_pad.h"
#include "ui/spoolman_lookup.h"
#include "services/spool_tare.h"
#include "ui/theme.h"
#include "ui/db_pick_screen.h"
#include "ui/entry_tile.h"
#include "ui/tag_create_popup.h"
#include "ui/copy_tagless.h"
#include "ui/new_spool_done_popup.h"
#include "app/id_spool.h"

// From ui/spool_flow.cpp, see the same line in spoolman_lookup.cpp: what counts
// as bound, for the spool cache a download here fills.
bool spoolHasAnyTag(JsonObjectConst spool);

// ============================================================
//  THE COPY FLOW
//
//  Moved out of spool_flow.cpp word for word (v0.8.0-beta.47). What it shares
//  with the link flow is declared in spool_flow_internal.h. New in the same
//  step: the list of a Bambu copy loads on the backend worker behind the
//  waiting card, like the link list, instead of holding the loop.
// ============================================================

namespace {

// The inventory out of the cache goes into PSRAM like every list of it.
struct SpiRamAllocator : ArduinoJson::Allocator {
  void* allocate(size_t size) override {
    void* ptr = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    if (!ptr) ptr = malloc(size);
    return ptr;
  }
  void deallocate(void* pointer) override { heap_caps_free(pointer); }
  void* reallocate(void* ptr, size_t new_size) override {
    void* p = heap_caps_realloc(ptr, new_size, MALLOC_CAP_SPIRAM);
    if (!p) p = realloc(ptr, new_size);
    return p;
  }
};

}

lv_obj_t *scr_copy_entry   = nullptr;  // entry screen (ID / active / archived)
lv_obj_t *scr_copy_list    = nullptr;  // spool list
bool copy_flow_archived = false;        // true = showing archived spools


static bool  copy_fetch_pending      = false;   // copy entry: active or archived spools
static bool  copy_fetch_archived     = false;
static bool  copy_create_pending     = false;   // copy confirm OK
static int   copy_create_sid = 0, copy_create_fid = 0;
static float copy_create_ini = 0.0f, copy_create_spw = 0.0f, copy_create_price = 0.0f;
static int   copy_row_refresh_pending = -1;
// Spools that matched the copy filter, all of them: link_spool_count holds
// only the spool_list_limit loaded, so the "x of y" hint needs this one.
static int   copy_match_count = 0;
static bool  copy_reload_pending      = false;  // "Reload" under the copy list
// The list on screen is the one the cache holds, so it gets the strip.
static bool  s_cf_list_cached         = false;

   // a cached row was tapped: index into link_spools

// ============================================================
//  COPY SPOOL FLOW
//  Creates a new Spoolman spool based on an existing spool template
//  (active or archived). Uses 3 API calls: fetch list, POST spool, PATCH tag.
//  Limit: spool_list_limit rows shown, from NVS "list_limit".
// ============================================================

void closeCopyEntryPopup() {
  releaseScreen(&scr_copy_entry);
}

void closeCopyListPopup() {
  releaseScreen(&scr_copy_list);
}


// Without a tag (ui/copy_tagless.h) there is nothing to link: the new spool
// is shown by its id and a card says its number. Returns false like a link
// that did not happen, so the callers leave the status line to the id spool.
static void finishTagless(int new_spool_id) {
  logSDf("finishCopyFlow: spool=%d without a tag", new_spool_id);
  linkPickerClose();
  // Before the card: showMainScreen() hides every overlay.
  showMainScreen();
  idSpoolAdopt(new_spool_id);
  showNewSpoolDone(new_spool_id, idSpoolActive() && sm_id == new_spool_id);
}

bool finishCopyFlow(int new_spool_id, const char* tray_uuid_override) {
  if (copyTaglessTake()) {
    finishTagless(new_spool_id);
    return false;
  }
  // Bambu tags: use tray_uuid (long UUID from NFC block 9) - same logic as doLinkPatch
  // NTAG: use link_tag_uid (short UID used as Spoolman key)
  //
  // The override exists because g_tag is not permanent: the no-tag timer in
  // app_loop.cpp clears it 60 s after the tag was last seen. A caller that
  // took its own copy earlier hands it in here rather than reading a field
  // that may have been wiped while a popup was waiting for an answer. That
  // holds for a short UID as much as for a tray uuid: link_tag_uid is cleared
  // when a weak tag stops answering, and a spool created from the tag would
  // then be left without one.
  const bool given = tray_uuid_override && tray_uuid_override[0];
  const char* tray = given ? tray_uuid_override : g_tag.tray_uuid;
  bool is_bambu_tag = (strlen(tray) == 32);
  const char* tag_to_write = (is_bambu_tag || given) ? tray : link_tag_uid;
  logSDf("finishCopyFlow: spool=%d bambu=%d tag=%s", new_spool_id, (int)is_bambu_tag, tag_to_write);
  // Through the link itself, not beside it: the write with its conflict and
  // network answers, the uid index, the screen, and the questions a link
  // asks afterwards - writing the tag, the second tag. A copy wrote the tag
  // on its own and asked none of them, on all three backends.
  const bool linked = doLinkPatchUid(new_spool_id, is_bambu_tag, tag_to_write);
  // The picker's screens, when the template came through it.
  linkPickerClose();
  showMainScreen();  // navigate to main after copy flow completes
  return linked;
}

// Creates the new spool from the template, then attaches the tag.
void doCopySpoolCreate(int template_spool_id, int template_filament_id,
                       float template_initial, float template_spool_w, float price) {
  if (!wifi_ok) return;
  // The copy starts with what lies on the pad, like a new spool from a tag:
  // out of the load cell's range nothing is created (services/load_cell.h).
  if (!loadCellMayWrite(scale_weight_g, "copied spool")) return;
  // The template's empty spool is one someone stored, at whichever level
  // spoolTare() found it: the reading is weighed against it, and a full copy
  // files what it weighs as its full weight (spool_start.h).
  const SpoolStart start = spoolStartValues(scale_weight_g, (int)lroundf(template_spool_w),
                                            template_spool_w > 0.0f ? TARE_Q_KNOWN : TARE_Q_NONE,
                                            (int)lroundf(template_initial));
  logSDf("Copy: start %s gross=%.0f tare=%.0f label=%.0f -> initial=%d remaining=%.0f",
         spoolStartVerdictName(start.verdict), scale_weight_g, template_spool_w, template_initial,
         start.initial_g, start.remaining_g);

  int new_id = 0;
  int code = serverReachNote(backendCreateSpool(cfg_spoolman_base, template_spool_id, template_filament_id,
    (float)start.initial_g, template_spool_w, start.remaining_g, &new_id, 8000), true);
  if ((code == 200 || code == 201) && new_id > 0) {
    Serial.printf("Copy spool created: new ID=%d\n", new_id);
    logSDf("Copy spool created: tmpl_spool=%d fid=%d new_spool_id=%d",
           template_spool_id, template_filament_id, new_id);
    // A spool the kept list does not have, and a row for it cannot be made up
    // from here. The stamp would catch it; BamBuddy has none.
    spoolCacheForget("spool created by copy");
    // Before the link, which leaves for the main screen. A price that did not
    // arrive costs the spool nothing, it only has to be said.
    bool price_lost = false;
    if (price > 0.0f) {
      const int pc = backendPatchSpoolPrice(new_id, price, (float)start.initial_g);
      price_lost = !backendWriteOk(pc);
      if (price_lost) logSDf("Copy: price %.2f for spool %d -> HTTP %d", price, new_id, pc);
    }
    // The spool exists either way; a tag that could not be bound has said so
    // on the status line, and that must stay readable.
    if (finishCopyFlow(new_id)) {
      if (price_lost) statusMessageShow(T(STR_TAGNEW_PRICE_LOST), UI_COL_WARN);
      else            statusMessageShow(T(STR_COPY_OK), UI_COL_GOOD);
    } else if (price_lost) {
      newSpoolDonePriceLost();
    }
    return;
  }
  Serial.printf("Copy spool POST failed: HTTP %d\n", code);
  // Nothing was created: the picker's hidden screens and its copy mode go.
  linkPickerClose();
  lv_label_set_text(lbl_status, T(STR_COPY_FAIL));
  lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_COL_BAD_TEXT), 0);
}


// Everything after the list is in: the filter, the rows in PSRAM. Fetch
// spools for copy list (active or archived, material-filtered). Max
// spool_list_limit entries shown.
static bool copyListBuild(JsonDocument& doc, bool archived, const char* material_filter,
                          bool is_bambu_tag, bool from_cache) {
  JsonArray arr = doc.as<JsonArray>();
  // Count matching entries first (for allocation)
  int count = 0;
  for (JsonObject spool : arr) {
    bool is_archived = spool["archived"] | false;
    if (is_archived != archived) continue;
    // Bambu tag: only show Bambu Lab spools
    if (is_bambu_tag) {
      const char* vname = spool["filament"]["vendor"]["name"] | "";
      if (strncasecmp(vname, "Bambu", 5) != 0) continue;
    }
    const char* mat = spool["filament"]["material"] | "";
    if (material_filter && strlen(material_filter) > 0) {
      if (isSupportMaterial(material_filter)) {
        if (!isSupportSpoolmanMat(mat)) continue;
        // No color filter for support filaments
      } else {
        int flen = strlen(material_filter) < 3 ? (int)strlen(material_filter) : 3;
        if (strncasecmp(mat, material_filter, flen) != 0) continue;
        if (isSupportSpoolmanMat(mat)) continue;
        char subkw[16];
        if (extractBambuSubtype(material_filter, subkw, sizeof(subkw))) {
          const char* fname = spool["filament"]["name"] | "";
          const char* fname_sub = spool["filament"]["material_subgroup"] | "";
          if (!bambuSubtypeMatches(mat, subkw) && !bambuSubtypeMatches(fname, subkw) &&
              !bambuSubtypeMatches(fname_sub, subkw)) continue;
        }
        // No colour of its own (multi-colour) is no reason to drop a
        // spool, see linkFilterVerdict() in spool_flow.cpp.
        if (g_tag.color_hex[0] == '#') {
          const char* col = spool["filament"]["color_hex"] | "";
          if (col[0] == '#') col++;
          if (col[0]) {
            char col_buf[8]; snprintf(col_buf, sizeof(col_buf), "#%s", col);
            if (colorDistance(g_tag.color_hex, col_buf) > 120) continue;
          }
        }
      }
    }
    count++;
  }
  copy_match_count = count;

  { char buf[48];
    snprintf(buf, sizeof(buf), T(STR_LOADING_FILTER), count);
    loadingOverlaySetText(buf); }

  bool limit_hit = (count > spool_list_limit);
  int alloc_count = limit_hit ? spool_list_limit : count;

  link_spools = (UnlinkedSpool*)heap_caps_malloc(alloc_count * sizeof(UnlinkedSpool), MALLOC_CAP_SPIRAM);
  if (!link_spools) link_spools = (UnlinkedSpool*)malloc(alloc_count * sizeof(UnlinkedSpool));
  if (!link_spools) { link_spool_count = 0; loadingOverlayHide(); return true; }
  link_spools_capacity = alloc_count;

  int idx = 0;
  for (JsonObject spool : arr) {
    if (idx >= alloc_count) break;
    bool is_archived = spool["archived"] | false;
    if (is_archived != archived) continue;
    // Bambu tag: only show Bambu Lab spools
    if (is_bambu_tag) {
      const char* vname = spool["filament"]["vendor"]["name"] | "";
      if (strncasecmp(vname, "Bambu", 5) != 0) continue;
    }
    const char* mat = spool["filament"]["material"] | "";
    if (material_filter && strlen(material_filter) > 0) {
      if (isSupportMaterial(material_filter)) {
        if (!isSupportSpoolmanMat(mat)) continue;
        // No color filter for support filaments
      } else {
        int flen = strlen(material_filter) < 3 ? (int)strlen(material_filter) : 3;
        if (strncasecmp(mat, material_filter, flen) != 0) continue;
        if (isSupportSpoolmanMat(mat)) continue;
        char subkw[16];
        if (extractBambuSubtype(material_filter, subkw, sizeof(subkw))) {
          const char* fname2 = spool["filament"]["name"] | "";
          const char* fname2_sub = spool["filament"]["material_subgroup"] | "";
          if (!bambuSubtypeMatches(mat, subkw) && !bambuSubtypeMatches(fname2, subkw) &&
              !bambuSubtypeMatches(fname2_sub, subkw)) continue;
        }
        if (g_tag.color_hex[0] == '#') {
          const char* col2 = spool["filament"]["color_hex"] | "";
          if (col2[0] == '#') col2++;
          if (col2[0]) {
            char col_buf2[8]; snprintf(col_buf2, sizeof(col_buf2), "#%s", col2);
            if (colorDistance(g_tag.color_hex, col_buf2) > 120) continue;
          }
        }
      }
    }
    UnlinkedSpool& s = link_spools[idx];
    s.id = spool["id"] | 0;
    // Out of the cache the template is read fresh when its row is tapped,
    // see copyRowRefresh(): a new spool is never built on the cache.
    s.from_cache = from_cache;
    s.article_hit = false;   // the copy list is not ranked by article (yet)
    // Not a tag here, and deliberately emptied rather than left alone:
    // link_spools[] lives in PSRAM and is not zeroed, and the shared list
    // builders skip every row that is already bound, see linkSpoolBound().
    for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++) s.tag_values[f][0] = '\0';
    strncpy(s.name,     spool["filament"]["name"]           | "", sizeof(s.name)-1);
    s.name[sizeof(s.name)-1] = '\0';
    strncpy(s.vendor,   spool["filament"]["vendor"]["name"] | "", sizeof(s.vendor)-1);
    s.vendor[sizeof(s.vendor)-1] = '\0';
    strncpy(s.material, mat,                                      sizeof(s.material)-1);
    s.material[sizeof(s.material)-1] = '\0';
    const char* col = spool["filament"]["color_hex"] | "333333";
    if (col[0] == '#') col++;
    snprintf(s.color_hex, sizeof(s.color_hex), "#%s", col);
    s.total     = spool["filament"]["weight"]  | 1000.0f;
    s.remaining = spool["remaining_weight"]    | 0.0f;
    float spw = spoolTare(spool);
    s.filament_id  = spool["filament"]["id"] | 0;
    s.spool_weight = spw;
    idx++;
  }
  link_spool_count = idx;
  loadingOverlayHide();

  if (limit_hit) {
    Serial.printf("fetchSpoolsForCopy: limit hit (%d), showing %d\n", count, spool_list_limit);
  }
  if (link_spool_count > 0) logSDf("[verbose] fetchSpoolsForCopy[0]: spool_id=%d fid=%d spw=%.0f",
    link_spools[0].id, link_spools[0].filament_id, link_spools[0].spool_weight);
  Serial.printf("fetchSpoolsForCopy: %d spools loaded (archived=%d mat=%s)\n",
    link_spool_count, (int)archived, material_filter ? material_filter : "");
  return true;
}

// The copy confirmation for the row at idx, raised as a flag: the list row
// callback that asks for it must not build new LVGL objects.
static void copyConfirmFromRow(int idx) {
  UnlinkedSpool &sel = link_spools[idx];
  int fid = sel.filament_id;
  float spw = sel.spool_weight;
  char tmpl_name[80];
  char joined[64];
  joinMaterialName(sel.material, sel.name, joined, sizeof(joined));
  snprintf(tmpl_name, sizeof(tmpl_name), "%s (%s)", joined, sel.vendor);
  logSDf("BTN: CopyList row -> spool id=%d fid=%d", sel.id, fid);
  // Flag pattern: do not build new LVGL objects inside a list row callback
  copy_confirm_pending = true;
  copy_confirm_fid = fid;
  copy_confirm_spool_id = sel.id;
  copy_confirm_remaining = sel.remaining;
  copy_confirm_initial = sel.total;
  copy_confirm_spool_w = spw;
  strncpy(copy_confirm_name, tmpl_name, sizeof(copy_confirm_name)-1);
  copy_confirm_name[sizeof(copy_confirm_name)-1] = '\0';
  copyLookFromRow(copy_confirm_look, sel);
}

// Spool list for copy flow - identical layout to FilteredSpoolList
void showCopySpoolList() {
  crumbSet("copy list build");
  logSDf("SHOW: CopySpoolList archived=%d count=%d", (int)copy_flow_archived, link_spool_count);
  closeCopyListPopup();

  scr_copy_list = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_copy_list, 480, 320);
  lv_obj_set_pos(scr_copy_list, 0, 0);
  lv_obj_set_style_bg_color(scr_copy_list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(scr_copy_list, 0, 0);
  lv_obj_set_style_pad_all(scr_copy_list, 0, 0);
  lv_obj_set_style_radius(scr_copy_list, 0, 0);
  lv_obj_clear_flag(scr_copy_list, LV_OBJ_FLAG_SCROLLABLE);

  // Header: 52px, Back left, Cancel/X right, title center
  char title_buf[48];
  char title_str[32]; copyT(title_str, sizeof(title_str), STR_COPY_TITLE);
  snprintf(title_buf, sizeof(title_buf), "%s - %d", title_str, link_spool_count);

  lv_obj_t *hdr = lv_obj_create(scr_copy_list);
  lv_obj_set_size(hdr, 480, 52);
  lv_obj_set_pos(hdr, 0, 0);
  lv_obj_set_style_bg_color(hdr, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(hdr, 0, 0);
  lv_obj_set_style_pad_all(hdr, 0, 0);
  lv_obj_set_style_radius(hdr, 0, 0);
  lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl_title = lv_label_create(hdr);
  lv_label_set_text(lbl_title, title_buf);
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, 0);

  lv_obj_t *btn_hdr_back = lv_btn_create(hdr);
  lv_obj_set_size(btn_hdr_back, 44, 44);
  lv_obj_set_pos(btn_hdr_back, 4, 4);
  lv_obj_set_style_bg_color(btn_hdr_back, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_hdr_back, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_hdr_back, 8, 0);
  lv_obj_set_style_shadow_width(btn_hdr_back, 0, 0);
  lv_obj_set_style_border_width(btn_hdr_back, 0, 0);
  lv_obj_add_event_cb(btn_hdr_back, [](lv_event_t *e) {
    logSD("BTN: CopyList -> Back");
    closeCopyListPopup();
    if (scr_copy_entry) lv_obj_clear_flag(scr_copy_entry, LV_OBJ_FLAG_HIDDEN);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_hdr_back);
    lv_label_set_text(l, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0);
    lv_obj_center(l); }

  lv_obj_t *btn_hdr_cancel = lv_btn_create(hdr);
  lv_obj_set_size(btn_hdr_cancel, 44, 44);
  lv_obj_align(btn_hdr_cancel, LV_ALIGN_RIGHT_MID, -4, 0);
  lv_obj_set_style_radius(btn_hdr_cancel, 8, 0);
  lv_obj_add_event_cb(btn_hdr_cancel, [](lv_event_t *e) {
    logSD("BTN: CopyList -> Cancel");
    closeCopyListPopup();
    closeCopyEntryPopup();
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_hdr_cancel);
    lv_label_set_text(l, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0);
    lv_obj_center(l); }
  uiBtnRole(btn_hdr_cancel, BTN_CLOSE);

  // Separator
  lv_obj_t *div = lv_obj_create(scr_copy_list);
  lv_obj_set_size(div, 480, 1); lv_obj_set_pos(div, 0, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  // The link list's strip: when the list was loaded, and Reload. Also under an
  // empty list, which is where a template made in the backend a moment ago is
  // most likely missing.
  if (s_cf_list_cached) {
    listReloadStrip(scr_copy_list,
                    copy_flow_archived ? spoolCacheArchiveFilledAt() : spoolCacheFilledAt(),
                    copy_flow_archived ? spoolCacheArchiveAgeMs()    : spoolCacheAgeMs(),
                    [](lv_event_t *e) {
                      logSD("BTN: CopyList -> Reload");
                      copy_reload_pending = true;
                    });
  }

  if (link_spool_count == 0) {
    lv_obj_t *lbl_empty = lv_label_create(scr_copy_list);
    char empty_buf[48]; copyT(empty_buf, sizeof(empty_buf), STR_COPY_NO_SPOOLS);
    lv_label_set_text(lbl_empty, empty_buf);
    lv_obj_set_style_text_color(lbl_empty, lv_color_hex(UI_COL_CAPTION), 0);
    lv_obj_set_style_text_font(lbl_empty, &lv_font_montserrat_ext_16, 0);
    lv_obj_align(lbl_empty, LV_ALIGN_CENTER, 0, 0);
    return;
  }

  lv_obj_t *list = lv_obj_create(scr_copy_list);
  lv_obj_set_size(list, 460, s_cf_list_cached ? LINK_LIST_H - LINK_STRIP_H : LINK_LIST_H);
  lv_obj_set_pos(list, 10, 56);
  lv_obj_set_style_bg_color(list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  logLvMem("copylist/pre", 0);

  int copy_display_count = (link_spool_count > spool_list_limit) ? spool_list_limit : link_spool_count;
  if (link_spool_count > spool_list_limit) {
    logSDf("CopySpoolList: limit %d applied, showing %d of %d", spool_list_limit, copy_display_count, link_spool_count);
  }
  LvListRows rows;
  lvListRowsBegin(&rows, "CopySpoolList");
  for (int i = 0; i < copy_display_count; i++) {
    UnlinkedSpool &s = link_spools[i];
    // Past the internal reserve the row is built in PSRAM, see
    // lvListRowFits(); it stops only when PSRAM runs short.
    if (!lvListRowFits(&rows, i)) break;
    lv_obj_t *row = listRowCreate(list, LR_FRAME_SPOOL, 452, 56);
    if (!row) {
      logSDf("CopySpoolList: no room for a row, list cut at %d", i);
      rows.cut_at = i;
      break;
    }

    char id_buf[10]; snprintf(id_buf, sizeof(id_buf), "%d", s.id);
    lv_obj_t *lbl_id = listRowLabel(row, LR_TEXT_ID, id_buf);
    lv_obj_align(lbl_id, LV_ALIGN_TOP_LEFT, 6, 5);

    char full_name[64];
    if (s.material[0]) {
      joinMaterialName(s.material, s.name, full_name, sizeof(full_name));
    } else {
      strncpy(full_name, s.name, sizeof(full_name)-1);
    }
    full_name[sizeof(full_name)-1] = '\0';
    lv_obj_t *lbl_name = listRowLabel(row, LR_TEXT_NAME, full_name);
    lv_obj_align(lbl_name, LV_ALIGN_TOP_LEFT, 50, 5);
    labelDotLine(lbl_name, 396);

    lv_obj_t *swatch = listRowSwatch(row, s.color_hex);
    lv_obj_align(swatch, LV_ALIGN_BOTTOM_LEFT, 6, -6);

    char rest_buf[24];
    if (s.remaining <= 0 && s.total > 0) snprintf(rest_buf, sizeof(rest_buf), T(STR_NEW_SPOOL_WEIGHT_FMT), s.total);
    else snprintf(rest_buf, sizeof(rest_buf), "%.0f g", s.remaining);
    lv_obj_t *lbl_rest = listRowLabel(row, LR_TEXT_WEIGHT, rest_buf);
    lv_obj_align(lbl_rest, LV_ALIGN_BOTTOM_LEFT, 26, -5);

    lv_obj_add_event_cb(row, [](lv_event_t *e) {
      lv_obj_t *btn = lv_event_get_target(e);
      lv_obj_t *par = lv_obj_get_parent(btn);
      int idx = 0;
      uint32_t child_cnt = lv_obj_get_child_cnt(par);
      for (uint32_t c = 0; c < child_cnt; c++) {
        if (lv_obj_get_child(par, c) == btn) { idx = (int)c; break; }
      }
      if (idx >= link_spool_count) return;
      // A row out of the cache is read from the server first, and that is a
      // request: parked for the loop, which opens the question afterwards.
      if (link_spools[idx].from_cache) { copy_row_refresh_pending = idx; return; }
      copyConfirmFromRow(idx);
    }, LV_EVENT_CLICKED, NULL);
  }
  logLvMem("copylist/post", copy_display_count);
  const int shown = rows.cut_at >= 0 ? rows.cut_at : copy_display_count;
  if (shown < copy_match_count) {
    char hint[96];
    snprintf(hint, sizeof(hint), T(STR_LIST_SHOWN_OF), shown, copy_match_count);
    addListMoreInfoText(list, hint);
  }
}

// The entry popup's tiles: the active spools, the archived ones and, where
// the tag or the backend allows it, a new spool, all alike; under them the
// Spoolman ID and Cancel. Without a way to a new spool the two lists share
// the row.
static void copyEntryTiles(bool offer_from_tag, bool offer_from_db) {
  const int n = (offer_from_tag || offer_from_db) ? 3 : 2;
  entryTile(scr_copy_entry, entryTileRect(0, n), LV_SYMBOL_LIST, T(STR_COPY_ACTIVE_BTN),
            [](lv_event_t *e) {
    logSD("BTN: CopyEntry -> Active spools");
    copy_fetch_archived = false;
    copy_fetch_pending  = true;
  });
  entryTile(scr_copy_entry, entryTileRect(1, n), LV_SYMBOL_DIRECTORY, T(STR_COPY_ARCHIVED_BTN),
            [](lv_event_t *e) {
    logSD("BTN: CopyEntry -> Archived spools");
    copy_fetch_archived = true;
    copy_fetch_pending  = true;
  });
  if (offer_from_tag)
    entryTile(scr_copy_entry, entryTileRect(2, n), LV_SYMBOL_PLUS, T(STR_NEWTAG_BTN), tagCreateEntryTap);
  if (offer_from_db)
    entryTile(scr_copy_entry, entryTileRect(2, n), LV_SYMBOL_PLUS, T(STR_DBPICK_BTN), dbPickEntryTap);

  // The ID works for active and archived spools alike, the way for a
  // library too long to scroll.
  char id_text[40];
  backendText(T(STR_COPY_ID_BTN), id_text, sizeof(id_text));
  entryBottomRow(scr_copy_entry, id_text, [](lv_event_t *e) {
    link_id_input[0] = '\0';
    showIdInputPopup(strlen(g_tag.tray_uuid) == 32, true);
  }, [](lv_event_t *e) {
    copyTaglessEnd("cancelled");
    closeCopyEntryPopup();
  });
}

// Entry popup: choose ID / Active spools / Archived spools
void showCopyEntryPopup() {
  logSD("SHOW: CopyEntryPopup");
  linkPickerReset();  // clear so NTAG always goes via vendor/material picker
  closeCopyEntryPopup();

  scr_copy_entry = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_copy_entry, 480, 320);
  lv_obj_set_pos(scr_copy_entry, 0, 0);
  lv_obj_set_style_bg_color(scr_copy_entry, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(scr_copy_entry, 0, 0);
  lv_obj_set_style_pad_all(scr_copy_entry, 0, 0);
  lv_obj_set_style_radius(scr_copy_entry, 0, 0);
  lv_obj_clear_flag(scr_copy_entry, LV_OBJ_FLAG_SCROLLABLE);

  // Title: named like the button that opens it, since it also offers new spools
  lv_obj_t *lbl_title = lv_label_create(scr_copy_entry);
  lv_label_set_text(lbl_title, T(STR_BTN_COPY_SPOOL));
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_18, 0);
  lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 22);

  // The same as Cancel below.
  flowCloseButton(scr_copy_entry, [](lv_event_t *e) {
    logSD("BTN: CopyEntry -> X");
    copyTaglessEnd("closed");
    closeCopyEntryPopup();
  });

  // Separator
  lv_obj_t *div = lv_obj_create(scr_copy_entry);
  lv_obj_set_size(div, 472, 1); lv_obj_set_pos(div, 4, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  // Context: material info if available
  lv_obj_t *lbl_ctx = lv_label_create(scr_copy_entry);
  char ctx_buf[80];   // the tagless line in French needs more than the 56 it had
  if (copyTaglessActive()) {
    copyT(ctx_buf, sizeof(ctx_buf), STR_COPY_CTX_TAGLESS);
  } else if (strlen(g_tag.material) > 0) {
    char fmt_c[48]; backendText(T(STR_LINK_CTX_NOT_IN_SM), fmt_c, sizeof(fmt_c));
    snprintf(ctx_buf, sizeof(ctx_buf), fmt_c, g_tag.material);
  } else if (strlen(link_tag_uid) > 0) {
    snprintf(ctx_buf, sizeof(ctx_buf), "UID: %s", link_tag_uid);
  } else {
    snprintf(ctx_buf, sizeof(ctx_buf), "UID: %s", g_tag.uid_str);
  }
  lv_label_set_text(lbl_ctx, ctx_buf);
  lv_obj_set_style_text_color(lbl_ctx, lv_color_hex(UI_COL_CAPTION), 0);
  lv_obj_set_style_text_font(lbl_ctx, &lv_font_montserrat_ext_14, 0);
  lv_obj_set_style_text_align(lbl_ctx, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_ctx, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_ctx, 450);
  lv_obj_align(lbl_ctx, LV_ALIGN_TOP_MID, 0, 60);

  // A tag one of the input files recognises (tag_create.cpp) can become a
  // spool by itself; a blank NTAG through the filament database. Never both.
  const bool offer_from_tag = tagCreateOffered();
  const bool offer_from_db  = !offer_from_tag && dbPickOffered();
  copyEntryTiles(offer_from_tag, offer_from_db);
}

// ============================================================
//  THE LIST OF A BAMBU COPY ON THE BACKEND WORKER
//
//  The whole inventory with the archive and without a field filter, the
//  largest answer of all: about 450 kB and 4 s on a 256 spool FilaMan
//  library, all of it with the loop standing still. Now it comes in on the
//  worker behind the link list's waiting card. Cancel ends the wait; the list
//  is dropped when it arrives, there is no cache for it.
// ============================================================
// The copy list always had ten seconds.
#define COPY_FETCH_TIMEOUT_MS  10000

enum CopyFetchState : uint8_t { CF_IDLE, CF_WAIT_SLOT, CF_LOADING };
static CopyFetchState s_cf_state     = CF_IDLE;
static bool           s_cf_cancelled = false;
static bool           s_cf_archived  = false;
// The stamp taken in front of the download, for the caches it fills.
static bool           s_cf_have_stamp = false;
static InventoryStamp s_cf_stamp      = { -1, 0 };
static char           s_cf_material[24] = "";

// After a reload that ended without a list: the entry it started from is
// hidden under the list that is gone, and would leave an empty screen.
static void copyEntryShowIfAlone() {
  if (!scr_copy_list && scr_copy_entry) lv_obj_clear_flag(scr_copy_entry, LV_OBJ_FLAG_HIDDEN);
}

static void copyFetchTryStart() {
  if (s_cf_state != CF_WAIT_SLOT) return;
  if (backendListBusy() || backendJobState() != BJS_IDLE) return;
  if (!backendJobStartList(true, nullptr, COPY_FETCH_TIMEOUT_MS, 1, 0)) return;
  s_cf_state = CF_LOADING;
}

static void copyFetchStart(bool archived, const char* material_filter) {
  if (s_cf_state != CF_IDLE) return;   // the card is up, it swallows the second tap
  // Free previous list
  linkSpoolsFree();
  if (!wifi_ok) return;
  s_cf_archived  = archived;
  snprintf(s_cf_material, sizeof(s_cf_material), "%s", material_filter ? material_filter : "");

  // Templates out of the spool cache when its stamp still holds, the same test
  // the link list makes: the active list, or the archive beside it.
  {
    InventoryStamp stamp = { -1, 0 };
    const uint32_t t0 = millis();
    const int sc = backendInventoryStamp(cfg_spoolman_base, &stamp);
    logSDf("copy fetch: stamp code=%d count=%d witness=%d (%lu ms)",
           sc, stamp.count, stamp.witness_id, (unsigned long)(millis() - t0));
    if (serverReachIsNetworkFailure(sc)) {
      serverReachNote(sc, true);
      return;
    }
    s_cf_have_stamp = (sc == 200);
    s_cf_stamp      = stamp;
    const InventoryStamp* st = s_cf_have_stamp ? &s_cf_stamp : nullptr;
    const bool usable = archived ? spoolCacheArchiveUsable(st) : spoolCacheUsable(st);
    if (usable) {
      SpiRamAllocator psram_alloc;
      JsonDocument doc(&psram_alloc);
      const bool got = archived ? spoolCacheArchiveToJson(doc)
                                : spoolCacheToJson(doc, tagFieldSpec(0).key);
      if (got) {
        logSD("copy fetch: list from cache");
        s_cf_list_cached = true;
        copyListBuild(doc, archived, s_cf_material, true, true);
        showCopySpoolList();
        return;
      }
    }
  }

  s_cf_cancelled = false;
  s_cf_state     = CF_WAIT_SLOT;
  linkWaitCardShow();
  copyFetchTryStart();
}

static void copyFetchTick() {
  if (s_cf_state == CF_IDLE) return;

  // Only while the card is this flow's: after a cancel it may already be
  // standing for another list.
  if ((s_cf_state == CF_WAIT_SLOT || !s_cf_cancelled) && linkWaitCardCancelTake()) {
    linkWaitCardHide();
    logSD("copy fetch: cancelled");
    copyEntryShowIfAlone();
    if (s_cf_state == CF_WAIT_SLOT) s_cf_state = CF_IDLE;
    else                            s_cf_cancelled = true;
    return;
  }

  if (!s_cf_cancelled) linkWaitCardBytes(backendJobBytes());
  if (s_cf_state == CF_WAIT_SLOT) { copyFetchTryStart(); return; }
  if (backendJobState() != BJS_DONE) return;

  const BackendListResult r = backendJobResult();
  JsonDocument& doc = backendJobDoc();
  const bool cancelled = s_cf_cancelled;
  s_cf_state     = CF_IDLE;
  s_cf_cancelled = false;
  if (cancelled) { backendJobTake(); return; }

  linkWaitCardHide();
  if (r.gen != backendGeneration()) {
    backendJobTake();
    logSD("copy fetch: the list is from before a backend switch, dropped");
    return;
  }
  if (r.code != 200 || r.err) {
    backendJobTake();
    Serial.printf("fetchSpoolsForCopy JSON error: %s\n", r.err.c_str());
    serverReachNote(r.code, true);
    copyEntryShowIfAlone();
    return;
  }
  // The list holds the active spools and the archive, unfiltered: it fills
  // both caches, so the next copy - of either kind - and the next link come
  // out of them. Not a list FilaMan gave up on halfway.
  s_cf_list_cached = false;
  if (!r.partial) {
    const InventoryStamp* st = s_cf_have_stamp ? &s_cf_stamp : nullptr;
    spoolCacheFill(doc.as<JsonArrayConst>(), spoolHasAnyTag, st);
    spoolCacheArchiveFill(doc.as<JsonArrayConst>(), st);
    // The strip only where the cache took the list: its clock is the strip's.
    s_cf_list_cached = s_cf_archived ? (spoolCacheArchiveRows() > 0) : (spoolCacheRows() > 0);
  }
  copyListBuild(doc, s_cf_archived, s_cf_material, true, false);
  backendJobTake();
  showCopySpoolList();
}

// How long a tapped row may hold the loop while it is read, the link list's
// figure: no card for this one.
#define COPY_ROW_REFRESH_TIMEOUT_MS 3000

// The template a row out of the cache names, read from the server before the
// copy confirmation shows its numbers and a new spool is built on them.
static void copyRowRefresh(int idx) {
  if (!link_spools || idx < 0 || idx >= link_spool_count || !scr_copy_list) return;
  UnlinkedSpool &s = link_spools[idx];

  JsonDocument doc;
  DeserializationError err = DeserializationError::Ok;
  const uint32_t t0 = millis();
  const int code = serverReachNote(
      backendGetSpoolJson(cfg_spoolman_base, s.id, doc, COPY_ROW_REFRESH_TIMEOUT_MS, &err), true);
  const unsigned long took = (unsigned long)(millis() - t0);

  // No answer: serverReachNote() has asked for the popup, the list stays.
  if (serverReachIsNetworkFailure(code)) {
    logSDf("copy row: spool %d not read, no connection (%d, %lu ms)", s.id, code, took);
    return;
  }
  // Gone, or moved in or out of the archive since the list was kept: not on
  // this list any more. The list is fetched again, from the server this time.
  const bool gone = (code == 404) ||
                    (code == 200 && !err && (doc["archived"] | false) != s_cf_archived);
  if (gone) {
    logSDf("copy row: spool %d gone or archived meanwhile (%lu ms), list reloaded", s.id, took);
    spoolCacheForget("a listed template changed");
    char mat[sizeof(s_cf_material)];   // copyFetchStart() writes into s_cf_material
    snprintf(mat, sizeof(mat), "%s", s_cf_material);
    copyFetchStart(s_cf_archived, mat);
    return;
  }
  if (code != 200 || err) {
    logSDf("copy row: spool %d not read, HTTP %d %s (%lu ms)", s.id, code,
           err ? err.c_str() : "", took);
    showInfoPopup(STR_SERVER_DOWN_TITLE, STR_SERVER_DOWN_TEXT, INFO_WARN);
    return;
  }

  s.remaining    = doc["remaining_weight"] | 0.0f;
  s.total        = doc["filament"]["weight"] | 1000.0f;
  s.filament_id  = doc["filament"]["id"] | 0;
  s.spool_weight = spoolTare(doc);
  s.from_cache   = false;
  spoolCacheSetRemaining(s.id, s.remaining);
  logSDf("copy row: spool %d read fresh (%lu ms)", s.id, took);
  copyConfirmFromRow(idx);
}

void copyCreateRequest(int template_spool_id, int template_filament_id,
                       float template_initial, float template_spool_w, float price) {
  copy_create_sid = template_spool_id;
  copy_create_fid = template_filament_id;
  copy_create_ini = template_initial;
  copy_create_spw = template_spool_w;
  copy_create_price = price;
  copy_create_pending = true;
}

void copyFlowDeferredActions() {
  pricePadTick();   // the copy confirmation has one too
  copyFetchTick();
  if (copy_reload_pending) {
    copy_reload_pending = false;
    // From the server this time: the rows index into the array the fetch is
    // about to free, so the list goes first.
    spoolCacheForget("reload asked for");
    closeCopyListPopup();
    char mat[sizeof(s_cf_material)];   // copyFetchStart() writes into s_cf_material
    snprintf(mat, sizeof(mat), "%s", s_cf_material);
    copyFetchStart(s_cf_archived, mat);
  }
  if (copy_row_refresh_pending >= 0) {
    const int idx = copy_row_refresh_pending;
    copy_row_refresh_pending = -1;
    copyRowRefresh(idx);
  }
  if (copy_fetch_pending) {
    copy_fetch_pending = false;
    copy_flow_archived = copy_fetch_archived;
    const bool is_bambu_tag = (strlen(g_tag.tray_uuid) == 32);
    if (is_bambu_tag) {
      // Bambu: use the material filter if available, else show all.
      copyFetchStart(copy_fetch_archived, strlen(g_tag.material) > 0 ? g_tag.material : "");
    } else {
      // NTAG: always through the vendor/material picker.
      linkPickerForCopy(copy_fetch_archived);
    }
  }
  if (copy_create_pending) {
    copy_create_pending = false;
    closeCopyConfirmPopup();
    closeCopyListPopup();
    closeCopyEntryPopup();
    doCopySpoolCreate(copy_create_sid, copy_create_fid, copy_create_ini, copy_create_spw,
                      copy_create_price);
  }
}
