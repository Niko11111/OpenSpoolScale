#include "spool_flow.h"
#include "ui_common.h"
#include "navigation.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include <cstring>

#include "app_config.h"
#include "bambu/bambu_catalog.h"
#include "bambu/bambu_tag.h"
#include "bambu/material_match.h"
#include "creality/creality_scan.h"
#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/list_limits.h"
#include "services/spoolman_actions.h"
#include "services/server_reach.h"
#include "services/spool_cache.h"
#include "services/uid_index.h"
#include "services/http_progress.h"
#include "services/spoolman_api.h"
#include "services/tag_field.h"
#include "services/tag_uid.h"
#include "services/user_options.h"
#include "services/backend_api.h"
#include "services/backend_job.h"
#include "app/backend_switch.h"
#include "ui/link_wait_card.h"
#include "ui/list_row.h"
#include "ui/num_pad.h"
#include "ui/spool_flow_internal.h"
#include "services/tag_tiger.h"
#include "services/tag_write.h"
#include "services/tag_family.h"
#include "ui/confirm_popup.h"
#include "ui/info_popup.h"
#include "ui/loading_overlay.h"
#include "ui/main_screen_helpers.h"
#include "ui/second_tag_popup.h"
#include "ui/spoolman_lookup.h"
#include "services/spool_tare.h"
#include "ui/tag_write_popup.h"
#include "ui/tag_spool_compare.h"
#include "ui/theme.h"
#include "ui/db_pick_screen.h"
#include "ui/copy_tagless.h"
#include "ui/tag_create_popup.h"
#include "ui/spool_options_popup.h"
#include "ui/tare_offset.h"
#include "ui/unknown_spool_popup.h"
#include "ui/entry_tile.h"
#include "ui/ui_common.h"
#include "services/backend.h"
#include "services/breadcrumb.h"
#include "services/tag_create_ntag.h"
#include "services/tag_spool_match.h"

namespace {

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



// UnlinkedSpool, the row of the link and copy lists, stands in spool_flow_internal.h.
// Upper bound of the deduplicated group lists below, and the only bound they
// have. They are fixed size arrays, so a loop guarded by spool_list_limit
// alone wrote past the end as soon as a library had more than 20 vendors or
// materials - which is what this constant was introduced for.
//
// spool_list_limit is deliberately NOT checked here as well. It is the page
// size of the spool list, and a vendor picker cut down to it made a library
// with 13 vendors show 5 of them because someone had set the spool list to 5.
// These rows are cheap anyway: 716 bytes each measured on hardware, so all 20
// cost 14 kB against the 56 kB free when the picker opens.
#define LINK_GROUP_MAX 20

// Sort order of the link and copy lists: vendor, material, name, id, all
// case insensitive except the id. Spools without a vendor go last rather
// than first, because they are shown as "unknown" and belong at the end of
// a list, not at the top of it.
static int compareLinkSpools(const void* a, const void* b) {
  const UnlinkedSpool* x = (const UnlinkedSpool*)a;
  const UnlinkedSpool* y = (const UnlinkedSpool*)b;

  // An exact product match first, whatever its vendor or name: it is the
  // spool the tag is most likely to belong to.
  if (x->article_hit != y->article_hit) return x->article_hit ? -1 : 1;

  const bool xv = (x->vendor[0] != '\0');
  const bool yv = (y->vendor[0] != '\0');
  if (xv != yv) return xv ? -1 : 1;

  int c = strcasecmp(x->vendor, y->vendor);
  if (c != 0) return c;
  c = strcasecmp(x->material, y->material);
  if (c != 0) return c;
  c = strcasecmp(x->name, y->name);
  if (c != 0) return c;
  return (x->id > y->id) - (x->id < y->id);
}

// Whether a second UID can be appended at all right now: the selected tag
// field has a list format, the switch is on, and the server actually has that
// field. Probed where the list is loaded,
// never in a button callback - backendHasCardUidsField() can reach the network
// on the first call, and it is the same answer patchSpoolTag() decides on.
static bool link_cu_ok = false;

UnlinkedSpool* link_spools = nullptr;  // PSRAM-allocated at fetch time, freed after link flow
int            link_spool_count = 0;
// Slots actually allocated in link_spools. The fetch functions allocate an
// exact fit for what they load, so anything appending afterwards has to grow
// the block first instead of writing at link_spool_count.
int            link_spools_capacity = 0;

// Release the spool list and reset both counters together. Splitting these up
// is how the capacity drifted out of sync with the allocation in the first place.
void linkSpoolsFree() {
  if (link_spools) { free(link_spools); link_spools = nullptr; }
  link_spool_count    = 0;
  link_spools_capacity = 0;
}

// Grow link_spools to hold at least `needed` entries. PSRAM first, internal
// RAM as fallback, same order the fetch functions use. Returns false if the
// list could not be grown, in which case the caller must not append.
static bool linkSpoolsEnsureCapacity(int needed) {
  if (link_spools && link_spools_capacity >= needed) return true;

  size_t bytes = (size_t)needed * sizeof(UnlinkedSpool);
  UnlinkedSpool* grown = (UnlinkedSpool*)heap_caps_realloc(link_spools, bytes, MALLOC_CAP_SPIRAM);
  if (!grown) grown = (UnlinkedSpool*)realloc(link_spools, bytes);
  if (!grown) {
    logSDf("link spools: grow to %d entries failed", needed);
    return false;
  }
  link_spools          = grown;
  link_spools_capacity = needed;
  return true;
}

char          link_tag_uid[24] = "";   // UID of the tag to be linked
static lv_obj_t     *scr_link_list = nullptr; // Spool selection overlay (old, kept for compatibility)

// Neuer Link-Flow Overlays
static lv_obj_t *scr_link_entry   = nullptr;  // Entry popup
static lv_obj_t *scr_link_warn_a  = nullptr;  // Warning popup A (already linked)
static lv_obj_t *scr_link_warn_b  = nullptr;  // Warning popup B (material mismatch)
static lv_obj_t *scr_link_vendor  = nullptr;  // Vendor-Auswahl (Flow B Pfad 2)
static lv_obj_t *scr_link_mat     = nullptr;  // Material selection (flow B path 2)
static lv_obj_t *scr_link_mat_sub = nullptr;  // Material sub-name selection (Stufe 3)
static lv_obj_t *scr_link_spools  = nullptr;  // Spool list (all path 2)

// State for ID input
char link_id_input[8] = "";            // Input buffer for numeric keypad

// State for path-2 navigation
static char link_selected_vendor[32]   = "";   // selected vendor
static char link_selected_material[8]  = "";   // 3-char material prefix
static char link_selected_material_full[32] = ""; // full material name (Stufe 3)
// What the spool list on screen was built with, so that it can be built again
// after a reload - see linkReloadSpoolList().
static char link_list_vendor[32]   = "";
static char link_list_mat[8]       = "";
static char link_list_mat_full[32] = "";
static bool link_stage3_shown = false;          // true if stage 3 actually rendered (not auto-skipped)
static bool link_flow_is_bambu = false;         // which flow is active

// Copy spool flow state
// scr_copy_entry, scr_copy_list, scr_copy_confirm and copy_flow_archived
// belong to ui/copy_flow.cpp, see spool_flow_internal.h.
static bool copy_flow_via_list = false;        // true = copy flow using vendor/material list path
bool copy_confirm_pending = false;      // deferred showCopyConfirmPopup from list row click
int  copy_confirm_fid = 0;
// The template's own spool id. Carried alongside the filament id because the
// two backends anchor a copy differently: Spoolman points the new spool at the
// template's filament, BamBuddy has no filament as an object and reads the
// template spool back instead. In BamBuddy the filament id is always 0.
int  copy_confirm_spool_id = 0;
float copy_confirm_remaining = 0, copy_confirm_initial = 0, copy_confirm_spool_w = 0;
char copy_confirm_name[80] = {};
CopyLook copy_confirm_look = {};

void copyLookFromRow(CopyLook& look, const UnlinkedSpool& s) {
  snprintf(look.material,  sizeof(look.material),  "%s", s.material);
  snprintf(look.name,      sizeof(look.name),      "%s", s.name);
  snprintf(look.vendor,    sizeof(look.vendor),    "%s", s.vendor);
  snprintf(look.color_hex, sizeof(look.color_hex), "%s", s.color_hex);
}

// "From the tag" on the copy or the link entry. The card is built by the
// loop, which closes the entry popup it was asked from first.
bool newtag_open_pending    = false;
// btn_copy: global for show/hide alongside btn_link
lv_obj_t *btn_copy = nullptr;
// Configurable list limit - loaded from NVS, adjustable via webserver /listlimit

// Popup control: prevents immediate re-display after cancel
static bool id_popup_is_bambu = false;  // shared between numpad lambdas
static bool id_popup_is_copy   = false;  // true = copy flow, false = link flow
static void idPadSay(const char *text, bool refusal);
static void showLinkConfirmPopup(int idx);
static void idPadRelease();
// Six digits: more spools than any inventory holds.
#define ID_PAD_MAX_DIGITS 6
static int  copy_id_lookup_pending = 0;  // >0 = deferred copy ID fetch (avoids stack overflow in lambda)
static int  link_id_lookup_pending = 0;  // >0 = deferred linkIdLookupAndPatch (avoids stack overflow in lambda)
static bool link_id_lookup_is_bambu = false;
// Link overlays that hideSpoolFlowOverlays() has hidden and emptied, waiting to
// be deleted on the loop task. They must not be deleted where they are hidden:
// that call arrives from LVGL callbacks too.
// The last fetch found nothing for the tag's material and dropped that part of
// the filter. The list says so at the top - a long list of the right vendor is
// workable, a list of nothing is a dead end, but the user still has to know
// which of the two they are looking at.
bool link_material_ignored = false;
// The list on screen came out of services/spool_cache rather than off the wire.
static bool link_list_from_cache = false;
// Whether the list on screen gets the strip with its time and "Reload": one
// out of the cache, and one just downloaded into it. Only the second used to
// be missing, so a reload took the button away with it - and with it the way
// to ask again after a change in the backend that still did not show.
static bool link_list_reloadable = false;
// One line on top of the next spool list, then cleared: a row was tapped, the
// server said something else about that spool, and the list was built again.
static bool link_list_changed_note = false;
static bool link_overlays_close_pending = false;
static bool show_id_input_pending = false;   // deferred re-open of IdInputPopup from Back button

// Parked by the flow's buttons for handleSpoolFlowDeferredActions(). Every
// one of these reaches the backend - a link PATCH, an inventory fetch, a
// spool create - and used to run inside the callback of the button that
// asked for it, with the touch panel dead for the length of the request.
static bool  link_patch_pending      = false;   // doLinkPatch(id, bambu)
static int   link_patch_id           = 0;
static bool  link_patch_bambu        = false;
static bool  link_list_fetch_pending = false;   // "from the list" on the link entry
static int   link_row_refresh_pending = -1;     // a cached row was tapped: index into link_spools
static bool  link_reload_pending      = false;  // "Reload" under a list that came out of the cache

// The confirmation that sits on top of the spool list ("link this one?").
// Built inside the row's callback and, until now, held by nothing: a
// navigation away - a backend switch from the browser, say - left it drawn
// over whatever came next. Hidden and freed with the other link overlays.
static lv_obj_t *scr_link_confirm = nullptr;

// Stepping between the link lists (vendor, material, sub-material, spools) is
// parked and carried out by the loop. A row or back button used to delete the
// list it sat on and build the next one in the same callback; done
// asynchronously instead, the old list would still be in the 96 kB pool while
// the new one is built, and the spool list is cut to leave 3 kB free - not
// enough for a material list on top. So the loop deletes the old list first,
// synchronously, and builds the next one into the room that frees.
enum LinkNav {
  LNAV_NONE = 0,
  LNAV_SPOOLS_BACK,    // spool list -> material (sub) list or entry popup
  LNAV_MAT_BACK,       // material list -> vendor list
  LNAV_MAT_ROW,        // material list -> sub-material list
  LNAV_MATSUB_BACK,    // sub-material list -> material list
  LNAV_MATSUB_ROW,     // sub-material list -> spool list
  LNAV_VENDOR_ROW      // vendor list -> material list
};
static LinkNav link_nav_pending = LNAV_NONE;
static char    link_nav_vendor[32] = "";   // the vendor a row picked
static bool show_id_input_rebuild = false;   // deferred re-open from WarnPopupA retry (rebuild after del)
static bool id_input_open = false;           // true while IdInputPopup is visible - suppresses NFC Spoolman query

bool link_popup_dismissed = false;              // user dismissed the popup
unsigned long link_tag_first_seen_ms = 0;       // time of first detection
#define LINK_POPUP_DELAY_MS  3000               // 3s warten bevor Popup erscheint

// ============================================================
//  SPOOLMAN: LOAD ALL SPOOLS (for new link flow)
//  Loads all active spools including extra.tag status
// ============================================================
// Is this spool already bound to a tag?
//
// Any of the tag fields can hold one, and which one depends on what wrote it:
// this firmware writes the selected field, SpoolLink writes card_uids, FilaMan
// and SpoolSense write nfc_id. Asking only about the selected one would offer
// a spool bound elsewhere as free and let it collect a second, redundant
// binding.
//
// Not static: the tag lookup hands it to the list cache together with the
// inventory it has just scanned, so that there stays one version of this rule.
bool spoolHasAnyTag(JsonObjectConst spool) {
  JsonObjectConst extra = spool["extra"];
  if (extra.isNull()) return false;

  for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++) {
    const char* key = tagFieldSpec(f).key;
    if (extra[key].isNull()) continue;
    // Spoolman stores extra values JSON encoded, so an unset field arrives as
    // a pair of literal quotes rather than as an empty string.
    String v = extra[key].as<String>();
    v.replace("\"", "");
    v.trim();
    if (v.length() > 0) return true;
  }
  return false;
}

// What the spool holds in each tag field, into the row. Which field binds a
// spool decides everything the flow does next: whether it is offered at all,
// whether the warning says "overwrite" or "add", and whether the write appends
// to a list or migrates a UID out of one field into another.
//
// Never keep a shortened value: appending to a truncated list would drop the
// entries that fell off the end. Empty means "unknown", and the write then
// treats the spool as unbound rather than acting on half a list.
//
// s.id has to be set, the log line names it.
static void linkFillTagValues(UnlinkedSpool& s, JsonObjectConst spool) {
  for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++) {
    s.tag_values[f][0] = '\0';
    const char* key = tagFieldSpec(f).key;
    if (spool["extra"][key].isNull()) continue;
    String v = spool["extra"][key].as<String>();
    v.replace("\"",""); v.trim();
    if (v.length() == 0) continue;
    if (v.length() < CARD_UIDS_MAX) {
      strncpy(s.tag_values[f], v.c_str(), CARD_UIDS_MAX - 1);
      s.tag_values[f][CARD_UIDS_MAX - 1] = '\0';
    } else {
      logSDf("link: %s of spool %d too long (%d), ignored",
             key, s.id, (int)v.length());
    }
  }
}

// True when any tag field of this spool holds something, whichever one it is.
static bool linkSpoolBound(const UnlinkedSpool& s) {
  for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++)
    if (s.tag_values[f][0]) return true;
  return false;
}

// Whether a row should be left out of a rendered list.
//
// Has to agree with the fetch filter in fetchAllSpoolsForLink(): the fetch
// keeps bound spools whenever a second UID can be appended, and a render pass
// that dropped them anyway would put them in the array and then hide them -
// which is exactly what happened when this was an open coded
// "is extra.tag set" check in six places. Bound spools simply stopped
// appearing, with nothing in the log to say why.
//
// A copy through the picker is the exception: there a tagged spool is a
// template, not a conflict, and the fetch keeps it in the active list as well
// as in the archived one (linkFilterVerdict()). Keeping it only for the
// archived list dropped exactly the roll that is bought again.
static bool linkSpoolSkip(const UnlinkedSpool& s) {
  if (copy_flow_via_list) return false;
  if (link_cu_ok) return false;
  return linkSpoolBound(s);
}

// The target spool's fields as patchSpoolTag() wants them: one pointer per
// TagFieldId, null where the field is empty. Both fetch paths fill the entry,
// so this is the single place the write decision reads from.
//
// The pointer array is static because it has to outlive the call and there is
// only ever one link in flight; the strings it points at live in the spool
// list, which is not freed until the flow closes.
static const char* s_target_values[TAG_FIELD_COUNT];

static const char* const* linkTargetValues(int spool_id) {
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id != spool_id) continue;
    for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++)
      s_target_values[f] = link_spools[i].tag_values[f][0]
                         ? link_spools[i].tag_values[f] : nullptr;
    return s_target_values;
  }

  // The list is gone by the time a second tag is linked: closeLinkOverlays()
  // frees it, and that has already run. What is left is what the reload after
  // the first link captured, and for the spool on the pad that is the same
  // document read one request ago.
  //
  // It matters for the list field. Without a base to append to, the write
  // would start a fresh list and drop the tag it was supposed to join.
  if (sm_found && sm_id == spool_id) {
    for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++)
      s_target_values[f] = sm_tag_values[f][0] ? sm_tag_values[f] : nullptr;
    return s_target_values;
  }
  return nullptr;
}

// What the next UID would be added to, for the popup to describe: the selected
// field if the spool is already bound there, otherwise whichever field does
// bind it, because that UID becomes the first entry once it is migrated.
// nullptr for an unbound spool. The popup counts what is in here and
// patchSpoolTag() writes onto it, so the number shown and the value written
// cannot drift apart.
static const char* linkTargetBase(int spool_id) {
  const char* const* v = linkTargetValues(spool_id);
  if (!v) return nullptr;
  const uint8_t eff = tagFieldEffective();
  if (v[eff]) return v[eff];
  for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++) if (v[f]) return v[f];
  return nullptr;
}

// Why a spool did not make it into the link list, or LINK_KEEP when it did.
// The reasons are separate because the caller counts them and because the
// fallback below re-runs the same test while ignoring exactly one of them.
enum LinkFilterVerdict : uint8_t {
  LINK_KEEP = 0,
  LINK_SKIP_ARCHIVED,
  LINK_SKIP_TAG,       // already bound and no second UID can be appended
  LINK_SKIP_VENDOR,    // Bambu flow, and this is not a Bambu spool
  LINK_SKIP_MATERIAL,  // material, subtype or colour did not match the tag
};

// The pre-filter, in one place. It used to live twice - once in the counting
// pass and once in the filling pass, character for character - which is a
// standing invitation for the two to drift apart.
//
// `ignore_material` drops the material, subtype and colour tests but keeps
// everything else. That is the fallback for a library whose material names no
// longer look like what the tag says: with FilamentDB imports renaming
// "PLA Tough+" to "Tough Plus", the three-character test at the heart of this
// rejects every spool, and an empty list is worse than a long one.
// The article number Bambu's catalog names for the tag on the reader, taken
// once per list; empty when there is no catalog, no hit, or no Bambu tag.
static char s_link_article[16] = "";

static bool linkArticleHit(JsonObjectConst spool) {
  if (!s_link_article[0]) return false;
  String art = spool["filament"]["article_number"] | String("");
  art.trim();
  return art.length() && strcasecmp(art.c_str(), s_link_article) == 0;
}

static LinkFilterVerdict linkFilterVerdict(JsonObjectConst spool, bool is_bambu,
                                           const char* material_filter,
                                           bool archived_only, bool ignore_material) {
  const bool sp_archived = spool["archived"] | false;
  if (archived_only) { if (!sp_archived) return LINK_SKIP_ARCHIVED; }
  else               { if (sp_archived)  return LINK_SKIP_ARCHIVED; }

  // Skip already-linked spools - only in the normal link flow. In the
  // copy-archived flow archived spools are templates and typically still
  // tagged, so they must stay. While a second UID can be appended, an already
  // bound spool stays in the list whichever field binds it: that is the only
  // way to add the tag on the other flange from the scale, and WarnPopupA
  // catches the selection before anything is written.
  // Nor in the copy flow at all: a spool that already has its tag is the usual
  // template - the one on the shelf that is being bought again - and the
  // Bambu copy list never hid it either.
  if (!archived_only && !copy_flow_via_list && !link_cu_ok && spoolHasAnyTag(spool))
    return LINK_SKIP_TAG;

  if (!is_bambu) return LINK_KEEP;

  String vname = "";
  if (!spool["filament"]["vendor"].isNull())
    vname = spool["filament"]["vendor"]["name"] | String("");
  vname.trim();
  if (strncasecmp(vname.c_str(), "Bambu", 5) != 0) return LINK_SKIP_VENDOR;

  // The article number names product and colour at once, so it settles what
  // material, subtype and colour below would only approximate: a FilaMan
  // designation "Cyan (12601)" names no subtype at all.
  if (linkArticleHit(spool)) return LINK_KEEP;

  if (ignore_material || !material_filter || !material_filter[0]) return LINK_KEEP;

  String mat = spool["filament"]["material"] | String("");
  mat.trim();

  // Support materials: match Spoolman materials ending in "-S" (PLA-S, ABS-S)
  if (isSupportMaterial(material_filter)) {
    if (!isSupportSpoolmanMat(mat.c_str())) return LINK_SKIP_MATERIAL;
    return LINK_KEEP;   // no colour filter for support filaments
  }

  // Standard 3-char material prefix match ("PLA", "PET", "ABS")
  if (strncasecmp(mat.c_str(), material_filter, 3) != 0) return LINK_SKIP_MATERIAL;
  // Exclude support materials from a non-support filter (ABS-GF must not show ABS-S)
  if (isSupportSpoolmanMat(mat.c_str())) return LINK_SKIP_MATERIAL;

  // Subtype filter: only for known technical subtypes, see bambu_blacklist.h
  //
  // Three places are asked, because three spellings are in circulation for the
  // same thing: the material, the designation, and FilaMan's material_subgroup
  // - the last one is what identifies a spool whose designation is only a
  // colour. bambuSubtypeMatches() reads "Tough+", "Tough Plus" and "tough-plus"
  // as one, which is what the tag and the FilamentDB actually spell.
  char subkw[16];
  if (extractBambuSubtype(material_filter, subkw, sizeof(subkw))) {
    String fname = spool["filament"]["name"] | String("");
    String fsub  = spool["filament"]["material_subgroup"] | String("");
    if (!bambuSubtypeMatches(mat.c_str(), subkw) &&
        !bambuSubtypeMatches(fname.c_str(), subkw) &&
        !bambuSubtypeMatches(fsub.c_str(), subkw)) {
      if (sd_verbose)
        logSDf("[verbose] link fetch: subtype skip mat='%s' name='%.20s' sub='%.16s' kw='%s'",
               mat.c_str(), fname.c_str(), fsub.c_str(), subkw);
      return LINK_SKIP_MATERIAL;
    }
  }

  // Colour filter: a tag that names a colour skips spools far away from it.
  // A clear filament names none - its color_hex stays empty - and is matched
  // on material and subtype alone, like a support filament. So is a spool
  // without a colour of its own: a multi-colour filament keeps its colours
  // in multi_color_hexes and leaves color_hex empty, and "#" alone used to
  // measure as far away from everything.
  if (g_tag.color_hex[0] == '#') {
    const char* col = spool["filament"]["color_hex"] | "";
    if (col[0] == '#') col++;   // a server that sends it with the '#'
    if (col[0]) {
      char col_buf[8]; snprintf(col_buf, sizeof(col_buf), "#%s", col);
      if (colorDistance(g_tag.color_hex, col_buf) > 120) return LINK_SKIP_MATERIAL;
    }
  }
  return LINK_KEEP;
}

static bool linkFetchBuild(JsonDocument& doc, bool from_cache, bool is_bambu,
                           const char* material_filter, bool archived_only);
static void linkFetchTryStart();

// A link list on its way from the backend worker, see fetchAllSpoolsForLink().
enum LinkFetchState : uint8_t { LF_IDLE, LF_WAIT_SLOT, LF_LOADING };
static LinkFetchState s_lf_state      = LF_IDLE;
static bool           s_lf_cancelled  = false;
static bool           s_lf_is_bambu   = false;
static char           s_lf_material[24] = "";
static bool           s_lf_archived   = false;
static bool           s_lf_may_cache  = false;
static bool           s_lf_have_stamp = false;
static InventoryStamp s_lf_stamp      = { -1, 0 };
static JsonDocument   s_lf_filter;

