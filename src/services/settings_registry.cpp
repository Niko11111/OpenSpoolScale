#include "services/settings_registry.h"

#include <Arduino.h>
#include <cstring>

// bambuddy_api.h pulls in ArduinoJson, which must be parsed before lang.h
// defines T() - ArduinoJson uses T as a template parameter and the macro turns
// its headers into nonsense. Same ordering rule as everywhere else that needs
// both.
#include "services/bambuddy_api.h"

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "hardware/scale_state.h"
#include "hardware/sd_logger.h"
#include "services/ams_assign.h"
#include "services/auto_weight_state.h"
#include "services/ams_source.h"
#include "services/backend.h"
#include "services/backend_profiles.h"
#include "services/drying_config.h"
#include "services/load_cell.h"
#include "services/prefs_store.h"
#include "services/tag_field.h"
#include "services/user_options.h"

// Only for the LV_SYMBOL_* strings, which are plain UTF-8 literals. Two other
// services already include it for the same kind of reason.
#include <lvgl.h>

// The two tag summaries are text formatting that lives beside the name tables
// of their screen; the table only points at them for a subtitle.
#include "ui/tag_settings_screen.h"

// Last on purpose, see the note above bambuddy_api.h.
#include "lang.h"

// ---------------------------------------------------------------------------
//  Hooks the table points at
// ---------------------------------------------------------------------------

// card_uids only means anything on a field with a list format, which is
// card_uids alone. With any other field selected there is no setting there to
// explain, so the row is absent rather than disabled.
static bool appliesCardUids() { return tagFieldIsList(); }

// The second tag question only where a second tag has somewhere to go. Asked
// of the source rather than of the server, because this runs from the screen
// build and from the web page and must not reach the network - see the comment
// on tagFieldHoldsSeveral(). The server half is settled later, by
// backendCanHoldSecondTag(), at the moment the question would be asked.
static bool appliesSecondTag() { return tagFieldHoldsSeveral(); }

// A companion field is a question only beside the native tags: on an extra
// field as the tag field, that field is the binding and always written.
static bool appliesTagComp() { return tagFieldIsNative() && !backendProfileFixedTags(); }

// The fields the scale keeps on the server, and the chip uid beside them: on a
// service that keeps its tags itself there is nothing to choose or to create.
static bool appliesOwnFields() { return !backendProfileFixedTags(); }

// Indexed by TagCompanion. The field names are what the user sees on the
// Spoolman side and read the same in every language.
static const uint16_t OPT_TAG_COMP[] = {
  STR_TAG_COMP_OFF, STR_TAG_COMP_TAG, STR_TAG_COMP_NFCID
};

// The two fields the scale needs, named rather than described: the field names
// are what the user sees on the Spoolman side and are not translated. The tag
// field is whichever one is selected, so the row says which without being
// opened.
static const char* subExtraFields() {
  static char buf[64];
  // The Happy Hare field joins the list only while the switch that writes it
  // is on, which is the same rule the screen behind this row applies. Naming a
  // field the scale does not need would send the user creating columns.
  // The native tags have no key; they are named as the tag field screen does.
  snprintf(buf, sizeof(buf), "%s, " LAST_DRIED_FIELD "%s",
           tagFieldIsNative() ? T(STR_TF_NATIVE) : tagFieldKeyName(),
           g_hw_uid_write ? ", " RFID_TAG_FIELD : "");
  return buf;
}

// An older BamBuddy has no field for a drying date, so the scale needs
// somewhere to put one. A newer one has its own (#2863) and the date goes
// there whatever is set here, so none of the three can be picked then. The
// Spoolman route only exists while BamBuddy is actually proxying to a
// Spoolman server - past BamBuddy, into the same database.
static bool bbDriedOptOk(uint8_t value) {
  if (bbHasDriedField()) return false;
  if (value != BB_DRIED_SPOOLMAN) return true;
  return (bbInventoryMode() == BB_INV_SPOOLMAN) && bbSpoolmanUrl()[0];
}