LinkFetch fetchAllSpoolsForLink(bool is_bambu, const char* material_filter, bool archived_only,
                                bool cache_only) {
  crumbSet("link fetch");
  // Free any previous allocation
  linkSpoolsFree();
  // Cleared with the list, not further down where the fallback decides: every
  // return between here and there would otherwise leave the last fetch's
  // verdict standing, and the next list would drop its material filter for no
  // reason and say so.
  link_material_ignored = false;
  link_list_from_cache  = false;
  link_list_reloadable  = false;
  if (!wifi_ok) return LINK_FETCH_FAILED;

  // Settled here, once, for every decision the flow makes afterwards. Offering
  // an already bound spool the scale then could not append to would put the
  // second UID straight on top of the first, which is what this guards.
  //
  // All three inputs go into the log: when a bound spool does not turn up in
  // the list, this line is what says which of them said no.
  { const bool is_list = tagFieldIsList();
    const bool present = is_list && backendHasExtraField(tagFieldKey());
    link_cu_ok = is_list && g_card_uids_write && present;
    logSDf("link fetch: append=%d (field=%s list=%d write=%d present=%d)",
           link_cu_ok ? 1 : 0, tagFieldKeyName(), is_list ? 1 : 0,
           g_card_uids_write ? 1 : 0, present ? 1 : 0); }

  logSDf("link fetch: is_bambu=%d material_filter='%s' archived_only=%d",
    is_bambu, material_filter ? material_filter : "", (int)archived_only);

  s_link_article[0] = '\0';
  BambuCatalogHit hit;
  if (is_bambu && bambuCatalogFind(g_tag.material_id, g_tag.material_variant_id,
                                   g_tag.color, &hit)) {
    snprintf(s_link_article, sizeof(s_link_article), "%s", hit.article);
    logSDf("link fetch: catalog names article %s (%s %s)", s_link_article,
           hit.product, hit.color_name);
  }

  JsonDocument filterL;
  JsonArray filterL_arr = filterL.to<JsonArray>();
  JsonObject fL = filterL_arr.add<JsonObject>();
  fL["id"] = true;
  fL["archived"] = true;
  fL["remaining_weight"] = true;
  // Every tag field: a spool can be bound through any of them, and the link
  // flow has to see that whichever one the user has selected right now.
  for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++)
    fL["extra"][tagFieldSpec(f).key] = true;
  fL["filament"]["id"] = true;
  fL["filament"]["name"] = true;
  fL["filament"]["material"] = true;
  fL["filament"]["weight"] = true;
  fL["filament"]["color_hex"] = true;
  fL["filament"]["vendor"]["name"] = true;
  fL["filament"]["article_number"] = true;
  fL["spool_weight"] = true;
  // The two levels below the spool's own tare, for spoolTare(): a copy built
  // from a spool without one would otherwise book the core as filament.
  fL["filament"]["spool_weight"] = true;
  fL["filament"]["vendor"]["empty_spool_weight"] = true;
  if (filterL.overflowed())
    logSD("link fetch: filter overflowed, fields will be missing");
  SpiRamAllocator psram_alloc;
  JsonDocument doc(&psram_alloc);

  // ---- from the copy kept in PSRAM, if it can be proven ---------------------
  //
  // The stamp first and exactly once: it either proves the copy, or it becomes
  // the stamp of the download that follows. Never taken after the download -
  // see spoolCacheFill().
  //
  // The cache must never be what a write is built on. For a link that is
  // linkRefreshRow(), which reads a row out of the cache again before its
  // question opens. A copy through the picker goes through the very same
  // tap, so it may be served from the cache as well: the template's weights
  // and filament are read fresh before the copy confirmation shows them.
  // The archive is not in the cache.
  const bool may_cache = !archived_only;
  // Known from here on, for the fresh read of a row out of the cache and for
  // a reload: an archive list is the archive, whichever way it came.
  s_lf_archived = archived_only;
  InventoryStamp stamp = { -1, 0 };
  bool have_stamp = false;
  bool from_cache = false;
  // Taken for the archive as well now: it has a cache of its own.
  {
    const uint32_t t0 = millis();
    const int sc = backendInventoryStamp(cfg_spoolman_base, &stamp);
    logSDf("link fetch: stamp code=%d count=%d witness=%d (%lu ms)",
           sc, stamp.count, stamp.witness_id, (unsigned long)(millis() - t0));
    // The server is gone. The download would only find that out again, eight
    // seconds later and behind a loading overlay.
    if (serverReachIsNetworkFailure(sc)) {
      serverReachNote(sc, !cache_only);
      return LINK_FETCH_FAILED;
    }
    have_stamp = (sc == 200);
    // The placeholder of a bound spool goes under the first tag field. Which
    // one does not matter: spoolHasAnyTag() asks all of them.
    if (may_cache && spoolCacheUsable(have_stamp ? &stamp : nullptr))
      from_cache = spoolCacheToJson(doc, tagFieldSpec(0).key);
    else if (archived_only && spoolCacheArchiveUsable(have_stamp ? &stamp : nullptr))
      from_cache = spoolCacheArchiveToJson(doc);
  }

  // ---- or off the wire, on the backend worker -------------------------------
  //
  // The loop keeps running while it comes in: the card counts the kilobytes
  // and offers Cancel. linkFetchTick() takes the list when it is in.
  if (!from_cache && cache_only) {
    logSD("link fetch: the cache cannot serve, nothing fetched");
    return LINK_FETCH_FAILED;
  }
  if (!from_cache) {
    s_lf_filter.set(filterL.as<JsonVariantConst>());
    s_lf_is_bambu   = is_bambu;
    snprintf(s_lf_material, sizeof(s_lf_material), "%s", material_filter ? material_filter : "");
    s_lf_archived   = archived_only;
    s_lf_may_cache  = may_cache;
    s_lf_have_stamp = have_stamp;
    s_lf_stamp      = stamp;
    s_lf_cancelled  = false;
    s_lf_state      = LF_WAIT_SLOT;
    linkWaitCardShow();
    linkFetchTryStart();
    return LINK_FETCH_PENDING;
  }
  return linkFetchBuild(doc, true, is_bambu, material_filter, archived_only)
           ? LINK_FETCH_DONE : LINK_FETCH_FAILED;
}

// Everything after the list is in, whichever way it came: the two filter
// passes, the rows in PSRAM, the sort.
static bool linkFetchBuild(JsonDocument& doc, bool from_cache, bool is_bambu,
                           const char* material_filter, bool archived_only) {
  link_list_from_cache = from_cache;
  // A download may be kept exactly when a list out of the cache could have
  // been served: not the archive, not the copy flow.
  link_list_reloadable = from_cache || s_lf_may_cache;
  // The line that says afterwards whether the cache was hit.
  logSDf("link fetch: list %s", from_cache ? "from cache" : "downloaded");

  JsonArray spools = doc.as<JsonArray>();
  int total_in_api = 0;
  int skipped_tag = 0, skipped_vendor = 0, skipped_material = 0;
  int count_bambu = 0, count_linked = 0;

  // ── Pass 1: count matching spools (pre-filter) ──────────────
  //
  // Run twice when the first pass finds nothing: a library whose material
  // names no longer resemble what the tag says would otherwise produce an
  // empty list and a dead end. The second run keeps the vendor and the
  // already-bound tests and drops only material, subtype and colour. It costs
  // nothing - the same document, already parsed, walked once more.
  int matched = 0;
  int skipped_archived = 0;
  bool material_ignored = false;
  for (int attempt = 0; attempt < 2; attempt++) {
    if (attempt == 1) {
      // Nothing matched, and the material test is the only thing that could
      // have been too strict. Without a material filter there is nothing to
      // relax, so there is no second attempt.
      if (matched > 0 || !is_bambu || !material_filter || !material_filter[0]) break;
      material_ignored = true;
      link_material_ignored = true;
      total_in_api = 0; skipped_archived = 0; skipped_tag = 0;
      skipped_vendor = 0; skipped_material = 0; count_linked = 0; count_bambu = 0;
      logSDf("link fetch: nothing matched '%s', retrying without the material filter",
             material_filter);
    }
    for (JsonObject spool : spools) {
      total_in_api++;
      String vname_c = "";
      if (!spool["filament"]["vendor"].isNull())
        vname_c = spool["filament"]["vendor"]["name"] | String("");
      vname_c.trim();
      if (strncasecmp(vname_c.c_str(), "Bambu", 5) == 0) count_bambu++;

      switch (linkFilterVerdict(spool, is_bambu, material_filter, archived_only,
                                material_ignored)) {
        case LINK_SKIP_ARCHIVED: skipped_archived++; continue;
        case LINK_SKIP_TAG:      skipped_tag++; count_linked++; continue;
        case LINK_SKIP_VENDOR:   skipped_vendor++; continue;
        case LINK_SKIP_MATERIAL: skipped_material++; continue;
        default: break;
      }
      matched++;
    }
  }

  { char buf[48];
    snprintf(buf, sizeof(buf), T(STR_LOADING_FILTER), total_in_api);
    loadingOverlaySetText(buf); }

  logSDf("Inventory: %d total | %d linked | %d unlinked | %d Bambu",
    total_in_api, count_linked, total_in_api - count_linked, count_bambu);
  Serial.printf("Inventory: %d total | %d linked | %d unlinked | %d Bambu\n",
    total_in_api, count_linked, total_in_api - count_linked, count_bambu);
  logSDf("link fetch: total=%d matched=%d (skip_tag=%d skip_vendor=%d skip_mat=%d)",
    total_in_api, matched, skipped_tag, skipped_vendor, skipped_material);
  Serial.printf("link fetch: total=%d matched=%d (skip_tag=%d skip_vendor=%d skip_mat=%d)\n",
    total_in_api, matched, skipped_tag, skipped_vendor, skipped_material);

  if (matched == 0) { loadingOverlayHide(); return true; }

  // Store ALL matched spools - the display limit is applied at render time (showFilteredSpoolList)
  // This allows Vendor and Material lists to see the full dataset
  int alloc_count = matched;
  logSDf("link fetch: matched=%d, allocating all for vendor/material dedupe", matched);

  // ── Allocate exactly the needed size in PSRAM ───────────────
  link_spools = (UnlinkedSpool*)heap_caps_malloc(alloc_count * sizeof(UnlinkedSpool), MALLOC_CAP_SPIRAM);
  if (!link_spools) {
    // Fallback: internal RAM
    link_spools = (UnlinkedSpool*)malloc(alloc_count * sizeof(UnlinkedSpool));
    logSD("link fetch: PSRAM alloc failed, using internal RAM");
  }
  if (!link_spools) { logSD("link fetch: alloc failed completely"); loadingOverlayHide(); return true; }
  link_spools_capacity = alloc_count;

  // ── Pass 2: fill array (same filter, same verdict) ─────────
  // material_ignored carries the first pass's decision, so the rows are
  // exactly the spools that were counted.
  for (JsonObject spool : spools) {
    if (link_spool_count >= alloc_count) break;
    if (linkFilterVerdict(spool, is_bambu, material_filter, archived_only,
                          material_ignored) != LINK_KEEP) continue;

    UnlinkedSpool &s = link_spools[link_spool_count];
    s.id = spool["id"] | 0;

    // A row out of the cache carries no tag values, only the placeholder that
    // made the filter above answer as it did for the original. That must not
    // land in the row: a write would take it for a UID to append to.
    s.from_cache = from_cache;
    s.article_hit = linkArticleHit(spool);
    if (from_cache) {
      for (uint8_t f = 0; f < TAG_FIELD_EXTRA_COUNT; f++) s.tag_values[f][0] = '\0';
    } else {
      linkFillTagValues(s, spool);
    }

    String fname = spool["filament"]["name"] | String("?");
    fname.trim();
    strncpy(s.name, fname.c_str(), sizeof(s.name)-1);
    s.name[sizeof(s.name)-1] = '\0';

    // Read here rather than carried over from the filter: the vendor object is
    // optional and a spool without one keeps an empty string, which the vendor
    // list turns into its "unknown" row.
    String vname = "";
    if (!spool["filament"]["vendor"].isNull())
      vname = spool["filament"]["vendor"]["name"] | String("");
    vname.trim();
    strncpy(s.vendor, vname.c_str(), sizeof(s.vendor)-1);
    s.vendor[sizeof(s.vendor)-1] = '\0';

    String mat = spool["filament"]["material"] | String("");
    mat.trim();
    strncpy(s.material, mat.c_str(), sizeof(s.material)-1);
    s.material[sizeof(s.material)-1] = '\0';

    String col = spool["filament"]["color_hex"] | String("");
    col.trim();
    if (col.length() > 0 && col[0] != '#') col = "#" + col;
    strncpy(s.color_hex, col.c_str(), sizeof(s.color_hex)-1);
    s.color_hex[sizeof(s.color_hex)-1] = '\0';

    s.remaining = spool["remaining_weight"] | 0.0f;
    s.total = spool["filament"]["weight"] | 1000.0f;
    s.filament_id = spool["filament"]["id"] | 0;
    s.spool_weight = spoolTare(spool);

    // On Serial, not on the card. A line to the card is an open, an append and
    // a close, 26 ms each on the loop task: for an inventory of 227 spools that
    // was 6 s of a frozen screen after a download that took one, and a third
    // of a day's log. The card keeps the totals written above and below.
    if (sd_verbose) {
      Serial.printf("link spool %d: vendor='%s' mat='%s' name='%s' fid=%d spw=%.0f\n",
        s.id, s.vendor, s.material, s.name, s.filament_id, s.spool_weight);
    }

    link_spool_count++;
  }
  // One sort puts all three levels of the link flow in order. The vendor and
  // material lists are built from the order of first appearance in this
  // array, so they inherit whatever order it has, and that used to be
  // whatever the server happened to return. Spoolman answers in database
  // order, FilaMan in its own, and neither is meaningful to a user.
  //
  // vendor, then material, then name, then id. Where the name is already
  // fixed, which is the case in the final list, that leaves plain ascending
  // ids.
  qsort(link_spools, link_spool_count, sizeof(UnlinkedSpool), compareLinkSpools);

  loadingOverlayHide();
  Serial.printf("fetchAllSpoolsForLink: %d spools loaded (PSRAM, sorted)\n", link_spool_count);
  logSDf("link fetch done: %d spools in list", link_spool_count);
  return true;
}

// ============================================================
//  THE LINK LIST ON THE BACKEND WORKER
//
//  What opens once the list is in depends on the way into it, so each caller
//  hands that over instead of acting on a return value: the list may come in
//  passes later. Cancel on the card ends the wait, not the download - the
//  list still comes in and fills the spool cache, so the next "Link" is
//  instant.
// ============================================================
// The link list always had eight seconds.
#define LINK_FETCH_TIMEOUT_MS  8000

enum LinkFetchNext : uint8_t {
  LF_NEXT_NONE = 0,
  LF_NEXT_DIRECT_LIST,   // Flow A, a Bambu tag: the list itself
  LF_NEXT_VENDOR_LIST,   // Flow B: the three step picker
  LF_NEXT_RELOAD,        // the list on screen, built again at its filter level
  LF_NEXT_COPY_VENDOR    // the copy flow through the picker
};

static void closeLinkOverlays();
static void linkRowChosen(int idx);

static LinkFetchNext s_lf_next = LF_NEXT_NONE;
// A spool to open the confirmation for once the direct list is up, see
// linkSuggestOpenList(). 0 for none.
static int s_lf_pick_id = 0;
// The filter level of a reload, copied: showFilteredSpoolList() writes into
// the buffers they come from.
static char s_lf_vendor[sizeof(link_list_vendor)]     = "";
static char s_lf_mat[sizeof(link_list_mat)]           = "";
static char s_lf_mat_full[sizeof(link_list_mat_full)] = "";
// "Link" pressed again while a cancelled list is still coming in: run once it
// is in, which then finds it in the cache.
static bool          s_lf_queued          = false;
static bool          s_lf_queued_bambu    = false;
static char          s_lf_queued_mat[sizeof(s_lf_material)] = "";
static bool          s_lf_queued_archived = false;

// The row of the spool linkSuggestOpenList() named, tapped on the user's
// behalf: the same two ways a real tap takes. Nothing when the list no longer
// holds it - then the list itself is the answer.
static void linkPickRow(int spool_id) {
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id != spool_id) continue;
    if (link_spools[i].from_cache) link_row_refresh_pending = i;
    else                           linkRowChosen(i);
    return;
  }
  logSDf("link fetch: suggested spool %d is not in the list any more", spool_id);
}

static void linkFetchFinish(bool ok) {
  const LinkFetchNext next = s_lf_next;
  s_lf_next = LF_NEXT_NONE;
  const int pick = s_lf_pick_id;
  s_lf_pick_id = 0;
  switch (next) {
    case LF_NEXT_DIRECT_LIST:
      if (ok) showFilteredSpoolList("", "", "");
      if (ok && pick > 0) linkPickRow(pick);
      break;
    case LF_NEXT_VENDOR_LIST:
      if (ok) showVendorList();
      break;
    case LF_NEXT_RELOAD:
      // No list, and the pickers underneath were built from the one that is
      // gone. The flow ends here rather than on screens that point into
      // nothing.
      if (ok) {
        showFilteredSpoolList(s_lf_vendor, s_lf_mat, s_lf_mat_full);
      } else {
        link_list_changed_note = false;
        closeLinkOverlays();
      }
      break;
    case LF_NEXT_COPY_VENDOR:
      // Without a picker there is no copy flow either. Left set, the flag
      // would turn the next plain link through the same picker into a copy.
      if (ok) showVendorList();
      else    copy_flow_via_list = false;
      break;
    default:
      break;
  }
}

// Loads the list and opens `next` on it: at once when it came out of the
// cache, from linkFetchTick() when the worker had to fetch it. A list that
// never arrived is not an empty one: the popup says why, and nothing opens.
static void linkFetchRun(bool is_bambu, const char* material_filter, bool archived_only,
                         LinkFetchNext next) {
  if (s_lf_state == LF_LOADING && s_lf_cancelled) {
    s_lf_queued          = true;
    s_lf_queued_bambu    = is_bambu;
    snprintf(s_lf_queued_mat, sizeof(s_lf_queued_mat), "%s", material_filter ? material_filter : "");
    s_lf_queued_archived = archived_only;
    s_lf_next            = next;
    linkWaitCardShow();
    return;
  }
  if (s_lf_state != LF_IDLE) {   // the card is up, it swallows the second tap
    s_lf_pick_id = 0;            // and the pick belongs to no list
    return;
  }
  s_lf_next = next;
  const LinkFetch f = fetchAllSpoolsForLink(is_bambu, material_filter, archived_only);
  if (f != LINK_FETCH_PENDING) linkFetchFinish(f == LINK_FETCH_DONE);
}

// The worker is free: take the list from the cache if a scan has just filled
// it, otherwise fetch it. Retried on every pass while it cannot start.
static void linkFetchTryStart() {
  if (s_lf_state != LF_WAIT_SLOT) return;
  if (backendListBusy() || backendJobState() != BJS_IDLE) return;

  // What held the worker was most likely this very inventory: the scan of the
  // unknown tag on the pad, which fills the spool cache as it comes in.
  if (s_lf_may_cache && spoolCacheUsable(s_lf_have_stamp ? &s_lf_stamp : nullptr)) {
    SpiRamAllocator psram_alloc;
    JsonDocument doc(&psram_alloc);
    if (spoolCacheToJson(doc, tagFieldSpec(0).key)) {
      logSD("link fetch: list from the cache a scan has just filled");
      s_lf_state = LF_IDLE;
      linkWaitCardHide();
      linkFetchFinish(linkFetchBuild(doc, true, s_lf_is_bambu, s_lf_material, s_lf_archived));
      return;
    }
  }
  if (!backendJobStartList(s_lf_archived, &s_lf_filter, LINK_FETCH_TIMEOUT_MS, 1, 0)) return;
  s_lf_state = LF_LOADING;
}

static void linkFetchTick() {
  if (s_lf_state == LF_IDLE) return;

  // Only while the card is this flow's: after a cancel, with the list still
  // coming in, it may already be standing for the copy list.
  const bool card_is_ours = (s_lf_state == LF_WAIT_SLOT || !s_lf_cancelled || s_lf_queued);
  if (card_is_ours && linkWaitCardCancelTake()) {
    linkWaitCardHide();
    if (s_lf_state == LF_LOADING && !s_lf_cancelled) {
      logSD("link fetch: cancelled, the list still comes in for the cache");
      s_lf_cancelled = true;
    } else if (s_lf_state == LF_WAIT_SLOT) {
      logSD("link fetch: cancelled while waiting for the worker");
      s_lf_state = LF_IDLE;
    } else {
      s_lf_queued = false;   // the second "Link", cancelled as well
    }
    linkFetchFinish(false);
    return;
  }

  // Whichever list is coming in, this one or the scan it waits for.
  if (card_is_ours) linkWaitCardBytes(backendJobBytes());
  if (s_lf_state == LF_WAIT_SLOT) { linkFetchTryStart(); return; }
  if (backendJobState() != BJS_DONE) return;

  const BackendListResult r = backendJobResult();
  JsonDocument& doc = backendJobDoc();
  const bool cancelled = s_lf_cancelled;
  s_lf_state     = LF_IDLE;
  s_lf_cancelled = false;

  if (r.gen != backendGeneration()) {
    backendJobTake();
    logSD("link fetch: the list is from before a backend switch, dropped");
    s_lf_queued = false;
    linkWaitCardHide();
    linkFetchFinish(false);
    return;
  }
  const bool ok = (r.code == 200 && !r.err);
  // Not a list FilaMan gave up on halfway: its stamp would vouch for spools
  // that were never read.
  // An archive list carries the active spools too, so it fills both.
  if (ok && !r.partial) {
    spoolCacheFill(doc.as<JsonArrayConst>(), spoolHasAnyTag,
                   s_lf_have_stamp ? &s_lf_stamp : nullptr);
    if (s_lf_archived)
      spoolCacheArchiveFill(doc.as<JsonArrayConst>(), s_lf_have_stamp ? &s_lf_stamp : nullptr);
  }

  if (cancelled) {
    backendJobTake();
    if (s_lf_queued) {
      s_lf_queued = false;
      const LinkFetchNext next = s_lf_next;
      linkWaitCardHide();
      linkFetchRun(s_lf_queued_bambu, s_lf_queued_mat, s_lf_queued_archived, next);
    }
    return;
  }

  linkWaitCardHide();
  if (!ok) {
    backendJobTake();
    serverReachNote(r.code, true);
    linkFetchFinish(false);
    return;
  }
  const bool built = linkFetchBuild(doc, false, s_lf_is_bambu, s_lf_material, s_lf_archived);
  backendJobTake();
  linkFetchFinish(built);
}

// The picker starts from its first level, for a link and for a copy alike.
void linkPickerReset() {
  link_selected_material[0] = 0;
  link_selected_material_full[0] = 0;
  link_stage3_shown = false;
}

// An NTAG copy goes through the vendor and material picker of the link flow;
// the row it ends on opens the copy confirmation instead of a link.
void linkPickerForCopy(bool archived) {
  copy_flow_via_list = true;
  link_flow_is_bambu = false;
  linkPickerReset();
  linkFetchRun(false, "", archived, LF_NEXT_COPY_VENDOR);
}

void linkPickerShowList() {
  if (scr_link_spools) lv_obj_clear_flag(scr_link_spools, LV_OBJ_FLAG_HIDDEN);
}

// The picker's screens and its copy mode, once a copy through it is done.
void linkPickerClose() {
  copy_flow_via_list = false;
  closeLinkOverlays();
}

// Legacy wrapper for compatibility
void fetchUnlinkedSpools() { linkFetchRun(false, "", false, LF_NEXT_NONE); }

// ============================================================
//  A ROW OUT OF THE CACHE IS READ AGAIN BEFORE IT IS USED
// ============================================================
// How long a tapped row may hold the loop while it is read. Shorter than the
// usual five seconds: this runs without a loading overlay. It covers the read
// only - the connect has the client's own five seconds, as everywhere else.
#define LINK_ROW_REFRESH_TIMEOUT_MS 3000

enum LinkRowRefresh : uint8_t {
  LINK_ROW_OK = 0,     // read, the row is true again
  LINK_ROW_CHANGED,    // not what the list said: gone, archived, bound meanwhile
  LINK_ROW_NETWORK,    // no answer worth acting on, so nothing is known
};

// The cache decides what a list shows, never what is written. Between a row
// out of the cache and anything that describes it or writes to it stands this:
// the spool is read from the server, the row gets its real tag values and its
// numbers, and from_cache is cleared.
//
// Two callers. The tap on a row, before the confirmation opens - that is the
// place that matters, because what the dialogs then show (the grams, and in
// the warning behind them the number of UIDs the spool already holds) is what
// the write is built on. And doLinkPatch(), as the bolt on the one door every
// write goes through.
//
// Reaches the network: from the loop only, never from an event callback.
static LinkRowRefresh linkRefreshRow(int idx) {
  if (!link_spools || idx < 0 || idx >= link_spool_count) return LINK_ROW_CHANGED;
  UnlinkedSpool &s = link_spools[idx];

  JsonDocument doc;
  DeserializationError err = DeserializationError::Ok;
  const uint32_t t0 = millis();
  const int code = serverReachNote(
      backendGetSpoolJson(cfg_spoolman_base, s.id, doc, LINK_ROW_REFRESH_TIMEOUT_MS, &err), true);
  const unsigned long took = (unsigned long)(millis() - t0);

  // The server did not answer. serverReachNote() has asked for the popup; the
  // cache is kept, because nothing was learned that speaks against it.
  if (serverReachIsNetworkFailure(code)) {
    logSDf("link row: spool %d not read, no connection (%d, %lu ms)", s.id, code, took);
    return LINK_ROW_NETWORK;
  }
  if (code == 404) {
    logSDf("link row: spool %d is gone (%lu ms)", s.id, took);
    spoolCacheForget("a listed spool is gone");
    return LINK_ROW_CHANGED;
  }
  // Anything else that is not a spool: a 500, a body that did not parse. Not
  // a statement about the spool, so the list stays - but it has to be said,
  // or the tap looks as if it had not been felt.
  if (code != 200 || err) {
    logSDf("link row: spool %d not read, HTTP %d %s (%lu ms)", s.id, code,
           err ? err.c_str() : "", took);
    showInfoPopup(STR_SERVER_DOWN_TITLE, STR_SERVER_DOWN_TEXT, INFO_WARN);
    return LINK_ROW_NETWORK;
  }

  JsonObjectConst spool = doc.as<JsonObjectConst>();
  // Not where the list put it: archived meanwhile, or - on the archive list of
  // the copy flow - brought back.
  if ((spool["archived"] | false) != s_lf_archived) {
    logSDf("link row: spool %d was %s meanwhile (%lu ms)", s.id,
           s_lf_archived ? "brought back" : "archived", took);
    spoolCacheForget("a listed spool changed its archive state");
    return LINK_ROW_CHANGED;
  }
  const bool bound = spoolHasAnyTag(spool);
  if (bound && !link_cu_ok && !copy_flow_via_list) {
    // It would never have been in this list. Only this one row of the cache
    // was wrong, so only that is put right: the list that follows comes out of
    // the cache again, without the spool.
    logSDf("link row: spool %d was bound meanwhile (%lu ms)", s.id, took);
    spoolCacheSetBound(s.id, true);
    return LINK_ROW_CHANGED;
  }

  linkFillTagValues(s, spool);
  s.remaining    = spool["remaining_weight"] | 0.0f;
  s.total        = spool["filament"]["weight"] | 1000.0f;
  s.filament_id  = spool["filament"]["id"] | 0;
  s.spool_weight = spoolTare(spool);
  s.from_cache   = false;
  spoolCacheSetBound(s.id, bound);
  spoolCacheSetRemaining(s.id, s.remaining);
  logSDf("link row: spool %d read fresh, bound=%d (%lu ms)", s.id, bound ? 1 : 0, took);
  return LINK_ROW_OK;
}

// ============================================================
//  SPOOLMAN: SAVE TAG UUID (extra.tag)
// ============================================================
// Tears down every screen of the link flow and frees the PSRAM spool list.
// Both the successful and the aborted path need exactly this.
static void closeLinkOverlays() {
  releaseScreen(&scr_link_entry);
  // Through its own close: that one also clears id_input_open and the two
  // labels. Deleting the numpad by hand left the flag standing, and every
  // tag lookup in appLoop() stands aside while it is set - a backend switch
  // from the web page with the numpad open meant no tag was looked up again
  // until somebody happened to reach the main screen.
  closeIdInputPopup();
  releaseScreen(&scr_link_warn_a);
  releaseScreen(&scr_link_warn_b);
  releaseScreen(&scr_link_vendor);
  releaseScreen(&scr_link_mat);
  releaseScreen(&scr_link_mat_sub);
  releaseScreen(&scr_link_spools);
  releaseScreen(&scr_link_list);
  linkSpoolsFree();
}

// ============================================================
//  LINK FLOW: COMPLETE LINKING
//  PATCH + update main screen
// ============================================================
// Set at the end of a link, picked up on the next pass. Not built there and
// then: doLinkPatch() is reached from LVGL callbacks as well as from this
// handler, and an overlay must never be built out of the callback of the one
// it covers.
static int tagwrite_after_link_id = 0;
// The format that question writes: the setting, or Creality CFS for a blank
// MIFARE tag (see armLinkFollowUps()).
static uint8_t tagwrite_after_link_fmt = 0;
// For a Creality tag that was linked: compare it with the spool before asking
// (the answer decides between "update", "overwrite" and no question at all).
static bool tagwrite_after_link_check = false;

// Same idea for the second tag question, and picked up in the same handler -
// but only once the tag write above is out of the way, or the two would fight
// over the screen and over the tag on the reader.
static int secondtag_after_link_id = 0;

// Set while linkAdditionalTag() is running. It marks the write as an addition
// rather than a binding, and it keeps doLinkPatch() from arming the question
// that led here - a link made in answer to the question must not ask it again.
static bool s_additional_link = false;

// A link that Spoolman refused because the tag is on another spool. Offered
// as a move rather than left at a red line in the status bar: the line is
// repainted by the NFC poll a moment later, and a tag on the wrong spool is
// something the user can decide about.
static lv_obj_t *scr_tag_move        = nullptr;
static bool      tagmove_ask_pending   = false;
static bool      tagmove_close_pending = false;
static bool      tagmove_yes_pending   = false;
static int       s_move_spool_id   = 0;      // where the tag should go
static int       s_move_from_id    = 0;      // where Spoolman says it is
static bool      s_move_is_bambu   = false;
static bool      s_move_additional = false;  // it was the second tag
static char      s_move_uid[40]    = "";

// The spool a moved tag left behind, offered for archiving once the move is
// through. The check reads the backend's stored remaining weight, never the
// pad, so a refill already on the pad says nothing about the old spool.
static lv_obj_t *scr_archive_left        = nullptr;
static bool      archive_left_pending    = false;
static bool      archive_left_close      = false;
static bool      archive_left_yes        = false;
static int       archive_left_id         = 0;
static bool      archive_left_empty      = false;   // "is empty" vs "also archive?"

// What the popup shows of each spool: id, vendor, material, name, and the
// colour as a swatch. Fetched when the question is about to be asked, so the
// user decides between two spools they can recognise, not between two ids.
struct SpoolSummary { char text[72]; char color[SPOOL_COLOR_HEX_MAX]; };
static SpoolSummary s_move_from_sum, s_move_to_sum;

static void fetchSpoolSummary(int spool_id, SpoolSummary &out) {
  snprintf(out.text, sizeof(out.text), "#%d", spool_id);
  out.color[0] = '\0';
  if (!wifi_ok || spool_id <= 0) return;
  SpiRamAllocator psram_alloc;
  JsonDocument doc(&psram_alloc);
  DeserializationError err = DeserializationError::Ok;
  if (backendGetSpoolJson(cfg_spoolman_base, spool_id, doc, 5000, &err) != 200 || err) return;
  JsonVariant f = doc["filament"];
  const char* vendor   = f["vendor"]["name"] | "";
  const char* material = f["material"]       | "";
  const char* name     = f["name"]           | "";
  const char* color    = f["color_hex"]      | "";
  char joined[64]; joinMaterialName(material, name, joined, sizeof(joined));
  char line[160]; snprintf(line, sizeof(line), "#%d  %s  %s", spool_id, vendor, joined);
  utf8Cut(line, sizeof(out.text) - 1, out.text, sizeof(out.text));
  snprintf(out.color, sizeof(out.color), "%s", color);
}

// One spool of the move question: caption column, swatch, words.
static void moveRow(lv_obj_t *box, int y, StringID caption_id, const SpoolSummary &sum, int value_x) {
  lv_obj_t *cap = lv_label_create(box);
  { char cb[24]; copyT(cb, sizeof(cb), caption_id);
    lv_label_set_text(cap, cb); }
  lv_obj_set_style_text_color(cap, lv_color_hex(UI_COL_INK_SOFT), 0);
  lv_obj_set_style_text_font(cap, &lv_font_montserrat_ext_14, 0);
  lv_obj_set_pos(cap, 20, y + 2);
  int x = value_x;
  if (sum.color[0]) {
    lv_obj_t *sw = lv_obj_create(box);
    lv_obj_remove_style_all(sw);
    lv_obj_set_size(sw, 18, 18);
    lv_obj_set_pos(sw, x, y + 1);
    lv_obj_set_style_radius(sw, 4, 0);
    swatchPaintHex(sw, sum.color);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sw, 1, 0);
    lv_obj_set_style_border_color(sw, lv_color_hex(UI_COL_CAPTION), 0);
    lv_obj_clear_flag(sw, LV_OBJ_FLAG_CLICKABLE);
    x += 26;
  }
  lv_obj_t *l = lv_label_create(box);
  lv_label_set_text(l, sum.text);
  lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_16, 0);
  labelDotLine(l, 400 - 20 - x);
  lv_obj_set_pos(l, x, y);
}

// Set when a lookup that stood at "not in Spoolman" resolves without the
// scale having linked anything: somebody bound the tag from outside. The loop
// re-reads the tag; once that has found the spool, the follow-ups a link from
// the scale gets are armed. Expires when the tag leaves or nothing comes.
static unsigned long s_remote_link_ms = 0;
#define REMOTE_LINK_EXPECT_MS  20000UL

bool isSpoolFlowTagMoveOpen() { return scr_tag_move != nullptr; }
bool isSpoolFlowArchiveLeftOpen() { return scr_archive_left != nullptr; }

void spoolFlowExpectRemoteLink() {
  s_remote_link_ms = millis() ? millis() : 1;
}

void spoolFlowAskSecondTag(int spool_id) {
  if (spool_id > 0 && g_tag2_ask && backendCanHoldSecondTag())
    secondtag_after_link_id = spool_id;
}

// Raised when the link went into the default field because the selected source
// is not on this server. Shown once, and only when the screen is free - an
// overlay must not be built out of the callback the link came from.
static bool nativemissing_pending = false;

// Whether the last doLinkPatch() actually wrote. It has no return value and
// three ways out, and linkAdditionalTag() must not report success over an
// error message doLinkPatch() has just put on the screen.
static bool s_last_link_ok = false;

// What comes after a link, whichever way it was made: the tag write question
// and the second tag question. Called by doLinkPatch() for a link from the
// scale, and from the loop for one that arrived from outside - Spoolman's own
// web page binding the tag that lies on the reader.
// The tag just linked is a 4 byte MIFARE tag that nothing could read: not
// recorded as Creality or Bambu, and not decoded as anything this time either.
// A CFS tag erased by the scale counts too: it keeps Creality's key but its
// sector is empty, and the tag view offers it the write as well. Without it,
// such a tag linked as the second tag of a spool was never written (18.11.2026).
static bool blankMifareCandidate() {
  if (strlen(g_tag.uid_str) != 11) return false;
  unsigned b[4];
  if (sscanf(g_tag.uid_str, "%2x:%2x:%2x:%2x", &b[0], &b[1], &b[2], &b[3]) != 4) return false;
  uint8_t uid[4] = {(uint8_t)b[0], (uint8_t)b[1], (uint8_t)b[2], (uint8_t)b[3]};
  const TagFamily fam = tagFamilyGet(uid);
  if (fam == TAG_FAMILY_BAMBU) return false;
  if (fam == TAG_FAMILY_CREALITY && !crealityTagEmpty(uid)) return false;
  // g_tag can still describe the tag read before (the link entry copies only
  // the UID over), so its decoder counts only when it is about this UID.
  if (memcmp(g_tag.uid, uid, 4) == 0 && g_tag.decoder[0]) return false;
  return true;
}

// The tag just linked is the Creality tag the poll read: same UID, decoded.
static bool linkedCrealityTag() {
  if (strlen(g_tag.uid_str) != 11 || strcmp(g_tag.decoder, "Creality") != 0) return false;
  unsigned b[4];
  if (sscanf(g_tag.uid_str, "%2x:%2x:%2x:%2x", &b[0], &b[1], &b[2], &b[3]) != 4) return false;
  const uint8_t uid[4] = {(uint8_t)b[0], (uint8_t)b[1], (uint8_t)b[2], (uint8_t)b[3]};
  return memcmp(g_tag.uid, uid, 4) == 0;
}

static void armLinkFollowUps(int spool_id, bool is_bambu) {
  // The spool is known and an NTAG is lying on the reader, so its data could go
  // onto the tag as well. Four things have to hold before that is worth
  // asking about:
  //
  //  - the user asked for the question at all. It used to appear after every
  //    link in every backend mode, which is the complaint this switch answers.
  //  - the tag can be written. Bambu tags are read only and MIFARE is not ours
  //    to write, both ruled out by the same test the tag page uses.
  //  - the record fits. An NTAG213 holds 144 bytes and an OpenSpool record
  //    needs around 190, so on those tags the question could only ever end in
  //    "OpenSpool needs 176 bytes, this tag holds 144". Asked in bytes rather
  //    than by tag type, so a tag reporting its size honestly decides for
  //    itself. A tag that reports nothing at all (0) is not ruled out - the
  //    write says what happened either way.
  //  - it is no maker's TigerTag: linking it needed no write, and writing
  //    would cost its signature (tag_tiger.h).
  if (g_tagwrite_mode != TAGWRITE_OFF && !is_bambu && tagIsWritableNtag() &&
      !tagOnReaderIsMakersTiger()) {
    const uint16_t have = tagCachedBytes();
    const bool fits = tagFormatFitsBytes(g_tagwrite_fmt, have);
    if (fits) {
      tagwrite_after_link_id  = spool_id;
      tagwrite_after_link_fmt = g_tagwrite_fmt;
      tagwrite_after_link_check = false;
    }
    else logSDf("Tag write: not asking, %u bytes on the tag is too small for %s",
                (unsigned)have, tagFormatLabel(g_tagwrite_fmt));
  } else if (g_creality_tags && !is_bambu && blankMifareCandidate()) {
    // A 4 byte MIFARE tag that is neither Creality nor Bambu, linked while
    // Creality tags are on: most likely a blank sticker on a third party
    // spool, which the CFS can read once it carries Creality's record. Asked
    // whatever the write setting says, since that setting is about NTAG
    // records; mifareWrite() checks for itself that the tag is blank
    // and leaves anything else alone.
    logSDf("Tag write: %s may be a blank MIFARE tag, offering Creality CFS",
           g_tag.uid_str);
    tagwrite_after_link_id  = spool_id;
    tagwrite_after_link_fmt = TAG_FMT_CREALITY;
    tagwrite_after_link_check = false;
  } else if (g_creality_tags && !is_bambu && linkedCrealityTag()) {
    // A Creality tag bound to a spool: when the tag describes another
    // filament - an original tag on a refilled spool, or a tag of ours whose
    // spool was changed - the next pass offers to write the spool's data.
    tagwrite_after_link_id    = spool_id;
    tagwrite_after_link_fmt   = TAG_FMT_CREALITY;
    tagwrite_after_link_check = true;
  }

  // The tag on the other flange, once the write above has settled. Three
  // conditions, and the order is the cheap ones first: the user asked for the
  // question, this is not itself the answer to one, and the server can hold a
  // further tag at all - that last one may probe, which is why it runs here in
  // the loop rather than where the settings row is drawn.
  if (g_tag2_ask && !s_additional_link && backendCanHoldSecondTag())
    secondtag_after_link_id = spool_id;

}

// The UID the link was started for, kept while the user picks a spool. The
// tag display, and link_tag_uid with it, is cleared a few seconds after the
// tag stops answering, and a 4 byte tag that refused a key can stop answering
// while it still lies on the pad: on 13.10.2026 every link of a blank MIFARE
// tag ended in "no tag UID". The user chose the spool for the tag that was
// there when they pressed Link, so that is the one bound.
static char s_link_uid_hold[24] = "";

void doLinkPatch(int spool_id, bool is_bambu) {
  // Creality tags only: the weak 4 byte tags this is for are read only with
  // them on, and with them off a link behaves exactly as before.
  if (g_creality_tags && !is_bambu && !link_tag_uid[0] && s_link_uid_hold[0]) {
    logSDf("Link: %s dropped off the reader while the spool was picked, linking it anyway",
           s_link_uid_hold);
    snprintf(link_tag_uid, sizeof(link_tag_uid), "%s", s_link_uid_hold);
  }
  s_link_uid_hold[0] = '\0';
  doLinkPatchUid(spool_id, is_bambu, is_bambu ? g_tag.tray_uuid : link_tag_uid);
}

// The link itself, for a link from the scale and for the end of a copy: the
// write with its conflict and network answers, the index, the screen, and the
// follow-ups (tag write, second tag). A copy used to write the tag on its own
// and skipped every one of those. True when the tag was written.
bool doLinkPatchUid(int spool_id, bool is_bambu, const char* link_uuid) {
  crumbSet("link patch");
  Serial.printf("doLinkPatch: ID=%d uuid='%s'\n", spool_id, link_uuid ? link_uuid : "");

  // Linking without a UID must never reach patchSpoolTag. An empty value is
  // the unlink signal there: FilaMan is sent rfid_uid null, Spoolman an empty
  // extra.tag, and both answer 200. The screen afterwards reloads the spool
  // by id, so it looks linked while the tag field is in fact empty.
  //
  // The UID comes from a buffer that is cleared whenever the tag display is
  // reset, so it can legitimately be gone by the time the user finishes
  // picking a spool. That is a failed link, not an unlink.
  s_last_link_ok = false;
  if (!link_uuid || !link_uuid[0]) {
    logSDf("LINK ABORT: no tag UID for spool %d (bambu=%d)", spool_id, is_bambu ? 1 : 0);
    Serial.println("doLinkPatch: aborted, no tag UID");
    statusMessageShow(T(STR_LINK_NO_TAG), UI_COL_BAD_TEXT);
    closeLinkOverlays();
    return false;
  }

  // The bolt on the one door every write goes through. A row out of the cache
  // holds no tag values, and linkTargetValues() below would hand that on as
  // "unbound": a spool with two UIDs would come out with one. Every way here
  // has read the row already - the tap on it, the numpad - so this should
  // never find anything. If it does, it reads the spool itself rather than
  // refuse, and the line in the log says that a way around the refresh exists.
  //
  // Not for a further tag: its spool is not picked from a list, and it is
  // bound by the first tag on purpose. A row left from an earlier list read
  // that as "bound meanwhile" and turned the second tag away (26.09.2026).
  for (int i = 0; i < link_spool_count && !s_additional_link; i++) {
    if (link_spools[i].id != spool_id || !link_spools[i].from_cache) continue;
    logSDf("link patch: row of spool %d still cached, refreshed late", spool_id);
    const LinkRowRefresh r = linkRefreshRow(i);
    if (r != LINK_ROW_OK) {
      logSDf("LINK ABORT: spool %d could not be read before the write (%d)", spool_id, (int)r);
      statusMessageShow(T(r == LINK_ROW_NETWORK ? STR_LINK_NO_CONNECTION : STR_LIST_SPOOL_CHANGED),
                        UI_COL_BAD_TEXT);
      closeLinkOverlays();
      return false;
    }
    break;
  }

  // Both stores go along: the list is appended to when there is one, and the
  // tag field's UID becomes the list's first entry when there is not. Null for
  // an unbound spool, and for every spool at all while the switch is off.
  // A Bambu link carries the tray uuid, except for a further chip that is
  // linked by its UID (linkAdditionalTag): the format has to come along then.
  const bool bambu_chip_uid = is_bambu && !tagIsBambu(link_uuid);
  if (!patchSpoolTag(spool_id, link_uuid, linkTargetValues(spool_id),
                     s_additional_link, bambu_chip_uid)) {
    // Nothing was written - the list was full, or the request failed. Saying
    // nothing here would look like a successful link right up to the next scan.
    logSDf("LINK ABORT: tag field of spool %d not written", spool_id);
    char buf[48];
    // Spoolman refuses a UID that another spool holds and says which one.
    // Naming it is the difference between "that did not work" and something
    // the user can act on - and the move question below is the acting.
    if (sm_tag_conflict_spool > 0) {
      snprintf(buf, sizeof(buf), T(STR_TAG_ON_OTHER_SPOOL), sm_tag_conflict_spool);
      if (sm_tag_conflict_spool != spool_id) {
        s_move_spool_id   = spool_id;
        s_move_from_id    = sm_tag_conflict_spool;
        s_move_is_bambu   = is_bambu;
        s_move_additional = s_additional_link;
        snprintf(s_move_uid, sizeof(s_move_uid), "%s", link_uuid);
        tagmove_ask_pending = true;
      }
      sm_tag_conflict_spool = 0;
    } else if (sm_tag_conflict_filament > 0) {
      // Spoolman 0.27 binds tags to filaments too. Such a tag cannot be moved
      // from here, but naming the filament says where to look.
      snprintf(buf, sizeof(buf), T(STR_TAG_ON_FILAMENT), sm_tag_conflict_filament);
      sm_tag_conflict_filament = 0;
    } else if (tagBindingFailedOnNetwork()) {
      // The server never answered. "Not added" sent people looking for a
      // fault in the spool or the tag, when the link simply has to be retried.
      copyT(buf, sizeof(buf), STR_LINK_NO_CONNECTION);
    } else {
      copyT(buf, sizeof(buf), STR_CU_NOT_WRITTEN);
    }
    buf[sizeof(buf) - 1] = '\0';
    statusMessageShow(buf, UI_COL_BAD_TEXT);
    closeLinkOverlays();
    return false;
  }

  // Asked before the reload below, because the answer to it is already in.
  if (patchSpoolTagTakeNativeMissing()) nativemissing_pending = true;

  // The next list comes out of the cache, and this spool is no longer free.
  // Not for Spoolman's own tag relation: spoolHasAnyTag() does not see it, so
  // a downloaded list keeps offering such a spool, and the cache has to say
  // what a download would say - no more and no less.
  if (!tagFieldSelected().is_native) spoolCacheSetBound(spool_id, true);

  // And the uid index learns the tag it has just watched being bound. The
  // searches find it from now on, but the index must not be what calls it
  // unknown on the day one of them says no by mistake.
  {
    const char* linked[3] = { link_uuid, tagNativeUid(link_uuid), g_tag.uid_str };
    uidIndexNote(linked, 3);
  }

  closeLinkOverlays();

  // Re-query Spoolman - use single-spool endpoint since we know the ID
  link_popup_dismissed = false;
  if (is_bambu) {
    tagLookupForget();
    querySpoolmanById(spool_id);
  } else {
    strncpy(g_tag.uid_str, link_tag_uid, sizeof(g_tag.uid_str)-1);
    g_tag.uid_str[sizeof(g_tag.uid_str)-1] = '\0';
    strncpy(g_tag.tray_uuid, link_tag_uid, sizeof(g_tag.tray_uuid)-1);
    g_tag.tray_uuid[sizeof(g_tag.tray_uuid)-1] = '\0';
    tagLookupForget();
    querySpoolmanById(spool_id);
  }

  armLinkFollowUps(spool_id, is_bambu);

  s_last_link_ok = true;
  Serial.printf("Linking complete! ID=%d\n", spool_id);
  return true;
}