// The bay picker on Spoolman needs somewhere to send the answer.
static bool appliesSmAmsAsk() { return amsSourceConfigured() && !backendProfileIsOnline(); }

static const uint16_t OPT_BB_DRIED[] = {
  STR_BB_DRIED_OFF, STR_BB_DRIED_SPOOLMAN, STR_BB_DRIED_NOTE
};

// The row names where the date really goes: BamBuddy's own field when the
// server has one, otherwise the route chosen here.
static const char* bbDriedSub() {
  if (bbHasDriedField()) return T(STR_BB_DRIED_NATIVE);
  return T((StringID)OPT_BB_DRIED[g_bb_dried_target < BB_DRIED_COUNT ? g_bb_dried_target : BB_DRIED_NOTE]);
}

static const uint16_t OPT_AMS_MODE[] = {
  STR_AMS_MODE_OFF, STR_AMS_MODE_ASK, STR_AMS_MODE_ALWAYS
};

// ---- Spools & scale ------------------------------------------------------

// The load cell rows: bag, sending, tare, calibration and grams only mean
// something with a load cell. The scale switch itself stays, it is where the
// scale gets turned back on.
static bool appliesScale() { return g_scale_fitted; }

static const char* drySub() {
  static const uint16_t MODE[] = { STR_DRY_MODE_OFF, STR_DRY_MODE_MATERIAL, STR_DRY_MODE_MANUAL };
  return T((StringID)MODE[g_dry_mode < 3 ? g_dry_mode : 0]);
}

static const char* tagWriteSub() {
  static char buf[64];
  tagWriteSummary(buf, sizeof(buf));
  return buf;
}

static bool tagWriteActive() { return g_tagwrite_mode != TAGWRITE_OFF; }

static const char* tagReadSub() {
  static char buf[64];
  tagReadSummary(buf, sizeof(buf));
  return buf;
}

// The subtitle names the two sources, and they differ per backend.
static const char* lastUsedSub() {
  return T(backendIsFilaMan()  ? STR_BTN_LASTUSED_MODE_SUB_FM
         : backendIsBamBuddy() ? STR_BTN_LASTUSED_MODE_SUB_BB
                               : STR_BTN_LASTUSED_MODE_SUB);
}

// 0 g is how a user says there is no bag.
static const char* bagSub() {
  static char buf[32];
  if (bagInUse()) snprintf(buf, sizeof(buf), T(STR_BAG_CURRENT), bag_weight_g);
  else            snprintf(buf, sizeof(buf), "%s", T(STR_BAG_OFF_SUB));
  return buf;
}

// "Rated load 2 kg", or that none is set and nothing is checked.
static const char* loadCellSub() {
  static char buf[64];
  if (loadCellKg() == 0) {
    copyT(buf, sizeof(buf), STR_LOAD_CELL_SUB_NONE);
  } else {
    char kg[LOAD_CELL_NAME_BYTES];
    loadCellOptionName(g_load_cell, kg, sizeof(kg));
    // Until a calibration under this firmware left its own zero, a tare
    // under load can hide part of the load, and the row says what fixes it.
    const bool full = loadCellCalZeroKnown();
    snprintf(buf, sizeof(buf), T(full ? STR_LOAD_CELL_SUB : STR_LOAD_CELL_SUB_NO_ZERO), kg);
  }
  return buf;
}

static bool loadCellSet() { return loadCellKg() != 0; }

// Into the log, so a notice or a refusal later can be read against the size
// that was set at the time.
static void loadCellChanged() {
  logSDf("Load cell: rated load set to %u kg (0 = not set)", (unsigned)loadCellKg());
  // Said where it is decided, so a later "no notice under a tared spool" can
  // be read against it: without the calibration's own zero the tare's counts.
  if (loadCellKg() != 0 && !loadCellCalZeroKnown()) {
    logSD("Load cell: no calibration zero yet, the load counts from the last tare until "
          "the scale is calibrated again");
  }
}

static const char* calSub() {
  static char buf[32];
  snprintf(buf, sizeof(buf), T(STR_CAL_FACTOR_SHORT), cal_factor);
  return buf;
}

// What a switch of the weighing changes beyond its own value. The weight
// button and the tare mark are screen objects, so the loop redraws them
// (deferred_actions.h): a change from the browser arrives in a web handler.
static void autoWeightChanged() {
  auto_weight_stable_ms = 0;
  auto_weight_last_val = -9999.0f;
  logSDf("Auto-Weight: switched %s", g_auto_weight ? "on" : "off");
  auto_weight_switched_pending = true;
}

static void autoTareChanged() {
  logSDf("Auto-tare switched %s", g_auto_tare ? "on" : "off");
  tare_mark_sync_pending = true;
}

// Through setScaleFitted() for the readings it drops on the way down. The
// device's own tap goes there directly (OPEN_SCALE_FITTED); this is the
// browser's way in.
static void scaleFittedChanged() { setScaleFitted(g_scale_fitted); }

// ---------------------------------------------------------------------------
//  The table
//
//  Order is the order both interfaces show. Fields in declaration order:
//    id / kind / scope / store
//    str_name / str_sub / str_info / icon
//    def / opt_count / opt_str
//    applies / sub_fn / on_change / opens / opt_ok / active_if_set
//    reload_page, section, sides, active_fn - left out where 0
// ---------------------------------------------------------------------------
const SettingDesc SETTINGS[] = {

  // ---- Spoolman ----------------------------------------------------------

  // Extra fields. No help circle: it had none, and the subtitle already names
  // the two fields, which is the whole content the popup would have had.
  { "sp_fields", SET_SUBMENU, SC_SPOOLMAN, nullptr,
    STR_EXTRA_FIELDS_TITLE, 0, 0, LV_SYMBOL_LIST,
    0, 0, nullptr,
    appliesOwnFields, subExtraFields, nullptr, OPEN_SP_EXTRA_FIELDS, nullptr, false },

  // The companion field beside the native tags: extra.tag for OpenSpoolman
  // or extra.nfc_id for tools of one's own. Right under the fields because it
  // is one more field the scale may write. The id is the NVS key
  // tagFieldAutoSelect() decides the default under (TAG_COMP_KEY). A screen of
  // its own on the device, a plain choice on the web.
  { TAG_COMP_KEY, SET_ENUM, SC_SPOOLMAN, &g_tag_comp,
    STR_TAG_COMP, 0, STR_TAG_COMP_INFO, LV_SYMBOL_SHUFFLE,
    TAG_COMP_OFF, TAG_COMP_COUNT, OPT_TAG_COMP,
    appliesTagComp, nullptr, nullptr, OPEN_TAG_COMP, nullptr, true },

  // Linking more than one tag to a spool. Below the extra fields because it
  // depends on one of them being selected, and because it is the rarer setting.
  { "cu_write", SET_BOOL, SC_SPOOLMAN, &g_card_uids_write,
    STR_CU_WRITE, STR_CU_WRITE_SUB, STR_CU_WRITE_INFO, LV_SYMBOL_PLUS,
    0, 0, nullptr,
    appliesCardUids, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // The bay picker after weighing, through the AMS source. Only once one is
  // set up; same name and subtitle as BamBuddy's row, its own explanation,
  // because a different server acts on the printer here.
  { "sm_ams_ask", SET_BOOL, SC_SPOOLMAN, &g_sm_ams_pick_ask,
    STR_BBAMS_ASK, STR_BBAMS_ASK_SUB, STR_SMAMS_ASK_INFO, LV_SYMBOL_SHUFFLE,
    0, 0, nullptr,
    appliesSmAmsAsk, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // The unit as the location, written with every assignment. Beside the
  // picker's switch because it acts on the same answer.
  { "sm_ams_loc", SET_BOOL, SC_SPOOLMAN, &g_sm_ams_loc,
    STR_SMAMS_LOC, STR_SMAMS_LOC_SUB, STR_SMAMS_LOC_INFO, LV_SYMBOL_HOME,
    1, 0, nullptr,
    appliesSmAmsAsk, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // The tag on the other flange. Beside the row above because both answer the
  // same question - more than one tag per spool - and SC_ALL because FilaMan
  // has a second slot of its own since 1.3.1. It therefore heads the list in
  // FilaMan mode too, which is where it belongs: it is about linking, and
  // everything below it is about weighing.
  { "tag2_ask", SET_BOOL, SC_ALL, &g_tag2_ask,
    STR_TAG2_ASK, STR_TAG2_ASK_SUB, STR_TAG2_ASK_INFO, LV_SYMBOL_COPY,
    0, 0, nullptr,
    appliesSecondTag, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // The card for a spool the inventory does not know. Beside the second tag
  // because both are questions the scale asks on its own around a link.
  { "unk_ask", SET_BOOL, SC_ALL, &g_unk_ask,
    STR_UNK_ASK, STR_UNK_ASK_SUB, STR_UNK_ASK_INFO, LV_SYMBOL_BELL,
    1, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // Copying the hardware uid into the field Happy Hare reads. Offered on every
  // server the user runs, unlike the row above: it hangs on no tag field,
  // because it writes beside the binding rather than into it.
  //
  // Deliberately not hidden when the server has no rfid_tag field. That would
  // need a probe from inside a screen build, and it would be a dead end - the
  // row is how the field gets created in the first place. The write checks
  // instead, and says so in the log.
  { "hw_uid_write", SET_BOOL, SC_SPOOLMAN, &g_hw_uid_write,
    STR_HW_UID_WRITE, STR_HW_UID_WRITE_SUB, STR_HW_UID_WRITE_INFO, LV_SYMBOL_UPLOAD,
    0, 0, nullptr,
    appliesOwnFields, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // ---- FilaMan -----------------------------------------------------------

  // Link without asking. The subtitle carries the condition, because the
  // setting only ever acts when the spool was already on the scale.
  { "flm_autolink", SET_BOOL, SC_FILAMAN, &g_flm_autolink,
    STR_FLM_AUTOLINK, STR_FLM_AUTOLINK_SUB, STR_FLM_AUTOLINK_INFO, LV_SYMBOL_CHARGE,
    0, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // Weigh without a tag. Under auto link because both decide what happens when
  // a remote link arrives; this one covers the case where no tag exists.
  { "flm_tagless", SET_BOOL, SC_FILAMAN, &g_flm_tagless,
    STR_FLM_TAGLESS, STR_FLM_TAGLESS_SUB, STR_FLM_TAGLESS_INFO, LV_SYMBOL_DRIVE,
    1, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // Write the tag on a remote trigger. Third in the row because all three
  // answer the same question: what happens when a link arrives from the web.
  { "flm_write", SET_BOOL, SC_FILAMAN, &g_flm_remote_write,
    STR_FLM_REMOTE_WRITE, STR_FLM_REMOTE_WRITE_SUB, STR_FLM_REMOTE_WRITE_INFO,
    LV_SYMBOL_EDIT,
    1, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // Which fields the scale writes and what it leaves to the Bambu Lab plugin.
  // Its own screen because the two switches in it need room for what they cost.
  { "flm_fields", SET_SUBMENU, SC_FILAMAN, nullptr,
    STR_FLM_FIELDS, STR_FLM_FIELDS_SUB, STR_FLM_FIELDS_INFO, LV_SYMBOL_GPS,
    0, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_FLM_FIELDS, nullptr, false },

  // Auto AMS assignment. A mode, not a switch, and its screen also carries the
  // window length and the timeout behaviour - so the row leads there rather
  // than cycling the value. It still reads as active while a mode is set,
  // which is what active_if_set is for.
  //
  // The mode name goes in the subtitle, never in the arrow: a whole word there
  // runs through the help circle - "Nachfragen" is 85 px and the gap is 42.
  // Listing opt_str is what lets settingSubtitle() build "Auto assign - Ask"
  // without a function that reaches into the screens for the name.
  { "ams_mode", SET_SUBMENU, SC_FILAMAN, &g_ams_mode,
    STR_AMS_TITLE, STR_AMS_SUB, STR_AMS_INFO, LV_SYMBOL_LOOP,
    AMS_OFF, AMS_MODE_COUNT, OPT_AMS_MODE,
    nullptr, nullptr, nullptr, OPEN_AMS_ASSIGN, nullptr, true },

  // ---- BamBuddy ----------------------------------------------------------

  // Where the drying date goes. A real three way choice, so the web can render
  // it as one - the device keeps its own screen, which shows why the Spoolman
  // route is unavailable rather than just hiding it.
  { "bb_dried", SET_ENUM, SC_BAMBUDDY, &g_bb_dried_target,
    STR_BB_DRIED_TITLE, 0, STR_BB_DRIED_INFO, LV_SYMBOL_TINT,
    BB_DRIED_NOTE, BB_DRIED_COUNT, OPT_BB_DRIED,
    nullptr, bbDriedSub, nullptr, OPEN_BB_DRIED, bbDriedOptOk, false },

  // The bay picker after weighing. A plain switch: BamBuddy knows only "ask"
  // and "off" here, because without a time window there is no third thing an
  // "always" could mean.
  { "bb_ams_ask", SET_BOOL, SC_BAMBUDDY, &g_ams_pick_ask,
    STR_BBAMS_ASK, STR_BBAMS_ASK_SUB, STR_BBAMS_ASK_INFO, LV_SYMBOL_SHUFFLE,
    0, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false },

  // ---- FilaMan and BamBuddy ----------------------------------------------

  // Who may show the web interface in a frame (issue #78). Last, because it
  // is about the backend's page rather than about a spool. Both backends
  // that embed the scale, so web_server.cpp reads it only in those modes.
  // The help text carries the warning; see g_embed_any for the trade.
  { "embed_any", SET_BOOL, SC_FILAMAN | SC_BAMBUDDY, &g_embed_any,
    STR_EMBED_ANY, STR_EMBED_ANY_SUB, STR_EMBED_ANY_INFO, LV_SYMBOL_EYE_OPEN,
    0, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false, true },

  // ---- Spools & scale ----------------------------------------------------
  //
  // The screen of that name, in its order, and the section of the same name in
  // the browser. Where a row opens a screen, the id is the key that screen
  // keeps its main value under and the store stays null: that screen loads
  // and writes it, the table only places the row. The first five switches
  // load from here, with the defaults loadPrefs() used to spell out.

  // The browser has a tab of its own for drying, so this row is the device's.
  { "dry_mode", SET_SUBMENU, SC_ALL, nullptr,
    STR_BTN_DRYING_REMINDER, 0, 0, LV_SYMBOL_WARNING,
    0, 0, nullptr,
    nullptr, drySub, nullptr, OPEN_DRYING, nullptr, false,
    false, SEC_SCALE, SIDES_DEVICE },

  { "auto_loc_popup", SET_BOOL, SC_ALL, &g_auto_loc_popup,
    STR_BTN_AUTO_LOC_POPUP, 0, 0, LV_SYMBOL_GPS,
    0, 0, nullptr,
    nullptr, nullptr, nullptr, OPEN_NONE, nullptr, false,
    false, SEC_SCALE },

  // What goes on a tag is an agreement between the tag and whoever reads it,
  // and no backend ever sees it: SC_ALL. Green while writing is on.
  { "tagwr_mode", SET_SUBMENU, SC_ALL, nullptr,
    STR_TW_OPT_ASK, 0, 0, LV_SYMBOL_EDIT,
    0, 0, nullptr,
    nullptr, tagWriteSub, nullptr, OPEN_TAG_WRITE, nullptr, false,
    false, SEC_SCALE, SIDES_BOTH, tagWriteActive },

  // Two families behind one row, so the id is the row's and no key.
  { "tag_read", SET_SUBMENU, SC_ALL, nullptr,
    STR_TAGS_READ_TITLE, 0, 0, LV_SYMBOL_DOWNLOAD,
    0, 0, nullptr,
    nullptr, tagReadSub, nullptr, OPEN_TAG_READ, nullptr, false,
    false, SEC_SCALE },

  { "lu_mode", SET_SUBMENU, SC_ALL, nullptr,
    STR_BTN_LASTUSED_MODE, 0, 0, LV_SYMBOL_SAVE,
    0, 0, nullptr,
    nullptr, lastUsedSub, nullptr, OPEN_LAST_USED, nullptr, false,
    false, SEC_SCALE },

  // From here down the hardware block, only with a load cell. The bag weight
  // opens it: the one row that says how the user weighs, not what the device
  // has.
  { "bag_weight", SET_SUBMENU, SC_ALL, nullptr,
    STR_BTN_BAGWEIGHT, 0, 0, LV_SYMBOL_DRIVE,
    0, 0, nullptr,
    appliesScale, bagSub, nullptr, OPEN_BAG, nullptr, false,
    false, SEC_SCALE },

  // Sending the weight on its own. Also a switch in the weight popup, where
  // it is wanted on the spot (autoWeightSwitch()); here is where it is looked
  // for as a setting.
  { "auto_weight", SET_BOOL, SC_ALL, &g_auto_weight,
    STR_WP_AUTO_ROW, STR_WP_AUTO_SUB, STR_AUTO_WEIGHT_INFO, LV_SYMBOL_REFRESH,
    0, 0, nullptr,
    appliesScale, nullptr, autoWeightChanged, OPEN_NONE, nullptr, false,
    false, SEC_SCALE },

  { "auto_tare", SET_BOOL, SC_ALL, &g_auto_tare,
    STR_BTN_AUTO_TARE, 0, STR_BTN_AUTO_TARE_INFO, LV_SYMBOL_REFRESH,
    AUTO_TARE_DEFAULT, 0, nullptr,
    appliesScale, nullptr, autoTareChanged, OPEN_NONE, nullptr, false,
    false, SEC_SCALE },

  // The load cell's rated capacity (issue #116), beside the calibration in
  // both interfaces: both are set once, with the hardware. A choice of seven,
  // so a picker on the device. Not set by default, which checks nothing - an
  // updated scale behaves exactly as before. Green while a size is set.
  { "cell_cap", SET_ENUM, SC_ALL, &g_load_cell,
    STR_LOAD_CELL, 0, STR_LOAD_CELL_INFO, LV_SYMBOL_DOWNLOAD,
    LOAD_CELL_NOT_SET, LOAD_CELL_OPTION_COUNT, nullptr,
    appliesScale, loadCellSub, loadCellChanged, OPEN_LOAD_CELL, nullptr, false,
    false, SEC_SCALE, SIDES_BOTH, loadCellSet },

  // Right above the switch that says whether there is a scale at all:
  // calibration is set up once, with the hardware. It needs a weight on the
  // pad, so the browser shows the row without a control.
  { "cal_factor", SET_SUBMENU, SC_ALL, nullptr,
    STR_BTN_CALIBRATE, 0, 0, LV_SYMBOL_EDIT,
    0, 0, nullptr,
    appliesScale, calSub, nullptr, OPEN_CALIBRATE, nullptr, false,
    false, SEC_SCALE },

  // How the weight is shown, set once and then left alone. On unless someone
  // turned it off.
  { "whole_gram", SET_BOOL, SC_ALL, &g_whole_gram,
    STR_WHOLE_GRAM, STR_WHOLE_GRAM_SUB, 0, LV_SYMBOL_EYE_OPEN,
    1, 0, nullptr,
    appliesScale, nullptr, nullptr, OPEN_NONE, nullptr, false,
    false, SEC_SCALE },

  // The way back from a calibration taken while the ADC was off the bus:
  // every reading was -1 then, and no amount of re-tareing fixes it. Asks
  // first; the reset runs on the loop (cal_reset_pending).
  { "cal_reset", SET_SUBMENU, SC_ALL, nullptr,
    STR_CAL_RESET_ROW, STR_CAL_RESET_ROW_SUB, 0, LV_SYMBOL_TRASH,
    0, 0, nullptr,
    appliesScale, nullptr, nullptr, OPEN_CAL_RESET, nullptr, false,
    false, SEC_SCALE },

  // Last, because it decides what the rest of this list even shows - and on a
  // device that has a scale nobody ever needs it. A switch, loaded here with
  // the default every device without the key has: a scale. Its tap on the
  // device asks for the restart, so the screen carries it out
  // (OPEN_SCALE_FITTED).
  { "scale_fitted", SET_BOOL, SC_ALL, &g_scale_fitted,
    STR_SCALE_FITTED, 0, STR_SCALE_FITTED_INFO, LV_SYMBOL_SETTINGS,
    1, 0, nullptr,
    nullptr, nullptr, scaleFittedChanged, OPEN_SCALE_FITTED, nullptr, false,
    false, SEC_SCALE },
};

const size_t SETTINGS_COUNT = sizeof(SETTINGS) / sizeof(SETTINGS[0]);

// ---------------------------------------------------------------------------
//  Access
// ---------------------------------------------------------------------------

uint8_t settingGet(const SettingDesc &s) {
  if (!s.store) return 0;
  if (s.kind == SET_BOOL) return *(bool *)s.store ? 1 : 0;
  return *(uint8_t *)s.store;
}

void settingSet(const SettingDesc &s, uint8_t v) {
  if (!s.store) return;

  if (s.kind == SET_BOOL) {
    const bool b = (v != 0);
    *(bool *)s.store = b;
    prefsPutBool(s.id, b);
  } else {
    // The value arrives off the network now, so the range is checked here
    // rather than trusted. A stored value past the end of opt_str would read
    // past the table on the next render.
    if (s.opt_count && v >= s.opt_count) return;
    *(uint8_t *)s.store = v;
    prefsPutUChar(s.id, v);
  }

  if (s.on_change) s.on_change();
}

const SettingDesc* settingById(const char *id) {
  if (!id || !id[0]) return nullptr;
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    if (!strcmp(SETTINGS[i].id, id)) return &SETTINGS[i];
  }
  return nullptr;
}

bool settingVisible(const SettingDesc &s) {
  uint8_t here = backendIsFilaMan()  ? SC_FILAMAN
               : backendIsBamBuddy() ? SC_BAMBUDDY
                                     : SC_SPOOLMAN;
  if (!(s.scope & here)) return false;
  if (s.applies && !s.applies()) return false;
  return true;
}

bool settingActive(const SettingDesc &s) {
  if (s.kind == SET_BOOL) return settingGet(s) != 0;
  if (s.active_fn) return s.active_fn();
  return s.active_if_set && settingGet(s) != 0;
}

void settingSubtitle(const SettingDesc &s, char *out, size_t out_size) {
  if (!out || out_size == 0) return;
  out[0] = '\0';

  if (s.sub_fn) {
    strncpy(out, s.sub_fn(), out_size - 1);
    out[out_size - 1] = '\0';
    backendTextOnline(out, out, out_size);
    return;
  }

  // The name of the value currently held, when the row has a list of them.
  const char *opt = nullptr;
  if (s.opt_str && s.opt_count) {
    const uint8_t v = settingGet(s);
    if (v < s.opt_count) opt = T((StringID)s.opt_str[v]);
  }

  const char *sub = s.str_sub ? T((StringID)s.str_sub) : nullptr;

  if (sub && opt)      snprintf(out, out_size, "%s - %s", sub, opt);
  else if (sub)        strncpy(out, sub, out_size - 1);
  else if (opt)        strncpy(out, opt, out_size - 1);
  out[out_size - 1] = '\0';
  backendTextOnline(out, out, out_size);
}

void settingsLoadAll() {
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDesc &s = SETTINGS[i];
    if (!s.store) continue;
    if (s.kind == SET_BOOL) {
      *(bool *)s.store = prefsGetBool(s.id, s.def != 0);
    } else {
      uint8_t v = prefsGetUChar(s.id, s.def);
      // A value past the end of the list would read past opt_str on the first
      // render. NVS survives a downgrade, so this is not hypothetical.
      if (s.opt_count && v >= s.opt_count) v = s.def;
      *(uint8_t *)s.store = v;
    }
  }
}