void linkAdditionalTag(int spool_id, const char* uid, bool bambu_chip) {
  if (spool_id <= 0 || !uid || !uid[0]) return;

  // The source doLinkPatch() reads: a Bambu chip read as far as its tray uuid
  // has the 32 characters in g_tag, while a second NTAG cleared the field
  // when it was seen.
  const bool tray_read = tagIsBambu(g_tag.tray_uuid);
  // A chip that opened with the Bambu keys is a Bambu chip without its tray
  // uuid too. Waiting for that read linked it as a plain tag (06.11.2026,
  // spool 40) - and its UID is all that gets stored for it.
  const bool by_uid = bambu_chip && !tray_read;
  const bool is_bambu = tray_read || by_uid;

  strncpy(link_tag_uid, uid, sizeof(link_tag_uid) - 1);
  link_tag_uid[sizeof(link_tag_uid) - 1] = '\0';
  logSDf("TAG2: linking '%s' to spool %d (bambu=%d%s)", uid, spool_id, is_bambu ? 1 : 0,
         by_uid ? ", by its UID" : "");

  s_additional_link = true;
  if (by_uid) doLinkPatchUid(spool_id, true, link_tag_uid);
  else        doLinkPatch(spool_id, is_bambu);
  s_additional_link = false;

  if (!s_last_link_ok) {
    // doLinkPatch put the reason on the status line, which the NFC poll
    // repaints a moment later. A conflict opens the move question instead;
    // everything else is said in a modal, or it was never seen.
    if (!tagmove_ask_pending) showInfoPopup(STR_TAG2_FAILED, STR_CU_NOT_WRITTEN, INFO_WARN);
    secondTagLinked(false);
    return;
  }
  secondTagLinked(true);

  // The chip that is now on the reader belongs in the field an MMU gate reads
  // as well. querySpoolmanById() above refreshed sm_hw_uid_value but does not
  // write, and waiting for the next placement would leave the spool answering
  // at one gate only. Free while the switch is off, which it checks first.
  // A chip linked by its UID has no tray uuid in g_tag to name it by.
  syncHwUidField(spool_id, by_uid ? link_tag_uid : g_tag.tray_uuid);

  if (lbl_status) {
    char buf[48];
    copyT(buf, sizeof(buf), STR_TAG2_LINKED);
    lv_label_set_text(lbl_status, buf);
    lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_COL_GOOD), 0);
  }
  // Said in a modal as well, because that status line is repainted by the
  // NFC poll on the next pass and the link had no visible outcome. Not when a
  // tag write follows: that ends in a result popup of its own, and two in a
  // row would be one too many.
  if (tagwrite_after_link_id == 0)
    showInfoPopup(STR_TAG2_LINKED, STR_TAG2_LINKED_INFO, INFO_DONE);
}

// ------------------------------------------------------------------
//  Moving a tag another spool holds
// ------------------------------------------------------------------
static void showTagMovePopup() {
  releaseScreen(&scr_tag_move);
  scr_tag_move = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_tag_move, 480, 320);
  lv_obj_set_pos(scr_tag_move, 0, 0);
  lv_obj_set_style_bg_color(scr_tag_move, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(scr_tag_move, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(scr_tag_move, 0, 0);
  lv_obj_set_style_radius(scr_tag_move, 0, 0);
  lv_obj_set_style_pad_all(scr_tag_move, 0, 0);
  lv_obj_clear_flag(scr_tag_move, LV_OBJ_FLAG_SCROLLABLE);

  // The house measurements of the tag write question, so the two read as
  // the same kind of thing.
  const int box_w = 400, box_h = 260, btn_w = 170, btn_h = 56;
  lv_obj_t *box = lv_obj_create(scr_tag_move);
  lv_obj_set_size(box, box_w, box_h);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *icon = lv_label_create(box);
  lv_label_set_text(icon, LV_SYMBOL_WARNING);
  lv_obj_set_style_text_color(icon, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_ext_24, 0);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 14);

  lv_obj_t *lbl_q = lv_label_create(box);
  { char qb[64]; snprintf(qb, sizeof(qb), T(STR_TAG_ON_OTHER_SPOOL), s_move_from_id);
    lv_label_set_text(lbl_q, qb); }
  lv_obj_set_style_text_color(lbl_q, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(lbl_q, &lv_font_montserrat_ext_20, 0);
  lv_obj_set_style_text_align(lbl_q, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_q, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_q, box_w - 40);
  lv_obj_align(lbl_q, LV_ALIGN_TOP_MID, 0, 52);

  // The two spools, so the decision is between things the user recognises.
  // The spools start past the longer caption: a fixed 104 px put "Umhängen
  // zu:" under the swatch, and French "Déplacer vers :" is longer still.
  const lv_font_t *cap_font = &lv_font_montserrat_ext_14;
  const int value_x = 20 + 8 + LV_MAX(uiTextWidth(T(STR_TAGMOVE_FROM), cap_font),
                                      uiTextWidth(T(STR_TAGMOVE_TO), cap_font));
  moveRow(box, 96,  STR_TAGMOVE_FROM, s_move_from_sum, value_x);
  moveRow(box, 124, STR_TAGMOVE_TO,   s_move_to_sum,   value_x);

  lv_obj_t *lbl_hint = lv_label_create(box);
  { char hb[64]; snprintf(hb, sizeof(hb), T(STR_TAGMOVE_HINT), s_move_from_id);
    lv_label_set_text(lbl_hint, hb); }
  lv_obj_set_style_text_color(lbl_hint, lv_color_hex(UI_COL_INK_SOFT), 0);
  lv_obj_set_style_text_font(lbl_hint, &lv_font_montserrat_ext_14, 0);
  lv_obj_set_style_text_align(lbl_hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(lbl_hint, box_w - 40);
  lv_obj_align(lbl_hint, LV_ALIGN_TOP_MID, 0, 158);

  lv_obj_t *btn_ok = lv_btn_create(box);
  lv_obj_set_size(btn_ok, btn_w, btn_h);
  lv_obj_set_pos(btn_ok, 12, box_h - btn_h - 18);
  lv_obj_set_style_radius(btn_ok, 8, 0);
  lv_obj_add_event_cb(btn_ok, [](lv_event_t *e) {
    // Flags only: the move costs two requests, and this button sits on the
    // popup that has to go first.
    tagmove_yes_pending   = true;
    tagmove_close_pending = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_ok = lv_label_create(btn_ok);
  { char bb[32]; copyT(bb, sizeof(bb), STR_TAGMOVE_BTN); lv_label_set_text(lbl_ok, bb); }
  lv_obj_set_style_text_font(lbl_ok, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_ok);
  uiBtnRole(btn_ok, BTN_CONFIRM);

  lv_obj_t *btn_no = lv_btn_create(box);
  lv_obj_set_size(btn_no, btn_w, btn_h);
  lv_obj_set_pos(btn_no, box_w - btn_w - 12, box_h - btn_h - 18);
  lv_obj_set_style_radius(btn_no, 8, 0);
  lv_obj_set_style_shadow_width(btn_no, 0, 0);
  lv_obj_add_event_cb(btn_no, [](lv_event_t *e) {
    tagmove_close_pending = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_no = lv_label_create(btn_no);
  { char cb[32]; copyT(cb, sizeof(cb), STR_CANCEL); lv_label_set_text(lbl_no, cb); }
  lv_obj_set_style_text_font(lbl_no, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_no);
  styleLeaveButton(btn_no);

  logSDf("SHOW: TagMovePopup tag '%s' from spool %d to %d", s_move_uid,
         s_move_from_id, s_move_spool_id);
}

// Takes the tag off the spool that holds it and runs the link again. On the
// loop task: two requests.
static void runTagMove() {
  const char* native_uid = tagNativeUid(s_move_uid);
  const int code = serverReachNote(backendUnlinkTag(cfg_spoolman_base, s_move_from_id, native_uid, 8000), true);
  logSDf("TAG MOVE: '%s' off spool %d HTTP %d", native_uid, s_move_from_id, code);
  if (code < 200 || code >= 300) {
    showInfoPopup(STR_TAGMOVE_FAILED, STR_CU_NOT_WRITTEN, INFO_WARN);
    return;
  }
  if (s_move_additional) {
    linkAdditionalTag(s_move_spool_id, s_move_uid, s_move_is_bambu);
  } else {
    strncpy(link_tag_uid, s_move_uid, sizeof(link_tag_uid) - 1);
    link_tag_uid[sizeof(link_tag_uid) - 1] = '\0';
    doLinkPatch(s_move_spool_id, s_move_is_bambu);
  }
}

// ------------------------------------------------------------------
//  Archiving the spool a moved tag left behind (issue #121)
// ------------------------------------------------------------------

// What to offer for the spool a tag just moved off: 1 reads empty, 2 still
// holds filament (the "also archive" choice), 0 nothing. Read from the backend
// so a refill already on the pad says nothing about the spool left behind.
static int leftSpoolArchiveKind(int spool_id) {
  if (!wifi_ok || spool_id <= 0) return 0;
  // BSS, not the loop-task stack: the struct is 264 bytes and the loop task
  // has 16 kB, see spool_detail.h.
  static AmsSpoolDetail d;
  if (backendGetSpoolDetail(spool_id, d) != 200 || !d.found) return 0;
  return spoolArchiveOfferKind(d, g_empty_threshold_g);
}

// After a move succeeded, ask about the spool the tag came off. The popup
// itself is built on the next pass, like the move question before it.
static void offerArchiveLeftSpool() {
  const int kind = leftSpoolArchiveKind(s_move_from_id);
  if (kind == 0) return;
  archive_left_id      = s_move_from_id;
  archive_left_empty   = (kind == 1);
  archive_left_pending = true;
}

static void showArchiveLeftPopup() {
  releaseScreen(&scr_archive_left);
  scr_archive_left = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_archive_left, 480, 320);
  lv_obj_set_pos(scr_archive_left, 0, 0);
  lv_obj_set_style_bg_color(scr_archive_left, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(scr_archive_left, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(scr_archive_left, 0, 0);
  lv_obj_set_style_radius(scr_archive_left, 0, 0);
  lv_obj_set_style_pad_all(scr_archive_left, 0, 0);
  lv_obj_clear_flag(scr_archive_left, LV_OBJ_FLAG_SCROLLABLE);

  const int box_w = 400, box_h = archive_left_empty ? 210 : 240;
  const int btn_w = 170, btn_h = 56;
  lv_obj_t *box = lv_obj_create(scr_archive_left);
  lv_obj_set_size(box, box_w, box_h);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *icon = lv_label_create(box);
  lv_label_set_text(icon, LV_SYMBOL_TRASH);
  lv_obj_set_style_text_color(icon, lv_color_hex(UI_COL_ARCHIVE_TEXT), 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_ext_24, 0);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 14);

  lv_obj_t *lbl_q = lv_label_create(box);
  { char qb[96];
    snprintf(qb, sizeof(qb),
             T(archive_left_empty ? STR_ARCHIVE_LEFT_ASK : STR_ARCHIVE_LEFT_ALSO),
             archive_left_id);
    lv_label_set_text(lbl_q, qb); }
  lv_obj_set_style_text_color(lbl_q, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(lbl_q, &lv_font_montserrat_ext_18, 0);
  lv_obj_set_style_text_align(lbl_q, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_q, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_q, box_w - 40);
  lv_obj_align(lbl_q, LV_ALIGN_TOP_MID, 0, 54);

  if (!archive_left_empty) {
    lv_obj_t *lbl_h = lv_label_create(box);
    lv_label_set_text(lbl_h, T(STR_ARCHIVE_LEFT_HINT));
    lv_obj_set_style_text_color(lbl_h, lv_color_hex(UI_COL_INK_SOFT), 0);
    lv_obj_set_style_text_font(lbl_h, &lv_font_montserrat_ext_14, 0);
    lv_obj_set_style_text_align(lbl_h, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(lbl_h, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(lbl_h, box_w - 40);
    lv_obj_align(lbl_h, LV_ALIGN_TOP_MID, 0, 118);
  }

  const int btn_y = box_h - btn_h - 18;
  lv_obj_t *btn_yes = lv_btn_create(box);
  lv_obj_set_size(btn_yes, btn_w, btn_h);
  lv_obj_set_pos(btn_yes, 12, btn_y);
  lv_obj_set_style_radius(btn_yes, 8, 0);
  lv_obj_add_event_cb(btn_yes, [](lv_event_t *e) {
    archive_left_yes   = true;
    archive_left_close = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_yes = lv_label_create(btn_yes);
  { char bb[32]; copyT(bb, sizeof(bb), STR_WP_ARCHIVE); lv_label_set_text(lbl_yes, bb); }
  lv_obj_set_style_text_font(lbl_yes, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_yes);
  uiBtnRole(btn_yes, BTN_CONFIRM);

  lv_obj_t *btn_no = lv_btn_create(box);
  lv_obj_set_size(btn_no, btn_w, btn_h);
  lv_obj_set_pos(btn_no, box_w - btn_w - 12, btn_y);
  lv_obj_set_style_radius(btn_no, 8, 0);
  lv_obj_set_style_shadow_width(btn_no, 0, 0);
  lv_obj_add_event_cb(btn_no, [](lv_event_t *e) {
    archive_left_close = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_no = lv_label_create(btn_no);
  { char cb[32]; copyT(cb, sizeof(cb), STR_CANCEL); lv_label_set_text(lbl_no, cb); }
  lv_obj_set_style_text_font(lbl_no, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_no);
  styleLeaveButton(btn_no);

  logSDf("SHOW: ArchiveLeftPopup spool %d (%s)", archive_left_id,
         archive_left_empty ? "empty" : "still has filament");
}

// Archives the spool the tag moved off, straight through the backend. The spool
// is not on the pad, so patchArchiveSpool() - which works on sm_* - is not it.
static void runArchiveLeft() {
  const int id = archive_left_id;
  archive_left_id = 0;
  const int code = serverReachNote(backendPatchArchiveSpool(cfg_spoolman_base, id), true);
  logSDf("ARCHIVE LEFT: spool %d HTTP %d", id, code);
  const bool ok = backendWriteOk(code);
  if (ok) spoolCacheForget("spool archived, its tag moved on");
  char idbuf[12];
  snprintf(idbuf, sizeof(idbuf), "%d", id);
  showInfoPopupArg(STR_WP_ARCHIVE, ok ? STR_ARCHIVE_LEFT_DONE : STR_ARCHIVE_LEFT_FAILED,
                   idbuf, ok ? INFO_DONE : INFO_WARN);
}

// ============================================================
//  LINK FLOW: HELPER - create overlay base
// ============================================================
static lv_obj_t* buildLinkOverlay() {
  lv_obj_t *scr = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr, 480, 320);
  lv_obj_set_pos(scr, 0, 0);
  lv_obj_set_style_bg_color(scr, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(scr, 0, 0);
  lv_obj_set_style_radius(scr, 0, 0);
  lv_obj_set_style_pad_all(scr, 0, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

// ============================================================
//  LINK FLOW: WARNING POPUP A (spool already linked)
// ============================================================
void showWarnPopupA(int spool_id, const char* existing_tag, bool is_bambu,
                    const char* link_uuid, bool add_mode) {
  logSDf("SHOW: WarnPopupA spool=%d", spool_id);
  releaseScreen(&scr_link_warn_a);

  scr_link_warn_a = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_link_warn_a, 480, 320);
  lv_obj_set_pos(scr_link_warn_a, 0, 0);
  lv_obj_set_style_bg_color(scr_link_warn_a, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(scr_link_warn_a, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(scr_link_warn_a, 0, 0);
  lv_obj_set_style_radius(scr_link_warn_a, 0, 0);
  lv_obj_set_style_pad_all(scr_link_warn_a, 0, 0);
  lv_obj_clear_flag(scr_link_warn_a, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *box = lv_obj_create(scr_link_warn_a);
  lv_obj_set_size(box, 440, 262);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  // Warning icon + title
  lv_obj_t *lbl_title = lv_label_create(box);
  lv_label_set_text(lbl_title, T(add_mode ? STR_WARN_A_ADD_TITLE : STR_WARN_A_TITLE));
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 16);

  // Separator line
  lv_obj_t *line = lv_obj_create(box);
  lv_obj_set_size(line, 420, 1);
  lv_obj_set_pos(line, 10, 42);
  lv_obj_set_style_bg_color(line, lv_color_hex(UI_COL_CAUTION_BG), 0);
  lv_obj_set_style_border_width(line, 0, 0);
  lv_obj_set_style_radius(line, 0, 0);
  lv_obj_set_style_pad_all(line, 0, 0);

  // ID + shortened tag
  char tag_short[14];
  snprintf(tag_short, sizeof(tag_short), "%.10s...", existing_tag);

  // Get material and name from link_spools
  const char* sm_mat  = "";
  const char* sm_name = "";
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id == spool_id) {
      sm_mat  = link_spools[i].material;
      sm_name = link_spools[i].name;
      break;
    }
  }
  char info_buf[96];
  if (add_mode) {
    // The UID list is too long to show and too dull to read. The count is what
    // the user needs in order to recognise the spool as one that is already
    // bound, and nothing is being replaced here anyway.
    const int n = cardUidsCount(existing_tag);
    if (sm_mat[0] || sm_name[0]) {
      snprintf(info_buf, sizeof(info_buf), T(STR_WARN_A_ADD_INFO),
        spool_id, sm_mat, sm_name, n);
    } else {
      snprintf(info_buf, sizeof(info_buf), T(STR_WARN_A_ADD_SHORT), spool_id, n);
    }
  } else if (sm_mat[0] || sm_name[0]) {
    snprintf(info_buf, sizeof(info_buf), T(STR_WARN_A_SPOOL_INFO),
      spool_id, sm_mat, sm_name, tag_short);
  } else {
    snprintf(info_buf, sizeof(info_buf), T(STR_WARN_A_SPOOL_SHORT), spool_id, tag_short);
  }
  lv_obj_t *lbl_info = lv_label_create(box);
  lv_label_set_text(lbl_info, info_buf);
  lv_obj_set_style_text_color(lbl_info, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(lbl_info, &lv_font_montserrat_ext_14, 0);
  lv_obj_set_style_text_align(lbl_info, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_info, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_info, 400);
  lv_obj_align(lbl_info, LV_ALIGN_TOP_MID, 0, 54);

  // Three buttons: link anyway / enter new ID / cancel
  // Button: link anyway
  // We pass spool_id and is_bambu via static captures (lambda workaround: user_data)
  static int  warn_a_spool_id = 0;
  static bool warn_a_is_bambu = false;
  warn_a_spool_id = spool_id;
  warn_a_is_bambu = is_bambu;

  lv_obj_t *btn_force = lv_btn_create(box);
  lv_obj_set_size(btn_force, 420, 44);
  lv_obj_set_pos(btn_force, 10, 114);
  // Adding is not the destructive act overwriting is, so it gets the calm
  // green of a normal confirmation rather than the warning amber.
  if (!add_mode) {
    lv_obj_set_style_bg_color(btn_force, lv_color_hex(UI_COL_CAUTION_BG), 0);
    lv_obj_set_style_bg_color(btn_force, lv_color_hex(UI_COL_CAUTION_BG_PRESSED), LV_STATE_PRESSED);
  }
  lv_obj_set_style_radius(btn_force, 8, 0);
  lv_obj_set_style_shadow_width(btn_force, 0, 0);
  lv_obj_set_style_border_width(btn_force, 0, 0);
  lv_obj_add_event_cb(btn_force, [](lv_event_t *e) {
    // Parked: the popup this button sits on and the numpad behind it are
    // taken down by the handler, then the PATCH runs from the loop.
    link_patch_id    = warn_a_spool_id;
    link_patch_bambu = warn_a_is_bambu;
    link_patch_pending = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_force = lv_label_create(btn_force);
  lv_label_set_text(lbl_force, T(add_mode ? STR_BTN_ADD_UID : STR_BTN_OVERWRITE));
  if (!add_mode) lv_obj_set_style_text_color(lbl_force, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_text_font(lbl_force, &lv_font_montserrat_ext_16, 0);
  lv_obj_center(lbl_force);
  if (add_mode) uiBtnRole(btn_force, BTN_CONFIRM);

  lv_obj_t *btn_retry = lv_btn_create(box);
  lv_obj_set_size(btn_retry, 420, 44);
  lv_obj_set_pos(btn_retry, 10, 166);  // 114+44+8
  lv_obj_set_style_bg_color(btn_retry, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_retry, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_retry, 8, 0);
  lv_obj_set_style_shadow_width(btn_retry, 0, 0);
  lv_obj_set_style_border_width(btn_retry, 1, 0);
  lv_obj_set_style_border_color(btn_retry, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_add_event_cb(btn_retry, [](lv_event_t *e) {
    logSD("BTN: WarnA -> retry IdInput (flag)");
    releaseScreen(&scr_link_warn_a);
    idPadRelease();
    link_id_input[0] = '\0';
    link_id_lookup_pending = 0;
    show_id_input_rebuild = true;  // loop rebuilds IdInputPopup safely
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_retry = lv_label_create(btn_retry);
  lv_label_set_text(lbl_retry, T(STR_ENTER_NEW_ID));
  lv_obj_set_style_text_color(lbl_retry, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(lbl_retry, &lv_font_montserrat_ext_16, 0);
  lv_obj_center(lbl_retry);

  lv_obj_t *btn_cancel = lv_btn_create(box);
  lv_obj_set_size(btn_cancel, 420, 36);
  lv_obj_set_pos(btn_cancel, 10, 218);  // 166+44+8
  lv_obj_set_style_radius(btn_cancel, 8, 0);
  lv_obj_set_style_shadow_width(btn_cancel, 0, 0);
  lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
    releaseScreen(&scr_link_warn_a);
    idPadRelease();
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
  lv_label_set_text(lbl_cancel, T(STR_CANCEL));
  lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_ext_14, 0);
  lv_obj_center(lbl_cancel);
  styleLeaveButton(btn_cancel);
}

// ============================================================
//  LINK FLOW: WARNING POPUP B (the tag does not match the spool)
//  Nur Flow A (Bambu), Pfad 1
// ============================================================
// What B is about: the verdict its rows show, and the question about a bound
// spool that still has to follow once the difference is accepted. That one
// used to come first and return, so a bound spool never reached this popup.
static TagSpoolVerdict s_warn_b_verdict;
static bool   s_warn_b_then_a = false;
static String s_warn_b_a_tag;
static bool   s_warn_b_a_add  = false;

// Where B's tag-against-spool rows start, and the room between the blocks.
#define WARN_B_ROWS_Y       52
#define WARN_B_ROWS_GAP     16
#define WARN_B_BTN_STEP     56
#define WARN_B_CANCEL_STEP  52
#define WARN_B_CANCEL_H     36
#define WARN_B_BOTTOM_PAD   10

void showWarnPopupB(int spool_id, bool is_bambu) {
  logSDf("SHOW: WarnPopupB spool=%d", spool_id);
  releaseScreen(&scr_link_warn_b);

  static int  warn_b_spool_id = 0;
  static bool warn_b_is_bambu = false;
  warn_b_spool_id = spool_id;
  warn_b_is_bambu = is_bambu;

  scr_link_warn_b = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_link_warn_b, 480, 320);
  lv_obj_set_pos(scr_link_warn_b, 0, 0);
  lv_obj_set_style_bg_color(scr_link_warn_b, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(scr_link_warn_b, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(scr_link_warn_b, 0, 0);
  lv_obj_set_style_radius(scr_link_warn_b, 0, 0);
  lv_obj_set_style_pad_all(scr_link_warn_b, 0, 0);
  lv_obj_clear_flag(scr_link_warn_b, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *box = lv_obj_create(scr_link_warn_b);
  lv_obj_set_size(box, 440, 260);   // grown to fit below, once the rows are in
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_BAD_TEXT), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl_title = lv_label_create(box);
  lv_label_set_text(lbl_title, T(STR_LINK_MISMATCH_TITLE));
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_BAD_TEXT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 16);

  lv_obj_t *line = lv_obj_create(box);
  lv_obj_set_size(line, 420, 1);
  lv_obj_set_pos(line, 10, 42);
  lv_obj_set_style_bg_color(line, lv_color_hex(UI_COL_BAD_BG), 0);
  lv_obj_set_style_border_width(line, 0, 0);
  lv_obj_set_style_radius(line, 0, 0);
  lv_obj_set_style_pad_all(line, 0, 0);

  // Tag and spool side by side. The spool's side comes from its row, which
  // linkIdLookupAndPatch() made from the document it just read.
  const UnlinkedSpool* row = nullptr;
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id == spool_id) { row = &link_spools[i]; break; }
  }
  const int rows_h = tagSpoolCompareRows(box, WARN_B_ROWS_Y, s_warn_b_verdict,
                                         row ? row->material : "", row ? row->color_hex : "",
                                         row ? row->vendor : "");
  const int force_y  = WARN_B_ROWS_Y + rows_h + WARN_B_ROWS_GAP;
  const int retry_y  = force_y + WARN_B_BTN_STEP;
  const int cancel_y = retry_y + WARN_B_CANCEL_STEP;
  lv_obj_set_height(box, cancel_y + WARN_B_CANCEL_H + WARN_B_BOTTOM_PAD);

  lv_obj_t *btn_force = lv_btn_create(box);
  lv_obj_set_size(btn_force, 420, 48);
  lv_obj_align(btn_force, LV_ALIGN_TOP_MID, 0, force_y);
  lv_obj_set_style_radius(btn_force, 8, 0);
  lv_obj_add_event_cb(btn_force, [](lv_event_t *e) {
    // A bound spool still gets its own question: this one accepted the
    // difference, that one decides between replacing and adding the tag.
    if (s_warn_b_then_a) {
      s_warn_b_then_a = false;
      releaseScreen(&scr_link_warn_b);
      showWarnPopupA(warn_b_spool_id, s_warn_b_a_tag.c_str(), warn_b_is_bambu, "",
                     s_warn_b_a_add);
      return;
    }
    link_patch_id    = warn_b_spool_id;
    link_patch_bambu = warn_b_is_bambu;
    link_patch_pending = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_force = lv_label_create(btn_force);
  lv_label_set_text(lbl_force, T(STR_BTN_LINK_ANYWAY));
  lv_obj_set_style_text_font(lbl_force, &lv_font_montserrat_ext_16, 0);
  lv_obj_center(lbl_force);
  uiBtnRole(btn_force, BTN_DANGER);

  lv_obj_t *btn_retry = lv_btn_create(box);
  lv_obj_set_size(btn_retry, 420, 44);
  lv_obj_align(btn_retry, LV_ALIGN_TOP_MID, 0, retry_y);
  lv_obj_set_style_bg_color(btn_retry, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_retry, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_retry, 8, 0);
  lv_obj_set_style_shadow_width(btn_retry, 0, 0);
  lv_obj_set_style_border_width(btn_retry, 1, 0);
  lv_obj_set_style_border_color(btn_retry, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_add_event_cb(btn_retry, [](lv_event_t *e) {
    // Same route as the retry on popup A: the loop rebuilds the numpad once
    // this popup is gone.
    releaseScreen(&scr_link_warn_b);
    idPadRelease();
    link_id_input[0] = '\0';
    link_id_lookup_pending = 0;
    show_id_input_rebuild = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_retry = lv_label_create(btn_retry);
  lv_label_set_text(lbl_retry, T(STR_ENTER_NEW_ID));
  lv_obj_set_style_text_color(lbl_retry, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(lbl_retry, &lv_font_montserrat_ext_16, 0);
  lv_obj_center(lbl_retry);

  lv_obj_t *btn_cancel = lv_btn_create(box);
  lv_obj_set_size(btn_cancel, 420, WARN_B_CANCEL_H);
  lv_obj_align(btn_cancel, LV_ALIGN_TOP_MID, 0, cancel_y);
  lv_obj_set_style_radius(btn_cancel, 8, 0);
  lv_obj_set_style_shadow_width(btn_cancel, 0, 0);
  lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
    releaseScreen(&scr_link_warn_b);
    idPadRelease();
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
  lv_label_set_text(lbl_cancel, T(STR_CANCEL));
  lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_ext_14, 0);
  lv_obj_center(lbl_cancel);
  styleLeaveButton(btn_cancel);
}

// ============================================================
//  LINK-FLOW: HTTP-LOOKUP + VERKNUEPFUNG (ausgelagert vom Lambda)
// ============================================================
void linkIdLookupAndPatch(int entered_id, bool is_bambu) {
  idPadSay(T(STR_LINK_CHECKING), false);
  lv_timer_handler();
  if (!wifi_ok) { idPadSay(T(STR_NO_WIFI), true); return; }

  // The ID path skips the list fetch, so it has to settle this for itself.
  link_cu_ok = tagFieldIsList() && g_card_uids_write &&
               backendHasExtraField(tagFieldKey());

  JsonDocument doc;
  DeserializationError err = DeserializationError::Ok;
  int code = serverReachNote(backendGetSpoolJson(cfg_spoolman_base, entered_id, doc, 5000, &err), true);
  // Before the "not found" below, which takes every negative code: a server
  // that never answered said nothing about the id.
  if (serverReachIsNetworkFailure(code)) {
    idPadSay(T(STR_NO_CONNECTION), true);
    return;
  }
  // Before "not found" too: -2 is a spool the server did send, as a document
  // the scale could not read, and the catch-all below swallowed it.
  if (code == -2) {
    idPadSay(T(STR_LINK_JSON_ERR), true);
    return;
  }
  if (code == 404 || code < 0) {
    idPadSay(T(STR_LINK_ID_NOT_FOUND), true);
    return;
  }
  if (code != 200) {
    char err[32]; snprintf(err, sizeof(err), T(STR_LINK_HTTP_ERR), code);
    idPadSay(err, true);
    return;
  }
  // Back or Cancel during the one LVGL pass above: the user left, so the
  // spool found meanwhile is not linked behind their back.
  if (!numPadOpen()) {
    logSDf("Link by id: pad left during the lookup of spool %d, dropped", entered_id);
    return;
  }
  // Found: the pad has said all it can, the warnings or the link take over.
  idPadRelease();
  id_input_open = false;

  String existing = "";
  if (!doc["extra"]["tag"].isNull()) {
    existing = doc["extra"]["tag"].as<String>();
    existing.replace("\"",""); existing.trim();
  }
  // A spool managed by SpoolLink has an empty tag field but is bound all the
  // same. Kept apart from the tag field, because which of the two is set
  // decides whether the warning offers to overwrite or to add.
  String existing_cu = "";
  if (!doc["extra"][CARD_UIDS_FIELD].isNull()) {
    existing_cu = doc["extra"][CARD_UIDS_FIELD].as<String>();
    existing_cu.replace("\"",""); existing_cu.trim();
  }

  bool found_in_list = false;
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id != entered_id) continue;
    found_in_list = true;
    // The row is already there, so nothing below appends one - and until the
    // list cache that was the end of it, because the row was seconds old and
    // held the spool's real tag values. A row out of the cache holds none.
    // Left like that, the warning below would count the UIDs in the fresh
    // document while doLinkPatch() reads this row through linkTargetValues(),
    // finds it empty, takes the spool for unbound and writes a new list over
    // the one it has. The document is in hand, so the row is made true here.
    if (link_spools[i].from_cache) {
      UnlinkedSpool &row = link_spools[i];
      linkFillTagValues(row, doc.as<JsonObjectConst>());
      row.remaining    = doc["remaining_weight"] | 0.0f;
      row.total        = doc["filament"]["weight"] | 0.0f;
      row.filament_id  = doc["filament"]["id"] | 0;
      row.spool_weight = spoolTare(doc);
      row.from_cache   = false;
      logSDf("link: row of spool %d read fresh behind the numpad", entered_id);
    }
    break;
  }
  // A hand entered ID is appended to the list so the rest of the flow can look
  // it up like any other spool. The list is either absent (no list loaded) or
  // allocated to an exact fit by the fetch functions, so it has to be grown
  // first - writing at link_spool_count without that was a heap overflow of one
  // UnlinkedSpool past the end of the block.
  if (!found_in_list && linkSpoolsEnsureCapacity(link_spool_count + 1)) {
    UnlinkedSpool &s = link_spools[link_spool_count];
    s.id = entered_id;
    s.from_cache = false;   // read from the server a moment ago
    // Typed in, not offered by the list, but judged as the list judges its
    // rows: the question behind the number compares the row with the tag
    // (showLinkConfirmPopup()), and without the article a spool the catalog's
    // article number vouches for came up as "does not match", while the
    // warning above (tagSpoolCompareTag()) found the same spool fine. Only in
    // the Bambu flow, as the list's linkArticleHit() only knows an article
    // there.
    {
      char tag_article[16];
      tagSpoolTagArticle(tag_article, sizeof(tag_article));
      const char* sp_article = doc["filament"]["article_number"] | "";
      s.article_hit = is_bambu && tag_article[0] && strcasecmp(tag_article, sp_article) == 0;
    }
    // Same rule as the list fetch: too long is stored as empty, never cut.
    linkFillTagValues(s, doc.as<JsonObjectConst>());
    String mat = doc["filament"]["material"] | String("");
    mat.trim(); strncpy(s.material, mat.c_str(), sizeof(s.material)-1);
    s.material[sizeof(s.material)-1] = '\0';
    String fname = doc["filament"]["name"] | String("?");
    fname.trim(); strncpy(s.name, fname.c_str(), sizeof(s.name)-1);
    s.name[sizeof(s.name)-1] = '\0';
    String vnd = doc["filament"]["vendor"]["name"] | String("");
    vnd.trim(); strncpy(s.vendor, vnd.c_str(), sizeof(s.vendor)-1);
    s.vendor[sizeof(s.vendor)-1] = '\0';
    String col = doc["filament"]["color_hex"] | String("");
    col.trim();
    if (col.length() > 0 && col[0] != '#') col = "#" + col;
    strncpy(s.color_hex, col.c_str(), sizeof(s.color_hex)-1);
    s.color_hex[sizeof(s.color_hex)-1] = '\0';
    // The four numbers the list fetch fills and this path used to leave alone.
    // link_spools[] comes from heap_caps_malloc, which does not zero, so a row
    // rendered afterwards showed whatever the block held before, and the copy
    // flow would have carried that straight into a new spool as its filament
    // id. Read from the same document as everything above.
    s.remaining    = doc["remaining_weight"] | 0.0f;
    s.total        = doc["filament"]["weight"] | 0.0f;
    s.filament_id  = doc["filament"]["id"] | 0;
    s.spool_weight = spoolTare(doc);
    link_spool_count++;
  }

  // While appending is possible neither store is being replaced, so both get
  // the friendlier "add one" variant - the tag field's UID moves into the list
  // and the new one joins it there. The list wins when both are set, because
  // that is the one being written.
  //
  // Without it the tag field wins instead: overwriting it is the destructive
  // case and has to be asked about first.
  bool   ask_a = true;
  String a_tag;
  bool   a_add = false;
  if (link_cu_ok && (existing_cu.length() > 0 || existing.length() > 0)) {
    a_tag = existing_cu.length() > 0 ? existing_cu : existing;
    a_add = true;
  } else if (existing.length() > 0) {
    a_tag = existing;
  } else if (existing_cu.length() > 0) {
    a_tag = existing_cu;
  } else {
    ask_a = false;
  }

  // The Bambu tag against the spool typed in, by the verdict every other link
  // uses. First, because a wrong spool is wrong whether it is bound or not;
  // the question about its tag follows from B once the difference is accepted.
  if (is_bambu && strlen(g_tag.tray_uuid) == 32) {
    s_warn_b_verdict = tagSpoolCompareTag(doc.as<JsonObjectConst>());
    if (s_warn_b_verdict.any()) {
      char why[32];
      tagSpoolVerdictText(s_warn_b_verdict, why, sizeof(why));
      logSDf("Link by id: spool %d does not match the tag (%s)", entered_id, why);
      s_warn_b_then_a = ask_a;
      s_warn_b_a_tag  = a_tag;
      s_warn_b_a_add  = a_add;
      showWarnPopupB(entered_id, is_bambu);
      return;
    }
  }
  if (ask_a) {
    showWarnPopupA(entered_id, a_tag.c_str(), is_bambu, "", a_add);
    return;
  }
  // A typed number can be a wrong number, so it gets the question a tap on the
  // list gets: which spool it is, and whether to link it. It went straight to
  // the link unless the spool was bound or did not match.
  for (int i = 0; i < link_spool_count; i++) {
    if (link_spools[i].id != entered_id) continue;
    link_flow_is_bambu = is_bambu;
    showLinkConfirmPopup(i);
    return;
  }
  logSDf("Link by id: no room for the row of spool %d, linked without asking", entered_id);
  doLinkPatch(entered_id, is_bambu);
}

// ============================================================
//  LINK-FLOW: ZIFFERNBLOCK (Pfad 1 - ID eingeben)
// ============================================================
// The ID pad's answer line: a lookup under way, or why it did not work.
// Nothing to say once the pad is gone.
static void idPadSay(const char *text, bool refusal) {
  if (id_input_open) numPadSetHint(text, refusal);
}

// The ID pad is the shared keypad; only this flow opens it while the flag
// stands, so closing it here closes nobody else's.
static void idPadRelease() {
  if (id_input_open) numPadClose();
}

static bool onIdDone(const char *text) {
  snprintf(link_id_input, sizeof(link_id_input), "%s", text);
  if (!text[0]) {
    idPadSay(T(STR_BTN_ENTER_ID), true);
    return false;
  }
  const int id = atoi(text);
  if (id <= 0) {
    idPadSay(T(STR_LINK_ID_NOT_FOUND), true);
    return false;
  }
  // HTTP and JSON do not belong in a callback: the loop asks the server.
  if (id_popup_is_copy) {
    if (!wifi_ok) {
      idPadSay(T(STR_LINK_NO_WIFI), true);
      return false;
    }
    copy_id_lookup_pending = id;
  } else {
    link_id_lookup_pending = id;
    link_id_lookup_is_bambu = id_popup_is_bambu;
  }
  idPadSay(T(STR_LINK_CHECKING), false);
  return false;   // open until the lookup answers
}

// Back and Cancel: the entry it was opened from shows again, the loop
// clears the flags.
static void onIdLeave() {
  lv_obj_t *entry = id_popup_is_copy ? scr_copy_entry : scr_link_entry;
  if (entry) lv_obj_clear_flag(entry, LV_OBJ_FLAG_HIDDEN);
  show_id_input_pending = true;
}

void showIdInputPopup(bool is_bambu, bool is_copy) {
  logSDf("SHOW: IdInputPopup bambu=%d copy=%d", (int)is_bambu, (int)is_copy);
  id_popup_is_bambu = is_bambu;
  id_popup_is_copy  = is_copy;
  // Which tag this is for, then where the id is found.
  char ctx[48];
  if (is_bambu) snprintf(ctx, sizeof(ctx), "Bambu  %s", g_tag.material[0] ? g_tag.material : "Tag");
  else if (copyTaglessActive()) copyT(ctx, sizeof(ctx), STR_CTX_NO_TAG);
  else          snprintf(ctx, sizeof(ctx), "UID: %.14s", link_tag_uid);
  char where[96];
  backendText(T(STR_ID_PAD_WHERE), where, sizeof(where));
  char hint[160];
  snprintf(hint, sizeof(hint), "%s\n%s", ctx, where);

  NumPadSpec spec = {};
  spec.title      = T(is_copy ? STR_ID_PAD_COPY_TITLE : STR_ID_PAD_LINK_TITLE);
  spec.hint       = hint;
  spec.unit       = "";
  spec.primary    = T(STR_IDPAD_SEARCH);
  spec.initial    = "";
  spec.max_chars  = ID_PAD_MAX_DIGITS;
  spec.help_title = -1;
  spec.on_done    = onIdDone;
  spec.on_leave   = onIdLeave;
  idPadRelease();
  showNumPad(spec);
  id_input_open = true;  // suppress NFC Spoolman query while the pad is open
}

void closeIdInputPopup() {
  idPadRelease();
  id_input_open = false;
  link_id_lookup_pending = 0;  // cancel any pending lookup when the pad closes
  copy_id_lookup_pending = 0;
}

// ============================================================
//  LINK-FLOW: FLOW B PFAD 2 - SPULEN-LISTE (Stufe 3)
// ============================================================
// Helper: adds a non-clickable info row at the bottom of a list when limit was hit
void addListMoreInfo(lv_obj_t* list, StringID str_id) {
  char buf[96];
  copyT(buf, sizeof(buf), str_id);
  addListMoreInfoText(list, buf);
}

void addListMoreInfoText(lv_obj_t* list, const char* text) {
  lv_obj_t *row = lv_obj_create(list);
  lv_obj_set_size(row, 452, 48);
  lv_obj_set_style_bg_color(row, lv_color_hex(UI_COL_AMBER_ROW), 0);
  lv_obj_set_style_radius(row, 6, 0);
  lv_obj_set_style_border_width(row, 1, 0);
  lv_obj_set_style_border_color(row, lv_color_hex(UI_COL_AMBER_LINE), 0);
  lv_obj_set_style_pad_all(row, 0, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t *lbl = lv_label_create(row);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_ext_12, 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl, 440);
  lv_obj_center(lbl);
}

// Whether a spool belongs in the filtered list. One function, because the
// count above the list and the rows in it used to decide separately and did
// not agree: the count skipped Bambu vendors in the non-Bambu flow while the
// rows kept them, so picking "Bambu Lab" from the vendor list produced a
// heading that said 0 over two rows. In the Bambu flow the count matched on
// material_prefix and the rows on g_tag.material, which drifted the same way.
static bool linkRowMatches(const UnlinkedSpool &s, const char* vendor_name,
                           const char* material_prefix, const char* material_full) {
  if (linkSpoolSkip(s)) return false;

  if (link_flow_is_bambu) {
    // The tag names its own vendor, so only Bambu spools can answer to it.
    if (strncasecmp(s.vendor, "Bambu", 5) != 0) return false;
    // The fetch already gave up on matching the material - applying the same
    // test again here would hide every row it just let through, and the list
    // would be empty despite the header counting them.
    if (link_material_ignored) return true;
    if (g_tag.material[0] && s.material[0]) {
      if (isSupportMaterial(g_tag.material)) {
        // Support tags: match Spoolman materials ending in "-S"
        if (!isSupportSpoolmanMat(s.material)) return false;
      } else {
        if (strncasecmp(s.material, g_tag.material, 3) != 0) return false;
        // Exclude support materials from non-support display
        if (isSupportSpoolmanMat(s.material)) return false;
      }
    }
    return true;
  }

  // Flow B: whatever the user picked in the vendor and material lists. Bambu
  // is a vendor like any other here - the tag is an NTAG and says nothing
  // about who made the filament.
  if (vendor_name[0] &&
      strncasecmp(s.vendor, vendor_name, strlen(vendor_name)) != 0) return false;
  if (material_prefix[0] &&
      strncasecmp(s.material, material_prefix, strlen(material_prefix)) != 0) return false;
  // Stage 3: full material name match (exact, case-insensitive)
  if (material_full && material_full[0] &&
      strcasecmp(s.material, material_full) != 0) return false;
  return true;
}

// LINK_LIST_H and LINK_STRIP_H stand in spool_flow_internal.h, the copy list
// has the same strip.
#define LINK_RELOAD_W      110
#define LINK_RELOAD_H       28

// The strip under a spool list that is kept in the cache: when it was loaded,
// how long ago, and a button that loads it again. For the link list and the
// copy list alike. `at` is 0 when the clock was not set at the time.
void listReloadStrip(lv_obj_t* scr, time_t at, uint32_t age_ms, lv_event_cb_t on_reload) {
  const int strip_y = 56 + LINK_LIST_H - LINK_STRIP_H;
  if (at) {
    struct tm ti;
    localtime_r(&at, &ti);
    // "<1" rather than "0": a list loaded seconds ago is not zero minutes old.
    char age[8];
    const unsigned long age_min = age_ms / 60000UL;
    if (age_min) snprintf(age, sizeof(age), "%lu", age_min);
    else         snprintf(age, sizeof(age), "<1");
    char as_of[48];
    snprintf(as_of, sizeof(as_of), T(STR_LIST_AS_OF), ti.tm_hour, ti.tm_min, age);
    lv_obj_t *lbl_as_of = lv_label_create(scr);
    lv_label_set_text(lbl_as_of, as_of);
    lv_obj_set_style_text_color(lbl_as_of, lv_color_hex(UI_COL_INK_SOFT), 0);
    lv_obj_set_style_text_font(lbl_as_of, UI_FONT_SMALL, 0);
    lv_obj_set_pos(lbl_as_of, 16, strip_y + (LINK_STRIP_H - 16) / 2);
  }

  lv_obj_t *btn_reload = lv_btn_create(scr);
  lv_obj_set_size(btn_reload, LINK_RELOAD_W, LINK_RELOAD_H);
  lv_obj_set_pos(btn_reload, 480 - 12 - LINK_RELOAD_W, strip_y + (LINK_STRIP_H - LINK_RELOAD_H) / 2);
  lv_obj_set_style_radius(btn_reload, UI_RADIUS_INPUT, 0);
  lv_obj_set_style_shadow_width(btn_reload, 0, 0);
  lv_obj_add_event_cb(btn_reload, on_reload, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_reload = lv_label_create(btn_reload);
  lv_label_set_text(lbl_reload, T(STR_LIST_RELOAD));
  lv_obj_set_style_text_font(lbl_reload, UI_FONT_SMALL, 0);
  lv_obj_center(lbl_reload);
  // Neither go-ahead nor a way out: the quiet outline of the alternative.
  uiBtnRole(btn_reload, BTN_NEUTRAL);
}


// The question in front of a link or a copy: this spool, yes or no. Opened by
// a row of the spool list. A function of its own rather than the body of the
// row's callback, so that it can be opened from the loop as well.
// A row of the picker chosen in copy mode: straight to the copy confirmation.
// It used to open the link question first ("create new spool?") and the copy
// confirmation only behind its yes - two questions for one decision. The
// first one was a guard against a scroll that ended as a tap on a row, which
// the touch driver no longer turns into a click (beta.33). Flags only: this
// runs from a row's event callback.
static void linkCopyConfirmFromRow(int cidx) {
  if (!link_spools || cidx < 0 || cidx >= link_spool_count) return;
  UnlinkedSpool &cs = link_spools[cidx];
  logSDf("CopyConfirm via list: spool_id=%d fid=%d spw=%.0f", cs.id, cs.filament_id, cs.spool_weight);
  copy_confirm_fid = cs.filament_id;
  copy_confirm_spool_id = cs.id;
  copy_confirm_remaining = cs.remaining;
  copy_confirm_initial = cs.total;
  copy_confirm_spool_w = cs.spool_weight;
  {
    char joined[96]; joinMaterialName(cs.material, cs.name, joined, sizeof(joined));
    char full[sizeof(joined) + sizeof(cs.vendor) + 4];
    snprintf(full, sizeof(full), "%s (%s)", joined, cs.vendor);
    utf8Cut(full, sizeof(copy_confirm_name) - 1, copy_confirm_name, sizeof(copy_confirm_name));
  }
  copyLookFromRow(copy_confirm_look, cs);
  copy_confirm_pending = true;
}

// What a tap on a row of the spool list leads to, once the row is true.
static void linkRowChosen(int idx) {
  if (copy_flow_via_list) linkCopyConfirmFromRow(idx);
  else                    showLinkConfirmPopup(idx);
}

// Where the tag-against-spool rows start in the link confirmation, right
// under the two lines of spool info, and the room kept under them.
#define LINK_CONFIRM_ROWS_Y    96
#define LINK_CONFIRM_ROWS_GAP   6
// The spool on its two lines, the same room the two wrapped lines had.
#define LINK_CONFIRM_ROW_W    400
#define LINK_CONFIRM_ROW_H     22
#define LINK_CONFIRM_NAME_Y    46
#define LINK_CONFIRM_WEIGHT_Y  70
#define LINK_CONFIRM_SWATCH    18
#define LINK_CONFIRM_SWATCH_GAP 8
// The house answer row: two equal buttons side by side, the answer first and
// the way out second. Placed inside the box's border.
#define LINK_CONFIRM_BOX_W    440
#define LINK_CONFIRM_BORDER     2
#define LINK_CONFIRM_BTN_Y    110
#define LINK_CONFIRM_BTN_GAP   12
#define LINK_CONFIRM_BTN_W    ((LINK_CONFIRM_BOX_W - 2 * LINK_CONFIRM_BORDER - 2 * UI_CARD_ROW_X - LINK_CONFIRM_BTN_GAP) / 2)
#define LINK_CONFIRM_BOX_H    (LINK_CONFIRM_BTN_Y + UI_POPUP_BTN_H + UI_CARD_ROW_X + 2 * LINK_CONFIRM_BORDER)

// A caption of the answer row: the popup's title size, and a long one such as
// "Trotzdem verknüpfen" wraps onto two lines instead of being cut.
static void linkConfirmCaption(lv_obj_t* lbl) {
  lv_obj_set_width(lbl, LINK_CONFIRM_BTN_W - 2 * UI_CARD_ROW_X);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(lbl, UI_FONT_TITLE, 0);
  lv_obj_center(lbl);
}

static void showLinkConfirmPopup(int idx) {
  if (idx < 0 || idx >= link_spool_count) return;
  UnlinkedSpool &s = link_spools[idx];

  // A Bambu tag says what is on the spool; the row says what the spool on
  // file is. When the list fell back to "without the material filter" every
  // row is some other filament, and a tap linked it without a word. The row
  // carries all the verdict needs, a row out of the cache included.
  TagSpoolVerdict verdict;
  if (link_flow_is_bambu && !copy_flow_via_list && strlen(g_tag.tray_uuid) == 32) {
    verdict = tagSpoolCompare(g_tag.material, g_tag.color_hex, s.material, s.name,
                              s.vendor, s.color_hex, s.article_hit);
  }
  const bool mismatch = verdict.any();
  if (mismatch) {
    char why[32];
    tagSpoolVerdictText(verdict, why, sizeof(why));
    logSDf("Link confirm: spool %d does not match the tag (%s)", s.id, why);
  }

  // Sicherheits-Popup (halbtransparentes Overlay)
  releaseScreen(&scr_link_confirm);
  lv_obj_t *popup = lv_obj_create(lv_scr_act());
  scr_link_confirm = popup;
  lv_obj_set_size(popup, 480, 320);
  lv_obj_set_pos(popup, 0, 0);
  lv_obj_set_style_bg_color(popup, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(popup, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(popup, 0, 0);
  lv_obj_set_style_radius(popup, 0, 0);
  lv_obj_set_style_pad_all(popup, 0, 0);
  lv_obj_clear_flag(popup, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *box = lv_obj_create(popup);
  lv_obj_set_size(box, LINK_CONFIRM_BOX_W, LINK_CONFIRM_BOX_H);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(mismatch ? UI_COL_BAD_TEXT : UI_COL_GOOD), 0);
  lv_obj_set_style_border_width(box, LINK_CONFIRM_BORDER, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl_q = lv_label_create(box);
  lv_label_set_text(lbl_q, copy_flow_via_list ? T(STR_COPY_CONFIRM_TITLE)
                         : mismatch           ? T(STR_LINK_MISMATCH_TITLE)
                                              : T(STR_CONFIRM_LINK));
  lv_obj_set_style_text_color(lbl_q, lv_color_hex(mismatch ? UI_COL_BAD_TEXT : UI_COL_GOOD), 0);
  lv_obj_set_style_text_font(lbl_q, &lv_font_montserrat_ext_18, 0);
  lv_obj_set_style_text_align(lbl_q, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_q, LV_ALIGN_TOP_MID, 0, 16);

  // The spool: its colour and name as one centred group, its weight below.
  lv_obj_t *row = lv_obj_create(box);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LINK_CONFIRM_ROW_W, LINK_CONFIRM_ROW_H);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, LINK_CONFIRM_NAME_Y);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, LINK_CONFIRM_SWATCH_GAP, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
  if (s.color_hex[0]) {
    lv_obj_t *sw = lv_obj_create(row);
    lv_obj_set_size(sw, LINK_CONFIRM_SWATCH, LINK_CONFIRM_SWATCH);
    lv_obj_set_style_radius(sw, 4, 0);
    lv_obj_set_style_border_width(sw, 1, 0);
    lv_obj_set_style_border_color(sw, lv_color_hex(UI_COL_POPUP_BORDER), 0);
    lv_obj_set_style_pad_all(sw, 0, 0);
    lv_obj_clear_flag(sw, LV_OBJ_FLAG_SCROLLABLE);
    swatchPaintHex(sw, s.color_hex);
  }
  char joined[64];
  joinMaterialName(s.material, s.name, joined, sizeof(joined));
  char name_line[80];
  snprintf(name_line, sizeof(name_line), "#%d  %s", s.id, joined);
  lv_obj_t *lbl_name = labelOneLine(row, name_line, &lv_font_montserrat_ext_16,
                                    LINK_CONFIRM_ROW_W - LINK_CONFIRM_SWATCH - LINK_CONFIRM_SWATCH_GAP);
  lv_obj_set_style_text_color(lbl_name, lv_color_hex(UI_COL_INK_2), 0);

  char weight_line[32];
  snprintf(weight_line, sizeof(weight_line), "%.0f g / %.0f g", s.remaining, s.total);
  lv_obj_t *lbl_info = lv_label_create(box);
  lv_label_set_text(lbl_info, weight_line);
  lv_obj_set_style_text_color(lbl_info, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(lbl_info, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(lbl_info, LV_ALIGN_TOP_MID, 0, LINK_CONFIRM_WEIGHT_Y);

  // The tag and the spool side by side, and the buttons below them move down
  // by as much. Built only when there is something to show.
  int extra = 0;
  if (mismatch) {
    extra = tagSpoolCompareRows(box, LINK_CONFIRM_ROWS_Y, verdict, s.material,
                                s.color_hex, s.vendor) + LINK_CONFIRM_ROWS_GAP;
    lv_obj_set_height(box, LINK_CONFIRM_BOX_H + extra);
  }

  lv_obj_t *btn_yes = lv_btn_create(box);
  lv_obj_set_size(btn_yes, LINK_CONFIRM_BTN_W, UI_POPUP_BTN_H);
  lv_obj_set_pos(btn_yes, UI_CARD_ROW_X, LINK_CONFIRM_BTN_Y + extra);
  lv_obj_set_style_radius(btn_yes, UI_RADIUS_BTN, 0);
  lv_obj_set_user_data(btn_yes, (void*)(intptr_t)idx);
  lv_obj_add_event_cb(btn_yes, [](lv_event_t *e) {
    int cidx = (intptr_t)lv_obj_get_user_data(lv_event_get_target(e));
    // Asynchronously: the popup is this button's grandparent, and the rest
    // of this callback still runs inside its event dispatch.
    releaseScreen(&scr_link_confirm);
    // The same test the row callback does before it opens this popup. It is
    // needed twice because the array can be freed between the two taps:
    // anything that reaches hideAllOverlays() does that, a backend switch
    // from the browser among them, and the popup outlives it.
    if (!link_spools || cidx < 0 || cidx >= link_spool_count) {
      logSDf("Link confirm: spool list gone, ignoring idx=%d", cidx);
      return;
    }
    if (copy_flow_via_list) {
      linkCopyConfirmFromRow(cidx);
    } else if (link_cu_ok && linkTargetBase(link_spools[cidx].id)) {
      // Only bound spools get a second dialog, and only because they are
      // the ones the list would have hidden before the switch existed.
      // The confirmation behind us says which spool, this one says that it
      // is already bound and that nothing will be replaced.
      showWarnPopupA(link_spools[cidx].id, linkTargetBase(link_spools[cidx].id),
                     link_flow_is_bambu, "", true);
    } else {
      // The id is copied now; the list it came from may be freed before
      // the handler runs.
      link_patch_id    = link_spools[cidx].id;
      link_patch_bambu = link_flow_is_bambu;
      link_patch_pending = true;
    }
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_yes = lv_label_create(btn_yes);
  lv_label_set_text(lbl_yes, copy_flow_via_list ? T(STR_BTN_CONFIRMED)
                          : mismatch           ? T(STR_BTN_LINK_ANYWAY)
                                               : T(STR_LINK_OK));
  linkConfirmCaption(lbl_yes);
  uiBtnRole(btn_yes, mismatch ? BTN_DANGER : BTN_CONFIRM);

  lv_obj_t *btn_no = lv_btn_create(box);
  lv_obj_set_size(btn_no, LINK_CONFIRM_BTN_W, UI_POPUP_BTN_H);
  lv_obj_set_pos(btn_no, UI_CARD_ROW_X + LINK_CONFIRM_BTN_W + LINK_CONFIRM_BTN_GAP, LINK_CONFIRM_BTN_Y + extra);
  lv_obj_set_style_radius(btn_no, UI_RADIUS_BTN, 0);
  lv_obj_add_event_cb(btn_no, [](lv_event_t *e) {
    releaseScreen(&scr_link_confirm);
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_no = lv_label_create(btn_no);
  lv_label_set_text(lbl_no, T(STR_CANCEL));
  linkConfirmCaption(lbl_no);
  styleLeaveButton(btn_no);
}

// What is on the scale as the list opens, or -1 when nothing may be compared
// against it. Read here and not in the fetch: a list out of the cache is there
// before the spool has settled on the pad. A copy picks a template, and a
// template's stored weight says nothing about the spool on the scale.
static float linkListGross() {
  if (copy_flow_via_list || !scale_ready) return -1.0f;
  return scale_weight_g;
}

// The spool's stored remaining weight matches what is on the scale. Compared
// is the number the row shows, so a hit is one the user can check by eye. The
// empty weight is the spool's own; a Bambu spool without one falls back to the
// core weight the new-tag flow assumes too, which is also where BamBuddy
// leaves its spools, with the core weight on the filament only.
static bool linkWeightHit(const UnlinkedSpool& s, float gross) {
  if (gross <= 0.0f) return false;
  float tare = s.spool_weight;
  if (tare <= 0.0f && strncasecmp(s.vendor, "Bambu", 5) == 0) tare = (float)BAMBU_CORE_WEIGHT_G;
  if (tare <= 0.0f) return false;
  const float net = gross - tare;
  if (net < 0.0f) return false;
  const float stored = (s.remaining <= 0 && s.total > 0) ? s.total : s.remaining;
  return fabsf(net - stored) <= LINK_WEIGHT_TOLERANCE_G;
}

// Order of the rows in the final list: article number and weight, article
// number only, weight only, the rest. Within one rank the fetch's order stands.
static int linkRowRank(bool article_hit, bool weight_hit) {
  return (article_hit ? 2 : 0) + (weight_hit ? 1 : 0);
}
#define LINK_ROW_RANKS 4

void showFilteredSpoolList(const char* vendor_name, const char* material_prefix, const char* material_full) {
  crumbSet("spool list build");
  // snprintf() and not strncpy(): the reload hands these very buffers' copies
  // back in, and the material may be null.
  { char v[sizeof(link_list_vendor)], m[sizeof(link_list_mat)], mf[sizeof(link_list_mat_full)];
    snprintf(v,  sizeof(v),  "%s", vendor_name     ? vendor_name     : "");
    snprintf(m,  sizeof(m),  "%s", material_prefix ? material_prefix : "");
    snprintf(mf, sizeof(mf), "%s", material_full   ? material_full   : "");
    memcpy(link_list_vendor,   v,  sizeof(v));
    memcpy(link_list_mat,      m,  sizeof(m));
    memcpy(link_list_mat_full, mf, sizeof(mf)); }
  logSDf("SHOW: FilteredSpoolList vendor=%s mat=%s matf=%s", vendor_name, material_prefix, material_full ? material_full : "");
  releaseScreen(&scr_link_spools);

  scr_link_spools = buildLinkOverlay();

  // Count matching spools for title
  int display_count = 0;
  for (int i = 0; i < link_spool_count; i++) {
    if (!linkRowMatches(link_spools[i], vendor_name, material_prefix, material_full)) continue;
    display_count++;
  }

  char title_buf[96];
  char head[80], count_tail[12];
  snprintf(count_tail, sizeof(count_tail), " - %d", display_count);
  if (link_flow_is_bambu) {
    snprintf(title_buf, sizeof(title_buf), "Bambu %s - %d",
      g_tag.material[0] ? g_tag.material : "", display_count);
  } else if (material_full && material_full[0]) {
    snprintf(head, sizeof(head), "%s %s", vendor_name, material_full);
    uiFitHeaderTitle(title_buf, sizeof(title_buf), head, count_tail, &lv_font_montserrat_ext_16);
  } else if (material_prefix[0]) {
    snprintf(head, sizeof(head), "%s %.4s", vendor_name, material_prefix);
    uiFitHeaderTitle(title_buf, sizeof(title_buf), head, count_tail, &lv_font_montserrat_ext_16);
  } else {
    snprintf(title_buf, sizeof(title_buf), "%s - %d", T(STR_SPOOLS_ALL), display_count);
  }

  // Header: 52px, Back left, Cancel/X right, title center
  lv_obj_t *hdr = lv_obj_create(scr_link_spools);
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

  // Back button top-left
  lv_obj_t *btn_hdr_back = lv_btn_create(hdr);
  lv_obj_set_size(btn_hdr_back, 44, 44);
  lv_obj_set_pos(btn_hdr_back, 4, 4);
  lv_obj_set_style_bg_color(btn_hdr_back, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_hdr_back, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_hdr_back, 8, 0);
  lv_obj_set_style_shadow_width(btn_hdr_back, 0, 0);
  lv_obj_set_style_border_width(btn_hdr_back, 0, 0);
  lv_obj_add_event_cb(btn_hdr_back, [](lv_event_t *e) {
    logSD("BTN: SpoolList -> Back");
    link_nav_pending = LNAV_SPOOLS_BACK;
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_hdr_back);
    lv_label_set_text(l, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0);
    lv_obj_center(l); }

  // Cancel/X button top-right
  lv_obj_t *btn_hdr_cancel = lv_btn_create(hdr);
  lv_obj_set_size(btn_hdr_cancel, 44, 44);
  lv_obj_align(btn_hdr_cancel, LV_ALIGN_RIGHT_MID, -4, 0);
  lv_obj_set_style_radius(btn_hdr_cancel, 8, 0);
  lv_obj_add_event_cb(btn_hdr_cancel, [](lv_event_t *e) {
    logSD("BTN: SpoolList -> Cancel");
    // Out to the main screen like every other X of the flow. It left the copy
    // entry behind, which then stood there again, and the copy mode on: the
    // next link through the picker would have opened a copy confirmation.
    copy_flow_via_list = false;
    releaseScreen(&scr_copy_entry);
    releaseScreen(&scr_link_spools);
    releaseScreen(&scr_link_entry);
    releaseScreen(&scr_link_vendor);
    releaseScreen(&scr_link_mat);
    releaseScreen(&scr_link_mat_sub);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_hdr_cancel);
    lv_label_set_text(l, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0);
    lv_obj_center(l); }
  uiBtnRole(btn_hdr_cancel, BTN_CLOSE);

  // Separator
  lv_obj_t *div = lv_obj_create(scr_link_spools);
  lv_obj_set_size(div, 480, 1); lv_obj_set_pos(div, 0, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  // Scrollable list - full height below header
  lv_obj_t *list = lv_obj_create(scr_link_spools);
  lv_obj_set_size(list, 460, link_list_reloadable ? LINK_LIST_H - LINK_STRIP_H : LINK_LIST_H);
  lv_obj_set_pos(list, 10, 56);
  lv_obj_set_style_bg_color(list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);

  // A list that was not fetched just now says so, and offers the way out.
  //
  // Built before the rows, not after them: when the LVGL pool runs short the
  // row loop below cuts itself off, and built last, the one thing missing
  // would be the button that gets the user out of a stale list. A child of
  // the screen rather than of the list, so it is there for an empty list too.
  //
  // The clock time of the download, and its age as of building this screen.
  // The time stays true for as long as the list is open; the age is not kept
  // current, which would need a tick and a pointer to a label whose life hangs
  // on this screen. Every list screen is built anew, so it is right whenever
  // the list comes up, which is when someone reads it.
  if (link_list_reloadable) {
    listReloadStrip(scr_link_spools, spoolCacheFilledAt(), spoolCacheAgeMs(), [](lv_event_t *e) {
      logSD("BTN: SpoolList -> Reload");
      link_reload_pending = true;
    });
  }
  logLvMem("spoollist/pre", 0);

  // Before the rows, not after them: it explains what the whole list is, and
  // at the bottom of a long list nobody would find it.
  if (link_material_ignored) addListMoreInfo(list, STR_LIST_MAT_IGNORED);
  // Said once, on the list that was rebuilt because of it.
  if (link_list_changed_note) {
    link_list_changed_note = false;
    addListMoreInfo(list, STR_LIST_SPOOL_CHANGED);
  }

  // One walk per rank, best first, folded into one loop so a cut below still
  // ends the whole list with a single break. The array keeps its order: the
  // vendor and material lists are built from it, and a spool that happens to
  // weigh the same must not reorder those.
  const float gross = linkListGross();
  int weight_hits = 0;
  int count = 0;
  LvListRows rows;
  lvListRowsBegin(&rows, "FilteredSpoolList");
  for (int k = 0; k < LINK_ROW_RANKS * link_spool_count; k++) {
    const int rank = LINK_ROW_RANKS - 1 - k / link_spool_count;
    const int i = k % link_spool_count;
    if (count >= spool_list_limit) break;  // render limit - full data is still in link_spools[]
    UnlinkedSpool &s = link_spools[i];

    // The same question the count above asked, asked once.
    if (!linkRowMatches(s, vendor_name, material_prefix, material_full)) continue;
    const bool weight_hit = linkWeightHit(s, gross);
    if (linkRowRank(s.article_hit, weight_hit) != rank) continue;

    // Past the internal reserve the row is built in PSRAM, see
    // lvListRowFits(); it stops only when PSRAM runs short.
    if (!lvListRowFits(&rows, count)) break;
    lv_obj_t *row = listRowCreate(list, LR_FRAME_SPOOL, 452, 56);
    if (!row) { logSDf("FilteredSpoolList: no room for a row, list cut at %d", count); break; }
    // Counted once the row exists, so a cut at the very first candidate leaves
    // count == 0 and the "no spools" message below still appears.
    count++;
    // An article number hit is framed in the house green: the same row, no
    // extra object, which the pool could not spare for every row.
    if (s.article_hit) listRowMarkHit(row);

    // ── Zeile 1: #ID + Material+Name ──────────────────────
    char id_buf[10]; snprintf(id_buf, sizeof(id_buf), "%d", s.id);
    lv_obj_t *lbl_id = listRowLabel(row, LR_TEXT_ID, id_buf);
    lv_obj_align(lbl_id, LV_ALIGN_TOP_LEFT, 6, 5);

    // Material + Name zusammen, abgeschnitten wenn zu lang
    // Avoid duplication when the filament name already starts with the material
    // (Spoolman often stores names like "PLA+ White" while material is "PLA+")
    char full_name[64];
    if (s.material[0]) {
      joinMaterialName(s.material, s.name, full_name, sizeof(full_name));
    } else {
      strncpy(full_name, s.name, sizeof(full_name)-1);
    }
    full_name[sizeof(full_name)-1] = '\0';
    lv_obj_t *lbl_name = listRowLabel(row, LR_TEXT_NAME, full_name);
    lv_obj_align(lbl_name, LV_ALIGN_TOP_LEFT, 50, 5);
    labelDotLine(lbl_name, 396);  // full width: no maker on line 1

    // ── Zeile 2: Farbkachel + Gewicht + Hersteller rechts ─
    lv_obj_t *swatch = listRowSwatch(row, s.color_hex);
    lv_obj_align(swatch, LV_ALIGN_BOTTOM_LEFT, 6, -6);

    // Gewicht neben Kachel
    char rest_buf[24];
    if (s.remaining <= 0 && s.total > 0)
      snprintf(rest_buf, sizeof(rest_buf), T(STR_NEW_SPOOL_WEIGHT_FMT), s.total);
    else
      snprintf(rest_buf, sizeof(rest_buf), "%.0f g", s.remaining);
    lv_obj_t *lbl_rest = listRowLabel(row, LR_TEXT_WEIGHT, rest_buf);
    // A weight that matches the scale in the house green, on the label that
    // is there anyway: the frame already says "article number".
    if (weight_hit) { weight_hits++; listRowLabelHit(lbl_rest); }
    lv_obj_align(lbl_rest, LV_ALIGN_BOTTOM_LEFT, 26, -5);

    // Click → Sicherheits-Popup
    lv_obj_add_event_cb(row, [](lv_event_t *e) {
      const int idx = (int)(intptr_t)lv_event_get_user_data(e);
      // A row that was downloaded a moment ago opens the question as it always
      // did. One out of the cache is read from the server first, and that is a
      // request: parked for the loop, which opens the question afterwards.
      if (link_spools && idx >= 0 && idx < link_spool_count && link_spools[idx].from_cache) {
        link_row_refresh_pending = idx;
        return;
      }
      linkRowChosen(idx);
    }, LV_EVENT_CLICKED, (void*)(intptr_t)i);
  }

  logLvMem("spoollist/post", count);
  logSDf("SHOW: FilteredSpoolList rows=%d gross=%.0f weight_hits=%d", count, gross, weight_hits);
  if (count == 0) {
    lv_obj_t *lbl_empty = lv_label_create(scr_link_spools);
    lv_label_set_text(lbl_empty, T(STR_NO_SPOOLS));
    lv_obj_set_style_text_color(lbl_empty, lv_color_hex(UI_COL_WARN), 0);
    lv_obj_set_style_text_font(lbl_empty, &lv_font_montserrat_ext_16, 0);
    lv_obj_set_style_text_align(lbl_empty, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl_empty, LV_ALIGN_CENTER, 0, -20);
  } else if (count < display_count) {
    // Cut by the list limit or by PSRAM: either way the number says how much
    // is missing, which "more spools" alone did not.
    char hint[96];
    snprintf(hint, sizeof(hint), T(STR_LIST_SHOWN_OF), count, display_count);
    addListMoreInfoText(list, hint);
  }
}

// ============================================================
//  THE SUGGESTION OF THE UNKNOWN SPOOL CARD
//
//  The top of the list above, without the list: the card that opens when an
//  unknown Bambu spool is put down names the spools "Link" would offer first.
//  One rule for both, so the card never suggests what the list would bury.
// ============================================================

// What showLinkEntryPopup() resets before a link, without its screen.
static void linkSuggestFlowBegin(bool is_bambu) {
  link_selected_material[0] = 0;
  link_selected_material_full[0] = 0;
  link_stage3_shown = false;
  link_flow_is_bambu = is_bambu;
  link_id_input[0] = '\0';
  copy_flow_via_list = false;
  // An NTAG's link holds its UID, as the entry popup does.
  if (!is_bambu) snprintf(s_link_uid_hold, sizeof(s_link_uid_hold), "%s", link_tag_uid);
}

static void candidateFromRow(LinkCandidate& c, const UnlinkedSpool& s, bool weight_hit) {
  c.id = s.id;
  if (s.material[0]) joinMaterialName(s.material, s.name, c.name, sizeof(c.name));
  else               snprintf(c.name, sizeof(c.name), "%s", s.name);
  snprintf(c.color_hex, sizeof(c.color_hex), "%s", s.color_hex);
  c.unused = (s.remaining <= 0 && s.total > 0);
  c.weight_g = c.unused ? s.total : s.remaining;
  c.weight_hit = weight_hit;
}

int linkSuggestCandidates(LinkCandidate* out, int max) {
  linkSuggestFlowBegin(true);
  if (fetchAllSpoolsForLink(true, g_tag.material, false, true) != LINK_FETCH_DONE) {
    linkSpoolsFree();
    return -1;
  }
  // The fallback without the material filter lists other filaments: none of
  // them is this spool.
  int total = 0;
  const float gross = linkListGross();
  for (int k = 0; !link_material_ignored && k < LINK_ROW_RANKS * link_spool_count; k++) {
    const int rank = LINK_ROW_RANKS - 1 - k / link_spool_count;
    const UnlinkedSpool& s = link_spools[k % link_spool_count];
    if (!linkRowMatches(s, "", "", "")) continue;
    const bool weight_hit = linkWeightHit(s, gross);
    if (linkRowRank(s.article_hit, weight_hit) != rank) continue;
    if (tagSpoolCompare(g_tag.material, g_tag.color_hex, s.material, s.name, s.vendor,
                        s.color_hex, s.article_hit).any()) continue;
    if (total < max) candidateFromRow(out[total], s, weight_hit);
    total++;
  }
  logSDf("link suggest: %d candidate(s) for the tag", total);
  linkSpoolsFree();
  return total;
}

// The own tag's record against the row of the spool it names. The material
// and colour rules of the Bambu comparison; the maker by the record's brand,
// "Generic" being buildAce()'s word for none, and an ACE brand cut at 16.
// A record with neither a colour nor a maker leaves only the material and a
// number, and the number may be another server's spool: no suggestion.
static bool ownTagDiffers(const TagOwnSpool& t, const UnlinkedSpool& s) {
  const bool brand = t.brand[0] && strcasecmp(t.brand, "Generic") != 0;
  if (!t.color_hex[0] && !brand) return true;
  const TagSpoolVerdict v = tagSpoolCompare(t.material, t.color_hex, s.material, s.name,
                                            s.vendor, s.color_hex, false);
  if (v.material || v.color) return true;
  if (!brand || !s.vendor[0]) return false;
  return strncasecmp(s.vendor, t.brand, strlen(t.brand)) != 0;
}

int linkSuggestOwnSpool(const TagOwnSpool& tag, LinkCandidate* out) {
  linkSuggestFlowBegin(false);
  if (fetchAllSpoolsForLink(false, "", false, true) != LINK_FETCH_DONE) {
    linkSpoolsFree();
    return -1;
  }
  const char* why = "not in the list (gone, archived or bound)";
  int found = 0;
  for (int i = 0; i < link_spool_count; i++) {
    const UnlinkedSpool& s = link_spools[i];
    if (s.id != tag.spool_id) continue;
    // Unbound, also where the field takes a list: the card says "this spool
    // without a tag", and a spool that has one is not that.
    if (!linkRowMatches(s, "", "", "") || linkSpoolBound(s)) break;
    if (ownTagDiffers(tag, s)) { why = "another filament than the tag's"; break; }
    candidateFromRow(*out, s, linkWeightHit(s, linkListGross()));
    found = 1;
    break;
  }
  logSDf("link suggest: the tag names spool %d, %s", tag.spool_id, found ? "offered" : why);
  linkSpoolsFree();
  return found;
}

void linkSuggestOpenList(int pick_spool_id, bool is_bambu) {
  linkSuggestFlowBegin(is_bambu);
  // The list opens from linkFetchFinish(), now or once the worker has it.
  s_lf_pick_id = pick_spool_id;
  linkFetchRun(is_bambu, is_bambu ? g_tag.material : "", false, LF_NEXT_DIRECT_LIST);
}

// ============================================================
//  LINK-FLOW: FLOW B PFAD 2 - MATERIAL-AUSWAHL (Stufe 2)
// ============================================================
void showMaterialList(const char* vendor_name) {
  logSDf("SHOW: MaterialList vendor=%s", vendor_name);
  releaseScreen(&scr_link_mat);
  strncpy(link_selected_vendor, vendor_name, sizeof(link_selected_vendor)-1);
  link_selected_vendor[sizeof(link_selected_vendor)-1] = '\0';
  link_selected_material_full[0] = 0;  // reset on entry - set fresh in stage 3
  link_stage3_shown = false;

  scr_link_mat = buildLinkOverlay();

  char title_buf[96], head[80];
  snprintf(head, sizeof(head), "%s | %s", T(STR_MAT_TITLE), vendor_name);
  uiFitHeaderTitle(title_buf, sizeof(title_buf), head, "", &lv_font_montserrat_ext_16);

  // Header with Back + Cancel
  lv_obj_t *hdr_mat = lv_obj_create(scr_link_mat);
  lv_obj_set_size(hdr_mat, 480, 52); lv_obj_set_pos(hdr_mat, 0, 0);
  lv_obj_set_style_bg_color(hdr_mat, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(hdr_mat, 0, 0);
  lv_obj_set_style_pad_all(hdr_mat, 0, 0);
  lv_obj_set_style_radius(hdr_mat, 0, 0);
  lv_obj_clear_flag(hdr_mat, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *lbl_title = lv_label_create(hdr_mat);
  lv_label_set_text(lbl_title, title_buf);
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, 0);
  lv_obj_t *btn_mat_back = lv_btn_create(hdr_mat);
  lv_obj_set_size(btn_mat_back, 44, 44); lv_obj_set_pos(btn_mat_back, 4, 4);
  lv_obj_set_style_bg_color(btn_mat_back, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_mat_back, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_mat_back, 8, 0);
  lv_obj_set_style_shadow_width(btn_mat_back, 0, 0);
  lv_obj_set_style_border_width(btn_mat_back, 0, 0);
  lv_obj_add_event_cb(btn_mat_back, [](lv_event_t *e) {
    logSD("BTN: MatList -> Back");
    link_nav_pending = LNAV_MAT_BACK;
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_mat_back); lv_label_set_text(l, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }
  lv_obj_t *btn_mat_cancel = lv_btn_create(hdr_mat);
  lv_obj_set_size(btn_mat_cancel, 44, 44);
  lv_obj_align(btn_mat_cancel, LV_ALIGN_RIGHT_MID, -4, 0);
  lv_obj_set_style_radius(btn_mat_cancel, 8, 0);
  lv_obj_add_event_cb(btn_mat_cancel, [](lv_event_t *e) {
    logSD("BTN: MatList -> Cancel");
    copy_flow_via_list = false;
    releaseScreen(&scr_link_mat);
    releaseScreen(&scr_link_mat_sub);
    releaseScreen(&scr_link_vendor);
    releaseScreen(&scr_link_entry);
    releaseScreen(&scr_copy_entry);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_mat_cancel); lv_label_set_text(l, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }
  uiBtnRole(btn_mat_cancel, BTN_CLOSE);
  lv_obj_t *div = lv_obj_create(scr_link_mat);
  lv_obj_set_size(div, 480, 1); lv_obj_set_pos(div, 0, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  lv_obj_t *list = lv_obj_create(scr_link_mat);
  lv_obj_set_size(list, 460, 264);
  lv_obj_set_pos(list, 10, 56);
  lv_obj_set_style_bg_color(list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  logLvMem("matlist/pre", 0);

  // Deduplicate material prefixes (3 chars) for the selected vendor
  static char seen_mats[LINK_GROUP_MAX][4] = {};
  static int  mat_counts[LINK_GROUP_MAX]   = {};
  static int  seen_count       = 0;
  seen_count = 0;
  memset(seen_mats, 0, sizeof(seen_mats));
  memset(mat_counts, 0, sizeof(mat_counts));

  bool mat_limit_hit = false;
  for (int i = 0; i < link_spool_count; i++) {
    UnlinkedSpool &s = link_spools[i];
    if (linkSpoolSkip(s)) continue;
    if (strncasecmp(s.vendor, vendor_name, strlen(vendor_name)) != 0) continue;
    if (!s.material[0]) continue;
    char prefix[4]; strncpy(prefix, s.material, 3); prefix[3] = '\0';
    bool found = false;
    for (int j = 0; j < seen_count; j++) {
      if (strncasecmp(seen_mats[j], prefix, 3) == 0) { mat_counts[j]++; found = true; break; }
    }
    if (!found) {
      if (seen_count >= LINK_GROUP_MAX) { mat_limit_hit = true; continue; }
      strncpy(seen_mats[seen_count], prefix, 3);
      mat_counts[seen_count] = 1;
      seen_count++;
    }
  }

  LvListRows rows;
  lvListRowsBegin(&rows, "MaterialList");
  for (int m = 0; m < seen_count; m++) {
    // Past the internal reserve the row is built in PSRAM, see
    // lvListRowFits(); it stops only when PSRAM runs short.
    if (!lvListRowFits(&rows, m)) break;
    lv_obj_t *row = listRowCreate(list, LR_FRAME_SPOOL, 452, 50);
    if (!row) { logSDf("MaterialList: no room for a row, list cut at %d", m); break; }

    lv_obj_t *lbl_mat = listRowLabel(row, LR_TEXT_MATERIAL, seen_mats[m]);
    lv_obj_align(lbl_mat, LV_ALIGN_LEFT_MID, 16, 0);

    char cnt_buf[12]; snprintf(cnt_buf, sizeof(cnt_buf), "%d x", mat_counts[m]);
    lv_obj_t *lbl_cnt = listRowLabel(row, LR_TEXT_COUNT, cnt_buf);
    lv_obj_align(lbl_cnt, LV_ALIGN_RIGHT_MID, -16, 0);

    lv_obj_add_event_cb(row, [](lv_event_t *e) {
      int idx = (intptr_t)lv_event_get_user_data(e);
      strncpy(link_selected_material, seen_mats[idx], sizeof(link_selected_material)-1);
      link_selected_material[sizeof(link_selected_material)-1] = '\0';
      link_selected_material_full[0] = 0;  // reset for new branch
      link_nav_pending = LNAV_MAT_ROW;
    }, LV_EVENT_CLICKED, (void*)(intptr_t)m);
  }

  logLvMem("matlist/post", seen_count);
  if (seen_count == 0) {
    lv_obj_t *lbl_empty = lv_label_create(scr_link_mat);
    lv_label_set_text(lbl_empty, T(STR_NO_MATERIALS));
    lv_obj_set_style_text_color(lbl_empty, lv_color_hex(UI_COL_WARN), 0);
    lv_obj_set_style_text_font(lbl_empty, &lv_font_montserrat_ext_16, 0);
    lv_obj_set_style_text_align(lbl_empty, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl_empty, LV_ALIGN_CENTER, 0, -20);
  } else if (mat_limit_hit || rows.cut_at >= 0) {
    addListMoreInfo(list, STR_LIST_MORE_MATS);
  }

}

// ============================================================
//  LINK-FLOW: FLOW B PFAD 2 - MATERIAL-VOLLNAME-AUSWAHL (Stufe 3)
//  Dedupliziert s.material exakt fuer Vendor + Material-Prefix.
//  Bei nur einem Eintrag: direkt zu Stufe 4 (auto-skip).
// ============================================================
void showMaterialSubList(const char* vendor_name, const char* material_prefix) {
  logSDf("SHOW: MaterialSubList vendor=%s mat=%s", vendor_name, material_prefix);

  // First pass: collect unique full material names + counts
  static char seen_full[LINK_GROUP_MAX][32] = {};
  static int  full_counts[LINK_GROUP_MAX]   = {};
  static int  full_seen_count   = 0;
  full_seen_count = 0;
  memset(seen_full, 0, sizeof(seen_full));
  memset(full_counts, 0, sizeof(full_counts));

  bool full_limit_hit = false;
  for (int i = 0; i < link_spool_count; i++) {
    UnlinkedSpool &s = link_spools[i];
    if (linkSpoolSkip(s)) continue;
    if (strncasecmp(s.vendor, vendor_name, strlen(vendor_name)) != 0) continue;
    if (!s.material[0]) continue;
    if (strncasecmp(s.material, material_prefix, strlen(material_prefix)) != 0) continue;

    bool found = false;
    for (int j = 0; j < full_seen_count; j++) {
      if (strcasecmp(seen_full[j], s.material) == 0) { full_counts[j]++; found = true; break; }
    }
    if (!found) {
      if (full_seen_count >= LINK_GROUP_MAX) { full_limit_hit = true; continue; }
      strncpy(seen_full[full_seen_count], s.material, sizeof(seen_full[0])-1);
      full_counts[full_seen_count] = 1;
      full_seen_count++;
    }
  }

  // Auto-skip stage 3 when only one full name found - go directly to stage 4
  if (full_seen_count == 1 && !full_limit_hit) {
    logSDf("MaterialSubList auto-skip: only %s", seen_full[0]);
    strncpy(link_selected_material_full, seen_full[0], sizeof(link_selected_material_full)-1);
    link_selected_material_full[sizeof(link_selected_material_full)-1] = '\0';
    link_stage3_shown = false;  // not actually rendered - back from stage 4 must skip stage 3
    showFilteredSpoolList(vendor_name, material_prefix, link_selected_material_full);
    return;
  }

  link_stage3_shown = true;  // actually rendered
  releaseScreen(&scr_link_mat_sub);
  scr_link_mat_sub = buildLinkOverlay();

  char title_buf[96], mat_tail[12];
  snprintf(mat_tail, sizeof(mat_tail), " | %.4s", material_prefix);
  uiFitHeaderTitle(title_buf, sizeof(title_buf), vendor_name, mat_tail, &lv_font_montserrat_ext_16);

  // Header with Back + Cancel
  lv_obj_t *hdr_ms = lv_obj_create(scr_link_mat_sub);
  lv_obj_set_size(hdr_ms, 480, 52); lv_obj_set_pos(hdr_ms, 0, 0);
  lv_obj_set_style_bg_color(hdr_ms, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(hdr_ms, 0, 0);
  lv_obj_set_style_pad_all(hdr_ms, 0, 0);
  lv_obj_set_style_radius(hdr_ms, 0, 0);
  lv_obj_clear_flag(hdr_ms, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *lbl_title = lv_label_create(hdr_ms);
  lv_label_set_text(lbl_title, title_buf);
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, 0);

  lv_obj_t *btn_ms_back = lv_btn_create(hdr_ms);
  lv_obj_set_size(btn_ms_back, 44, 44); lv_obj_set_pos(btn_ms_back, 4, 4);
  lv_obj_set_style_bg_color(btn_ms_back, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_ms_back, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_ms_back, 8, 0);
  lv_obj_set_style_shadow_width(btn_ms_back, 0, 0);
  lv_obj_set_style_border_width(btn_ms_back, 0, 0);
  lv_obj_add_event_cb(btn_ms_back, [](lv_event_t *e) {
    logSD("BTN: MatSubList -> Back");
    link_nav_pending = LNAV_MATSUB_BACK;
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_ms_back); lv_label_set_text(l, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }

  lv_obj_t *btn_ms_cancel = lv_btn_create(hdr_ms);
  lv_obj_set_size(btn_ms_cancel, 44, 44);
  lv_obj_align(btn_ms_cancel, LV_ALIGN_RIGHT_MID, -4, 0);
  lv_obj_set_style_radius(btn_ms_cancel, 8, 0);
  lv_obj_add_event_cb(btn_ms_cancel, [](lv_event_t *e) {
    logSD("BTN: MatSubList -> Cancel");
    copy_flow_via_list = false;
    releaseScreen(&scr_link_mat_sub);
    releaseScreen(&scr_link_mat);
    releaseScreen(&scr_link_vendor);
    releaseScreen(&scr_link_entry);
    releaseScreen(&scr_copy_entry);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_ms_cancel); lv_label_set_text(l, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }
  uiBtnRole(btn_ms_cancel, BTN_CLOSE);

  lv_obj_t *div = lv_obj_create(scr_link_mat_sub);
  lv_obj_set_size(div, 480, 1); lv_obj_set_pos(div, 0, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  lv_obj_t *list = lv_obj_create(scr_link_mat_sub);
  lv_obj_set_size(list, 460, 264);
  lv_obj_set_pos(list, 10, 56);
  lv_obj_set_style_bg_color(list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  logLvMem("matsublist/pre", 0);
  LvListRows rows;
  lvListRowsBegin(&rows, "MaterialSubList");

  for (int m = 0; m < full_seen_count; m++) {
    // Past the internal reserve the row is built in PSRAM, see
    // lvListRowFits(); it stops only when PSRAM runs short.
    if (!lvListRowFits(&rows, m)) break;
    lv_obj_t *row = listRowCreate(list, LR_FRAME_SPOOL, 452, 50);
    if (!row) { logSDf("MaterialSubList: no room for a row, list cut at %d", m); break; }

    lv_obj_t *lbl_full = listRowLabel(row, LR_TEXT_MATERIAL, seen_full[m]);
    lv_obj_align(lbl_full, LV_ALIGN_LEFT_MID, 16, 0);
    labelDotLine(lbl_full, 340);

    char cnt_buf[12]; snprintf(cnt_buf, sizeof(cnt_buf), "%d x", full_counts[m]);
    lv_obj_t *lbl_cnt = listRowLabel(row, LR_TEXT_COUNT, cnt_buf);
    lv_obj_align(lbl_cnt, LV_ALIGN_RIGHT_MID, -16, 0);

    lv_obj_add_event_cb(row, [](lv_event_t *e) {
      int idx = (intptr_t)lv_event_get_user_data(e);
      strncpy(link_selected_material_full, seen_full[idx], sizeof(link_selected_material_full)-1);
      link_selected_material_full[sizeof(link_selected_material_full)-1] = '\0';
      link_nav_pending = LNAV_MATSUB_ROW;
    }, LV_EVENT_CLICKED, (void*)(intptr_t)m);
  }

  logLvMem("matsublist/post", full_seen_count);
  if (full_seen_count == 0) {
    lv_obj_t *lbl_empty = lv_label_create(scr_link_mat_sub);
    lv_label_set_text(lbl_empty, T(STR_NO_MATERIALS));
    lv_obj_set_style_text_color(lbl_empty, lv_color_hex(UI_COL_WARN), 0);
    lv_obj_set_style_text_font(lbl_empty, &lv_font_montserrat_ext_16, 0);
    lv_obj_set_style_text_align(lbl_empty, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl_empty, LV_ALIGN_CENTER, 0, -20);
  } else if (full_limit_hit || rows.cut_at >= 0) {
    addListMoreInfo(list, STR_LIST_MORE_MATS);
  }
}

// ============================================================
//  LINK-FLOW: FLOW B PFAD 2 - HERSTELLER-AUSWAHL (Stufe 1)
// ============================================================
void showVendorList() {
  crumbSet("vendor list build");
  logSD("SHOW: VendorList");
  releaseScreen(&scr_link_vendor);

  scr_link_vendor = buildLinkOverlay();

  // Zaehle Spulen gesamt (ohne bereits verknuepft)
  int total_unlinked = 0;
  for (int i = 0; i < link_spool_count; i++) {
    if (linkSpoolSkip(link_spools[i])) continue;
    total_unlinked++;
  }

  char title_buf[40];
  snprintf(title_buf, sizeof(title_buf), T(STR_VENDOR_TITLE), total_unlinked);

  lv_obj_t *hdr_vnd = lv_obj_create(scr_link_vendor);
  lv_obj_set_size(hdr_vnd, 480, 52); lv_obj_set_pos(hdr_vnd, 0, 0);
  lv_obj_set_style_bg_color(hdr_vnd, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(hdr_vnd, 0, 0);
  lv_obj_set_style_pad_all(hdr_vnd, 0, 0);
  lv_obj_set_style_radius(hdr_vnd, 0, 0);
  lv_obj_clear_flag(hdr_vnd, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *lbl_title = lv_label_create(hdr_vnd);
  lv_label_set_text(lbl_title, title_buf);
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, 0);
  // Back: go back to entry popup
  lv_obj_t *btn_vnd_back = lv_btn_create(hdr_vnd);
  lv_obj_set_size(btn_vnd_back, 44, 44); lv_obj_set_pos(btn_vnd_back, 4, 4);
  lv_obj_set_style_bg_color(btn_vnd_back, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_bg_color(btn_vnd_back, lv_color_hex(UI_COL_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_vnd_back, 8, 0);
  lv_obj_set_style_shadow_width(btn_vnd_back, 0, 0);
  lv_obj_set_style_border_width(btn_vnd_back, 0, 0);
  lv_obj_add_event_cb(btn_vnd_back, [](lv_event_t *e) {
    logSD("BTN: VendorList -> Back");
    releaseScreen(&scr_link_vendor);
    if (scr_link_entry)  lv_obj_clear_flag(scr_link_entry, LV_OBJ_FLAG_HIDDEN);
    if (scr_copy_entry)  lv_obj_clear_flag(scr_copy_entry, LV_OBJ_FLAG_HIDDEN);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_vnd_back); lv_label_set_text(l, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }
  lv_obj_t *btn_vnd_x = lv_btn_create(hdr_vnd);
  lv_obj_set_size(btn_vnd_x, 44, 44);
  lv_obj_align(btn_vnd_x, LV_ALIGN_RIGHT_MID, -4, 0);
  lv_obj_set_style_radius(btn_vnd_x, 8, 0);
  lv_obj_add_event_cb(btn_vnd_x, [](lv_event_t *e) {
    logSD("BTN: VendorList -> Cancel");
    copy_flow_via_list = false;
    releaseScreen(&scr_link_vendor);
    releaseScreen(&scr_link_entry);
    releaseScreen(&scr_copy_entry);
  }, LV_EVENT_CLICKED, NULL);
  { lv_obj_t *l = lv_label_create(btn_vnd_x); lv_label_set_text(l, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_18, 0); lv_obj_center(l); }
  uiBtnRole(btn_vnd_x, BTN_CLOSE);
  lv_obj_t *div = lv_obj_create(scr_link_vendor);
  lv_obj_set_size(div, 480, 1); lv_obj_set_pos(div, 0, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  lv_obj_t *list = lv_obj_create(scr_link_vendor);
  lv_obj_set_size(list, 460, 264);
  lv_obj_set_pos(list, 10, 56);
  lv_obj_set_style_bg_color(list, lv_color_hex(UI_COL_GROUND), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 2, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  logLvMem("vendorlist/pre", 0);

  // Dedupliziere Vendors
  static char seen_vendors[LINK_GROUP_MAX][32] = {};
  static int  vendor_counts[LINK_GROUP_MAX]    = {};
  static int  seen_v               = 0;
  seen_v = 0;
  memset(seen_vendors, 0, sizeof(seen_vendors));
  memset(vendor_counts, 0, sizeof(vendor_counts));

  bool vendor_limit_hit = false;
  for (int i = 0; i < link_spool_count; i++) {
    UnlinkedSpool &s = link_spools[i];
    if (linkSpoolSkip(s)) continue;
    const char* vn = s.vendor[0] ? s.vendor : T(STR_STATUS_UNKNOWN);
    bool found = false;
    for (int j = 0; j < seen_v; j++) {
      if (strcasecmp(seen_vendors[j], vn) == 0) { vendor_counts[j]++; found = true; break; }
    }
    if (!found) {
      if (seen_v >= LINK_GROUP_MAX) { vendor_limit_hit = true; continue; }
      utf8Cut(vn, 31, seen_vendors[seen_v], sizeof(seen_vendors[seen_v]));
      vendor_counts[seen_v] = 1;
      seen_v++;
    }
  }

  LvListRows rows;
  lvListRowsBegin(&rows, "VendorList");
  for (int v = 0; v < seen_v; v++) {
    // Past the internal reserve the row is built in PSRAM, see
    // lvListRowFits(); it stops only when PSRAM runs short.
    if (!lvListRowFits(&rows, v)) break;
    lv_obj_t *row = listRowCreate(list, LR_FRAME_SPOOL, 452, 50);
    if (!row) { logSDf("VendorList: no room for a row, list cut at %d", v); break; }

    lv_obj_t *lbl_vnd = listRowLabel(row, LR_TEXT_MAKER, seen_vendors[v]);
    lv_obj_align(lbl_vnd, LV_ALIGN_LEFT_MID, 16, 0);
    labelDotLine(lbl_vnd, 320);

    char cnt_buf[12]; snprintf(cnt_buf, sizeof(cnt_buf), "%d x", vendor_counts[v]);
    lv_obj_t *lbl_cnt = listRowLabel(row, LR_TEXT_COUNT, cnt_buf);
    lv_obj_align(lbl_cnt, LV_ALIGN_RIGHT_MID, -16, 0);

    lv_obj_add_event_cb(row, [](lv_event_t *e) {
      int idx = (intptr_t)lv_event_get_user_data(e);
      if (idx < 0 || idx >= LINK_GROUP_MAX) return;
      strncpy(link_nav_vendor, seen_vendors[idx], sizeof(link_nav_vendor) - 1);
      link_nav_vendor[sizeof(link_nav_vendor) - 1] = '\0';
      link_nav_pending = LNAV_VENDOR_ROW;
    }, LV_EVENT_CLICKED, (void*)(intptr_t)v);
  }

  logLvMem("vendorlist/post", seen_v);
  if (seen_v == 0) {
    lv_obj_t *lbl_empty = lv_label_create(scr_link_vendor);
    { char eb[80]; backendText(T(STR_NO_VENDORS), eb, sizeof(eb)); lv_label_set_text(lbl_empty, eb); }
    lv_obj_set_style_text_color(lbl_empty, lv_color_hex(UI_COL_WARN), 0);
    lv_obj_set_style_text_font(lbl_empty, &lv_font_montserrat_ext_16, 0);
    lv_obj_set_style_text_align(lbl_empty, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl_empty, LV_ALIGN_CENTER, 0, -20);
  } else if (vendor_limit_hit || rows.cut_at >= 0) {
    addListMoreInfo(list, STR_LIST_MORE_VENDORS);
  }

}

// ============================================================
//  LINK-FLOW: EINSTIEGS-POPUP (Flow A + B)
// ============================================================
void closeLinkEntryPopup() {
  releaseScreen(&scr_link_entry);
}

// The X of a flow screen: top right, 44 px, red, and always "out to the main
// screen". The list screens carry it in their header; the two entry screens
// have no header and get it through this, beside their Cancel at the bottom.
void flowCloseButton(lv_obj_t* parent, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_size(btn, 44, 44);
  lv_obj_set_pos(btn, 480 - 4 - 44, 4);
  lv_obj_set_style_radius(btn, UI_RADIUS_BTN, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *l = lv_label_create(btn);
  lv_label_set_text(l, LV_SYMBOL_CLOSE);
  lv_obj_set_style_text_font(l, UI_FONT_TITLE, 0);
  lv_obj_center(l);
  uiBtnRole(btn, BTN_CLOSE);
}

void showLinkEntryPopup(bool is_bambu) {
  logSDf("SHOW: LinkEntryPopup bambu=%d", (int)is_bambu);
  snprintf(s_link_uid_hold, sizeof(s_link_uid_hold), "%s", is_bambu ? "" : link_tag_uid);
  link_selected_material[0] = 0;  // reset material selection for each new flow
  link_selected_material_full[0] = 0;
  link_stage3_shown = false;
  closeLinkEntryPopup();
  link_flow_is_bambu = is_bambu;
  link_id_input[0]   = '\0';
  // A copy through the picker left by some way that does not reset it must
  // not turn this link into a copy.
  copy_flow_via_list = false;

  scr_link_entry = buildLinkOverlay();

  // Header-Titel
  lv_obj_t *lbl_title = lv_label_create(scr_link_entry);
  lv_label_set_text(lbl_title, is_bambu ? T(STR_LINK_BAMBU_TITLE) : T(STR_LINK_NTAG_TITLE));
  lv_obj_set_style_text_color(lbl_title, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_ext_18, 0);
  lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 22);

  // The same as Cancel below.
  flowCloseButton(scr_link_entry, [](lv_event_t *e) {
    logSD("BTN: LinkEntry -> X");
    link_popup_dismissed = true;
    closeLinkEntryPopup();
  });

  // Separator line
  lv_obj_t *div = lv_obj_create(scr_link_entry);
  lv_obj_set_size(div, 472, 1); lv_obj_set_pos(div, 4, 52);
  lv_obj_set_style_bg_color(div, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_border_width(div, 0, 0);
  lv_obj_set_style_radius(div, 0, 0);
  lv_obj_set_style_pad_all(div, 0, 0);

  // Kontext-Info (Material/UID)
  lv_obj_t *lbl_ctx = lv_label_create(scr_link_entry);
  char ctx_buf[56];
  if (is_bambu) {
    char fmt_c[48]; backendText(T(STR_LINK_CTX_NOT_IN_SM), fmt_c, sizeof(fmt_c));
    snprintf(ctx_buf, sizeof(ctx_buf), fmt_c,
      g_tag.material[0] ? g_tag.material : "Bambu Tag");
  } else {
    snprintf(ctx_buf, sizeof(ctx_buf), "UID: %s", link_tag_uid);
  }
  lv_label_set_text(lbl_ctx, ctx_buf);
  lv_obj_set_style_text_color(lbl_ctx, lv_color_hex(UI_COL_CAPTION), 0);
  lv_obj_set_style_text_font(lbl_ctx, &lv_font_montserrat_ext_14, 0);
  lv_obj_set_style_text_align(lbl_ctx, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_ctx, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_ctx, 450);
  lv_obj_align(lbl_ctx, LV_ALIGN_TOP_MID, 0, 62);

  // One tile, the list; the ID and Cancel in the low row, as on New / Copy.
  // A new spool is made there, never here: Link only joins a tag to a spool
  // the inventory already has.
  entryTile(scr_link_entry, entryTileRect(0, 1), LV_SYMBOL_LIST, T(STR_BTN_FROM_LIST),
            [](lv_event_t *e) {
    // The inventory fetch takes seconds; it runs from the loop, then the
    // list or the vendor picker opens.
    link_list_fetch_pending = true;
  });
  entryBottomRow(scr_link_entry, T(STR_BTN_ENTER_ID), [](lv_event_t *e) {
    link_id_input[0] = '\0';
    showIdInputPopup(link_flow_is_bambu);
  }, [](lv_event_t *e) {
    link_popup_dismissed = true;
    closeLinkEntryPopup();
  });
}

// ============================================================
//  LEGACY: closeLinkList / showLinkList (nicht mehr aktiv genutzt)
// ============================================================
void closeLinkList() {
  releaseScreen(&scr_link_list);
  releaseScreen(&scr_link_entry);
  idPadRelease();
  releaseScreen(&scr_link_vendor);
  releaseScreen(&scr_link_mat);
  releaseScreen(&scr_link_mat_sub);
  releaseScreen(&scr_link_spools);
}

void showLinkList() {
  logSD("SHOW: LinkList (legacy)");
  // Wird nicht mehr direkt aufgerufen - Entry-Popup uebernimmt
  showLinkEntryPopup(false);
}

// ============================================================
//  UI BAUEN - Redesign Beta_0.4.100
// Main screen construction lives in ui/main_screen.cpp.

void hideSpoolFlowOverlays() {
  // The spool array is what every link overlay reads from, so freeing it while
  // one of them is still on screen leaves a list that renders from nothing and
  // a confirm button that dereferences a null pointer - a panic reboot, and
  // for a while the only explanation for three of them in one test session.
  //
  // Hidden first, because a hidden object takes no input: from this line on
  // the overlays cannot reach the freed array no matter what the user taps.
  // Deleting them here is not allowed - hideAllOverlays() is reached from
  // LVGL callbacks as well, so the delete is parked for the next loop pass.
  //
  // The copy flow reads the same array and lives on the same rules, so its
  // three screens and the new-tag popup are in the list: left out, they
  // stayed drawn on top of whatever was built next, with rows pointing into
  // the freed list.
  lv_obj_t *const link_scr[] = {
    scr_link_entry, scr_link_warn_a, scr_link_warn_b,
    scr_link_vendor, scr_link_mat, scr_link_mat_sub, scr_link_spools,
    scr_link_list, scr_link_confirm, scr_tag_move, scr_archive_left,
    scr_copy_entry, scr_copy_list, scr_copy_confirm, tagCreatePopupScreen(), dbPickScreen(),
    unknownSpoolPopupScreen()
  };
  for (unsigned i = 0; i < sizeof(link_scr) / sizeof(link_scr[0]); i++)
    if (link_scr[i]) {
      lv_obj_add_flag(link_scr[i], LV_OBJ_FLAG_HIDDEN);
      link_overlays_close_pending = true;
    }
  // The ID pad is the shared keypad (num_pad.h), hidden by navigation; its
  // flags still have to be cleared with the rest of the flow.
  if (id_input_open) link_overlays_close_pending = true;

  linkSpoolsFree();
}

void deleteSpoolFlowOverlays() {
  closeTagCreatePopup();
  closeUnknownSpoolPopup();
  dbPickClose();
  releaseScreen(&scr_link_confirm);
  releaseScreen(&scr_tag_move);
  releaseScreen(&scr_archive_left);
  releaseScreen(&scr_copy_entry);
  releaseScreen(&scr_copy_list);
  releaseScreen(&scr_copy_confirm);
}

// The spool list on screen, fetched and built again at the same filter level.
// From the loop only: it reaches the network and deletes a screen.
static void linkReloadSpoolList() {
  // Copies, because showFilteredSpoolList() writes into the buffers these
  // come from.
  char vendor[sizeof(link_list_vendor)], mat[sizeof(link_list_mat)], mat_full[sizeof(link_list_mat_full)];
  memcpy(vendor,   link_list_vendor,   sizeof(vendor));
  memcpy(mat,      link_list_mat,      sizeof(mat));
  memcpy(mat_full, link_list_mat_full, sizeof(mat_full));

  // The rows hold indexes into the array the fetch is about to free.
  if (scr_link_spools) { lv_obj_del(scr_link_spools); scr_link_spools = nullptr; }

  memcpy(s_lf_vendor,   vendor,   sizeof(s_lf_vendor));
  memcpy(s_lf_mat,      mat,      sizeof(s_lf_mat));
  memcpy(s_lf_mat_full, mat_full, sizeof(s_lf_mat_full));
  // The list it rebuilds: the archive stays the archive.
  linkFetchRun(link_flow_is_bambu, link_flow_is_bambu ? g_tag.material : "", s_lf_archived,
               LF_NEXT_RELOAD);
}

void handleSpoolFlowDeferredActions() {
  // A link list on its way from the backend worker.
  linkFetchTick();
  // First, so nothing below builds on top of an overlay that is already dead.
  // closeLinkOverlays() deletes exactly the nine screens hidden there and frees
  // the array again, which is a no-op the second time around.
  if (link_overlays_close_pending) {
    link_overlays_close_pending = false;
    logSD("Link flow: overlays closed after the spool list was freed");
    closeLinkOverlays();
    deleteSpoolFlowOverlays();
  }

  // ---- stepping between the link lists -----------------------------------
  if (link_nav_pending != LNAV_NONE) {
    const LinkNav nav = link_nav_pending;
    link_nav_pending = LNAV_NONE;
    // Every list below is built from this array. Gone between the tap and
    // this pass - a backend switch from the browser does that - there is
    // nothing left to step through, and the overlays went with it.
    if (link_spools) {
      // A copy, because showMaterialList() writes the name it is given into
      // link_selected_vendor - the buffer some of these would hand it.
      char vendor[sizeof(link_selected_vendor)];
      strncpy(vendor, link_selected_vendor, sizeof(vendor) - 1);
      vendor[sizeof(vendor) - 1] = '\0';
      switch (nav) {
        case LNAV_SPOOLS_BACK:
          if (scr_link_spools) { lv_obj_del(scr_link_spools); scr_link_spools = nullptr; }
          if (link_flow_is_bambu) {
            if (scr_link_entry) lv_obj_clear_flag(scr_link_entry, LV_OBJ_FLAG_HIDDEN);
          } else if (link_stage3_shown) {
            // NTAG: back to stage 3 if it was really shown, else to stage 2
            showMaterialSubList(vendor, link_selected_material);
          } else {
            showMaterialList(vendor);
          }
          break;
        case LNAV_MAT_BACK:
          if (scr_link_mat) { lv_obj_del(scr_link_mat); scr_link_mat = nullptr; }
          showVendorList();
          break;
        case LNAV_MAT_ROW:
          if (scr_link_mat) { lv_obj_del(scr_link_mat); scr_link_mat = nullptr; }
          showMaterialSubList(vendor, link_selected_material);
          break;
        case LNAV_MATSUB_BACK:
          if (scr_link_mat_sub) { lv_obj_del(scr_link_mat_sub); scr_link_mat_sub = nullptr; }
          showMaterialList(vendor);
          break;
        case LNAV_MATSUB_ROW:
          if (scr_link_mat_sub) { lv_obj_del(scr_link_mat_sub); scr_link_mat_sub = nullptr; }
          showFilteredSpoolList(vendor, link_selected_material, link_selected_material_full);
          break;
        case LNAV_VENDOR_ROW:
          if (scr_link_vendor) { lv_obj_del(scr_link_vendor); scr_link_vendor = nullptr; }
          showMaterialList(link_nav_vendor);
          break;
        case LNAV_NONE:
          break;
      }
    }
  }

  // ---- a row out of the cache was tapped ----------------------------------
  // Before the patch below, so a row is read before anything can write to it.
  if (link_row_refresh_pending >= 0) {
    const int idx = link_row_refresh_pending;
    link_row_refresh_pending = -1;
    // Between the tap and this pass a backend switch from the browser can have
    // taken the list away, and the screen with it.
    if (link_spools && idx < link_spool_count && scr_link_spools) {
      switch (linkRefreshRow(idx)) {
        case LINK_ROW_OK:
          linkRowChosen(idx);
          break;
        case LINK_ROW_CHANGED:
          link_list_changed_note = true;
          linkReloadSpoolList();
          break;
        case LINK_ROW_NETWORK:
          break;   // said by a popup, the list stays as it is
      }
    }
  }

  // ---- "Reload" under a list out of the cache ------------------------------
  if (link_reload_pending) {
    link_reload_pending = false;
    // The same guard as above: the list and its screen can be gone by now.
    if (link_spools && scr_link_spools) {
      spoolCacheForget("reload asked for");
      linkReloadSpoolList();
    }
  }

  // ---- what the flow's buttons parked ----------------------------------
  if (link_patch_pending) {
    link_patch_pending = false;
    // The warning popups and the numpad go first; doLinkPatch() then reaches
    // the backend and repaints the main screen.
    releaseScreen(&scr_link_warn_a);
    releaseScreen(&scr_link_warn_b);
    closeIdInputPopup();
    doLinkPatch(link_patch_id, link_patch_bambu);
  }
  if (link_list_fetch_pending) {
    link_list_fetch_pending = false;
    // Load and pre-filter spools, then start the appropriate flow.
    // A list that never arrived is not an empty one: the popup says why, and
    // the picker is not opened on nothing that reads as "no spools".
    linkFetchRun(link_flow_is_bambu, link_flow_is_bambu ? g_tag.material : "", false,
                 link_flow_is_bambu ? LF_NEXT_DIRECT_LIST     // Flow A: direct list
                                    : LF_NEXT_VENDOR_LIST);   // Flow B: 3-step
  }
  // The copy flow's own: the list it asked for, and the spool to create.
  copyFlowDeferredActions();
  // A new spool from the tag: its lookup and its creation.
  tagCreatePopupTick();
  // The Options of either card: the page that comes next, and the pads.
  spoolOptionsTick();
  // The empty spool taken off by hand: the mark on Tare follows it.
  tareOffsetTick();
  // A new spool from the filament database: its lists as they come in.
  dbPickTick();
  // ---- a tag another spool holds ------------------------------------------
  if (tagmove_ask_pending) {
    tagmove_ask_pending = false;
    // Two small requests, on the loop, before the question goes up.
    fetchSpoolSummary(s_move_from_id,  s_move_from_sum);
    fetchSpoolSummary(s_move_spool_id, s_move_to_sum);
    showTagMovePopup();
  }
  if (tagmove_close_pending) {
    tagmove_close_pending = false;
    releaseScreen(&scr_tag_move);
    if (tagmove_yes_pending) {
      tagmove_yes_pending = false;
      s_last_link_ok = false;
      runTagMove();
      // The move went through: offer to archive the spool it left behind. The
      // check reads the backend, so it runs here on the loop, not in a callback.
      if (s_last_link_ok) offerArchiveLeftSpool();
    }
  }

  // ---- the spool a moved tag left behind --------------------------------
  // Held back while the move's own follow-ups (the tag write, the second tag)
  // are still armed or their question is up, so the two never stack. In the
  // common case (both switches off) nothing is armed and the question shows
  // straight after the move, as the issue asks.
  if (archive_left_pending && tagwrite_after_link_id == 0 &&
      secondtag_after_link_id == 0 && !uiModalWaiting()) {
    archive_left_pending = false;
    showArchiveLeftPopup();
  }
  if (archive_left_close) {
    archive_left_close = false;
    releaseScreen(&scr_archive_left);
    if (archive_left_yes) {
      archive_left_yes = false;
      runArchiveLeft();
    }
  }

  // ---- a link that arrived from outside ---------------------------------
  if (s_remote_link_ms) {
    if (!tag_present || millis() - s_remote_link_ms > REMOTE_LINK_EXPECT_MS) {
      s_remote_link_ms = 0;
    } else if (sm_found && sm_id > 0) {
      s_remote_link_ms = 0;
      logSDf("Link: spool %d was bound from outside, arming the follow-ups", sm_id);
      armLinkFollowUps(sm_id, tagIsBambu(g_tag.tray_uuid));
    }
  }

  if (tagwrite_after_link_id > 0) {
    const int id = tagwrite_after_link_id;
    tagwrite_after_link_id = 0;
    // "Always" skips the question, not the answer: the write is parked the same
    // way and its result still appears, because a tag that silently failed to
    // take the record would be the worst of both.
    // A CFS write is always asked: it changes the tag's keys for good.
    if (tagwrite_after_link_fmt == TAG_FMT_CREALITY && tagwrite_after_link_check) {
      tagwrite_after_link_check = false;
      bool own = false, differs = false, serial_only = false;
      if (tagCrealityCheck(id, g_tag.uid_str, &own, &differs, &serial_only) && differs)
        showTagWriteAskPopupFmt(id, TAG_FMT_CREALITY, own ? 1 : (serial_only ? 3 : 2));
    }
    else if (tagwrite_after_link_fmt == TAG_FMT_CREALITY)  showTagWriteAskPopupFmt(id, TAG_FMT_CREALITY);
    else if (g_tagwrite_mode != TAGWRITE_ALWAYS)      showTagWriteAskPopup(id);
    // "Always" is about the scale's own records: a maker's is asked about,
    // its question says the old content is lost.
    else if (tagOnReaderHoldsForeign()) {
      logSD("Tag: holds a record the scale did not write, asked despite \"always\"");
      showTagWriteAskPopup(id);
    }
    else                                              startTagWriteNoAsk(id);
  }
  // Behind the tag write on purpose, and behind whatever it started. The
  // record goes onto the tag that is still lying on the reader, so asking for
  // the next one first would be asking the user to take it away mid write.
  //
  // "pending" is the state tagWriteTick() reports while a write is in flight;
  // the popup covers the question in front of it.
  if (secondtag_after_link_id > 0 &&
      !isTagWritePopupOpen() && strcmp(tagWriteState(), "pending") != 0) {
    const int id = secondtag_after_link_id;
    secondtag_after_link_id = 0;
    // Not on top of the numpad or the link entry. Both own the reader for
    // their own purpose, and the popup would take the next tag away from them.
    if (isConfirmPopupOpen() || isSpoolFlowIdInputOpen() || isSpoolFlowLinkEntryOpen()) {
      logSDf("TAG2: not asking for spool %d, another popup has the screen", id);
    } else {
      showSecondTagPopup(id, g_tag.uid_str);
    }
  }
  // Behind every other modal, and only when none is up: this explains a link
  // that already succeeded, so it can wait for the screen to be free rather
  // than stack on top of the tag write question.
  if (nativemissing_pending && !uiModalWaiting()) {
    nativemissing_pending = false;
    logSD("Link: selected tag source missing on this server, said so");
    showInfoPopup(STR_TF_NOREL_TITLE, STR_TF_NOREL_TEXT, INFO_WARN);
  }
  if (show_id_input_pending) {
    show_id_input_pending = false;
    idPadRelease();
    id_input_open = false;
    link_id_lookup_pending = 0;
    copy_id_lookup_pending = 0;
    // Clean up entry popups if they were hidden by X button
    if (scr_copy_entry && (lv_obj_has_flag(scr_copy_entry, LV_OBJ_FLAG_HIDDEN))) {
      lv_obj_del(scr_copy_entry); scr_copy_entry = nullptr;
    }
    if (scr_link_entry && (lv_obj_has_flag(scr_link_entry, LV_OBJ_FLAG_HIDDEN))) {
      lv_obj_del(scr_link_entry); scr_link_entry = nullptr;
    }
  }
  if (show_id_input_rebuild) {
    show_id_input_rebuild = false;
    link_id_lookup_pending = 0;
    copy_id_lookup_pending = 0;
    link_id_input[0] = '\0';
    // The old numpad goes first. From the loop this may be synchronous, and
    // it should be: the new one is built a few lines down, and two numpads
    // in the pool at once is room the spool list would have used.
    idPadRelease();
    // Free the link_spools buffer grown during the failed lookup so the next
    // lookup starts with a clean slate and no out-of-bounds risk.
    linkSpoolsFree();
    // Pump LVGL twice to flush all residual events from the deleted screen.
    lv_timer_handler();
    lv_timer_handler();
    // Clear all pending flags AFTER pump; residual confirm callbacks may have re-set them.
    link_id_lookup_pending = 0;
    copy_id_lookup_pending = 0;
    showIdInputPopup(link_flow_is_bambu);
  }
  if (newtag_open_pending) {
    newtag_open_pending = false;
    closeCopyListPopup();
    closeCopyEntryPopup();
    closeLinkEntryPopup();
    showTagCreatePopup();
  }
  if (copy_confirm_pending) {
    copy_confirm_pending = false;
    // The list the template was picked from stays, hidden, so that Cancel on
    // the confirmation goes back to it - the copy list or the picker's spool
    // list, whichever this came from. It used to delete the picker's, and
    // Cancel then ended the whole flow.
    if (scr_copy_list)   lv_obj_add_flag(scr_copy_list, LV_OBJ_FLAG_HIDDEN);
    if (scr_link_spools) lv_obj_add_flag(scr_link_spools, LV_OBJ_FLAG_HIDDEN);
    // The entry stood under the picker and would show through the scrim.
    if (scr_copy_entry)  lv_obj_add_flag(scr_copy_entry, LV_OBJ_FLAG_HIDDEN);
    showCopyConfirmPopup(copy_confirm_spool_id, copy_confirm_fid, copy_confirm_name,
                        copy_confirm_remaining, copy_confirm_initial, copy_confirm_spool_w,
                        &copy_confirm_look);
  }
  // link_id_lookup_pending removed - direct call in callback (was causing PANIC)
  if (link_id_lookup_pending > 0 && scr_link_warn_a == nullptr && scr_link_warn_b == nullptr) {
    int pid = link_id_lookup_pending;
    bool pbambu = link_id_lookup_is_bambu;
    link_id_lookup_pending = 0;
    // The pad stays open during the lookup: a refusal is written into its
    // answer line, and only a spool that was found closes it.
    linkIdLookupAndPatch(pid, pbambu);
  }
  if (copy_id_lookup_pending > 0) {
    int cid = copy_id_lookup_pending;
    copy_id_lookup_pending = 0;
    // Fetch spool data for copy confirm - done in loop to avoid stack overflow in lambda.
    JsonDocument cdoc;
    DeserializationError derr2 = DeserializationError::Ok;
    int hcode = serverReachNote(backendGetSpoolJson(cfg_spoolman_base, cid, cdoc, 5000, &derr2), true);
    if (hcode != 200) {
      idPadSay(T(serverReachIsNetworkFailure(hcode) ? STR_NO_CONNECTION : STR_LINK_ID_NOT_FOUND),
               true);
    } else {
      if (!derr2) {
        int cfid   = cdoc["filament"]["id"] | 0;
        float cini = cdoc["filament"]["weight"] | 1000.0f;
        float cspw = spoolTare(cdoc);
        float crem = cdoc["remaining_weight"] | 0.0f;
        const char *cfname = cdoc["filament"]["name"] | "?";
        const char *cfmat  = cdoc["filament"]["material"] | "";
        const char *cfvnd  = cdoc["filament"]["vendor"]["name"] | "";
        char ctmpl[80];
        char cjoined[64];
        joinMaterialName(cfmat, cfname, cjoined, sizeof(cjoined));
        snprintf(ctmpl, sizeof(ctmpl), "%s (%s)", cjoined, cfvnd);
        idPadRelease();
        id_input_open = false;   // the pad is gone; NFC lookups may run again
        CopyLook look = {};
        snprintf(look.material, sizeof(look.material), "%s", cfmat);
        snprintf(look.name,     sizeof(look.name),     "%s", cfname);
        snprintf(look.vendor,   sizeof(look.vendor),   "%s", cfvnd);
        const char *ccol = cdoc["filament"]["color_hex"] | "";
        if (ccol[0] == '#') ccol++;
        if (ccol[0]) snprintf(look.color_hex, sizeof(look.color_hex), "#%s", ccol);
        showCopyConfirmPopup(cid, cfid, ctmpl, crem, cini, cspw, &look);
      } else {
        idPadSay(T(STR_LINK_JSON_ERR), true);
      }
    }
  }
}

void setSpoolFlowIdInputOpen(bool open) {
  id_input_open = open;
}

bool isSpoolFlowIdInputOpen() {
  return id_input_open;
}

bool isSpoolFlowLinkEntryOpen() {
  return scr_link_entry != nullptr;
}
