#include "tag_settings_screen.h"

#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "hardware/nfc.h"
#include "hardware/sd_logger.h"
#include "info_popup.h"
#include "navigation.h"
#include "option_picker.h"
#include "services/prefs_store.h"
#include "services/tag_read_mode.h"
#include "services/tag_write.h"
#include "services/user_options.h"
#include "theme.h"
#include "ui_common.h"
#include "lang.h"

// ---- Names of the values -------------------------------------------------

// The write formats in the order the picker lists them, the most used first
// (Nikolai, 03.12.2026): OpenSpool, what the filament managers read; TigerTag
// for its own apps and printers; ACE, which only ever talks to the printer;
// FilaMan last, OpenSpool under FilaMan's name. The web page lists them
// in the same order (page_tags_opts.cpp, page_tags.cpp).
static const uint8_t FMT_ORDER[] = { TAG_FMT_OPENSPOOL, TAG_FMT_TIGERTAG, TAG_FMT_ACE, TAG_FMT_FILAMAN };
static const StringID FMT_NAME[] = { STR_TW_FMT_OPENSPOOL, STR_TW_FMT_TIGERTAG, STR_TW_FMT_ACE, STR_TW_FMT_FILAMAN };
static const StringID FMT_SUB[]  = { STR_TWF_OPENSPOOL_SUB, STR_TWF_TIGERTAG_SUB, STR_TWF_ACE_SUB, STR_TWF_FILAMAN_SUB };
static constexpr uint8_t FMT_COUNT = sizeof(FMT_ORDER);
static_assert(sizeof(FMT_NAME) / sizeof(FMT_NAME[0]) == FMT_COUNT &&
              sizeof(FMT_SUB) / sizeof(FMT_SUB[0]) == FMT_COUNT, "one name and line per format");

// Indexed by value: TAGWRITE_OFF, _ASK, _ALWAYS; TIGER_WEIGHT_*; TagReadMode.
static const StringID MODE_NAME[]  = { STR_TW_MODE_OFF, STR_TW_MODE_ASK, STR_TW_MODE_ALWAYS };
static const StringID MODE_SUB[]   = { STR_TWM_OFF_SUB, STR_TWM_ASK_SUB, STR_TWM_ALWAYS_SUB };
static const StringID TIGER_NAME[] = { STR_TW_MODE_OFF, STR_TTW_OWN, STR_TTW_ALL };
static const StringID TIGER_SUB[]  = { STR_TTW_OFF_SUB, STR_TTW_OWN_SUB, STR_TTW_ALL_SUB };
static const StringID READ_NAME[]  = { STR_W_TAGRD_AUTO, STR_W_TAGRD_ON, STR_W_TAGRD_OFF };
static constexpr uint8_t THREE_WAY = 3;

static const char* formatName(uint8_t fmt) {
  for (uint8_t i = 0; i < FMT_COUNT; i++) if (FMT_ORDER[i] == fmt) return T(FMT_NAME[i]);
  return tagFormatLabel(fmt);
}

static const char* nameOf(const StringID* names, uint8_t value) {
  return T(names[value < THREE_WAY ? value : 0]);
}

void tagWriteSummary(char* out, size_t n) {
  if (g_tagwrite_mode == TAGWRITE_OFF) { snprintf(out, n, "%s", T(STR_TW_MODE_OFF)); return; }
  snprintf(out, n, "%s - %s", nameOf(MODE_NAME, g_tagwrite_mode), formatName(g_tagwrite_fmt));
}

void tagReadSummary(char* out, size_t n) {
  const uint8_t c = tagReadModeOf(TAG_READ_CREALITY), s = tagReadModeOf(TAG_READ_SNAPMAKER);
  // QIDI first, the family this firmware is built for; then upstream's line.
  const int used = snprintf(out, n, "QIDI %s, ", nameOf(READ_NAME, tagReadModeOf(TAG_READ_QIDI)));
  if (used < 0 || (size_t)used >= n) return;
  if (c == s) snprintf(out + used, n - used, T(STR_TR_SUMMARY_SAME), nameOf(READ_NAME, c));
  else snprintf(out + used, n - used, T(STR_TR_SUMMARY), nameOf(READ_NAME, c), nameOf(READ_NAME, s));
}

// ---- Rows ----------------------------------------------------------------

// A value row: its title, the help behind its "?", the value it shows, whether
// that value does something (border and value green), the picker it opens.
struct ValueRow {
  StringID    title;
  StringID    info;
  const char* value;
  bool        active;
  TagPicker   picker;
};

// A setting of more than on and off: its value as the subtitle, the arrow to
// its picker.
static void addValueRow(lv_obj_t* list, const char* icon, const ValueRow& row) {
  lv_obj_t* help = nullptr;
  lv_obj_t* btn = makeListBtn(list, icon, T(row.title), row.value, row.active, &help);
  if (help) lv_obj_add_event_cb(help, infoPopupEventCb, LV_EVENT_CLICKED,
                                INFO_POPUP_ARG(row.title, row.info));
  lv_obj_set_user_data(btn, (void*)(intptr_t)row.picker);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    show_tagpick_pending = (uint8_t)(intptr_t)lv_obj_get_user_data(lv_event_get_target(e));
  }, LV_EVENT_CLICKED, NULL);
}

// The three texts of a switch row: title, subtitle, and the help behind its "?".
struct SwitchText {
  StringID title;
  StringID sub;
  StringID info;
};

// A row that turns one setting on and off, its state in the place of the arrow.
static void addSwitchRow(lv_obj_t* list, const char* icon, const SwitchText& txt, bool on,
                         lv_event_cb_t on_tap) {
  lv_obj_t* help = nullptr;
  lv_obj_t* btn = makeListBtn(list, icon, T(txt.title), T(txt.sub), on, &help);
  if (help) lv_obj_add_event_cb(help, infoPopupEventCb, LV_EVENT_CLICKED,
                                INFO_POPUP_ARG(txt.title, txt.info));
  lv_obj_t* arr_lbl = lv_obj_get_child(btn, -1);
  if (arr_lbl) {
    lv_label_set_text(arr_lbl, T(on ? STR_ON : STR_OFF));
    lv_obj_set_style_text_color(arr_lbl, lv_color_hex(on ? UI_COL_ACCENT : UI_COL_CAPTION), 0);
    lv_obj_set_style_text_font(arr_lbl, &lv_font_montserrat_ext_14, 0);
  }
  lv_obj_add_event_cb(btn, on_tap, LV_EVENT_CLICKED, NULL);
}

// Both screens go back to "Spools & scale", rebuilt for the new subtitles.
static void backToScale(lv_event_t*) {
  logSD("BTN: Back -> Scale");
  hideAllOverlays();
  scale_sub_rebuild_pending = true;
}

// ---- Write ---------------------------------------------------------------

static void addWriteSwitches(lv_obj_t* list) {
  // The question about a tag that has been lying around since something
  // changed: its own switch, wanting it is not wanting the one after a link.
  addSwitchRow(list, LV_SYMBOL_REFRESH, { STR_TW_OPT_MISM, STR_TW_OPT_MISM_SUB, STR_TW_OPT_MISM_INFO },
               g_tagmismatch_ask, [](lv_event_t*) {
    g_tagmismatch_ask = !g_tagmismatch_ask;
    prefsPutBool("tagmism_ask", g_tagmismatch_ask);
    logSDf("BTN: Tag mismatch -> ask %s", g_tagmismatch_ask ? "on" : "off");
    show_tagwrite_pending = true;
  });
}

void buildTagWriteScreen() {
  logSD("BUILD: TagWriteScreen");
  releaseScreen(&scr_tagwrite);
  scr_tagwrite = buildOverlayScreen();
  buildSubHeader(scr_tagwrite, T(STR_TW_OPT_ASK), backToScale);
  lv_obj_t* list = buildOptionList(scr_tagwrite);

  char mode[32];
  snprintf(mode, sizeof(mode), "%s", nameOf(MODE_NAME, g_tagwrite_mode));
  addValueRow(list, LV_SYMBOL_EDIT, { STR_TW_ROW_AFTER_LINK, STR_TW_OPT_ASK_INFO, mode,
                                     g_tagwrite_mode != TAGWRITE_OFF, TAGPICK_WRITE_MODE });
  // The format decides nothing on its own, so its value stays neutral.
  addValueRow(list, LV_SYMBOL_SD_CARD, { STR_TW_OPT_FMT, STR_TW_OPT_FMT_INFO,
                                         formatName(g_tagwrite_fmt), false, TAGPICK_FORMAT });
  addWriteSwitches(list);
  // The rows below act on the tag already on a spool, whatever format the
  // scale writes: a maker's TigerTag, an OpenPrintTag (Nikolai, 03.12.2026).
  addListSection(list, STR_TW_SECT_KEEP);
  addValueRow(list, LV_SYMBOL_UPLOAD, { STR_TTW_ROW, STR_TTW_INFO, nameOf(TIGER_NAME, g_tiger_write_weight),
                                        g_tiger_write_weight != TIGER_WEIGHT_OFF, TAGPICK_TIGER_WEIGHT });
  // Only where a PN7160 can read an OpenPrintTag at all.
  if (nfcChip() == NFC_CHIP_PN7160) {
    addSwitchRow(list, LV_SYMBOL_UPLOAD, { STR_TW_OPT_OPTW, STR_TW_OPT_OPTW_SUB, STR_TW_OPT_OPTW_INFO },
                 g_opt_write_weight, [](lv_event_t*) {
      g_opt_write_weight = !g_opt_write_weight;
      prefsPutBool("opt_wr_weight", g_opt_write_weight);
      logSDf("BTN: OpenPrintTag weight -> %s", g_opt_write_weight ? "on" : "off");
      show_tagwrite_pending = true;
    });
  }
  releaseOptionPicker();
}

// ---- Read ----------------------------------------------------------------

void buildTagReadScreen() {
  logSD("BUILD: TagReadScreen");
  releaseScreen(&scr_tagread);
  scr_tagread = buildOverlayScreen();
  buildSubHeader(scr_tagread, T(STR_TAGS_READ_TITLE), backToScale);
  addHeaderHelp(scr_tagread, STR_TAGS_READ_TITLE, STR_TAGS_READ_INFO);
  lv_obj_t* list = buildOptionList(scr_tagread);
  const uint8_t c = tagReadModeOf(TAG_READ_CREALITY), s = tagReadModeOf(TAG_READ_SNAPMAKER);
  const uint8_t q = tagReadModeOf(TAG_READ_QIDI);
  addValueRow(list, "", { STR_TR_ROW_QIDI, STR_W_QIDI_HINT, nameOf(READ_NAME, q),
                         q != TAG_READ_OFF, TAGPICK_READ_QIDI });
  addValueRow(list, "", { STR_TR_ROW_CREALITY, STR_W_CREALITY_HINT, nameOf(READ_NAME, c),
                         c != TAG_READ_OFF, TAGPICK_READ_CREALITY });
  addValueRow(list, "", { STR_TR_ROW_SNAPMAKER, STR_W_SNAPMAKER_HINT, nameOf(READ_NAME, s),
                         s != TAG_READ_OFF, TAGPICK_READ_SNAPMAKER });
  releaseOptionPicker();
}

// ---- Pickers -------------------------------------------------------------

static void backWrite() { show_tagwrite_pending = true; }
static void backRead()  { show_tagread_pending = true; }

static void pickMode(uint8_t v) {
  if (v > TAGWRITE_ALWAYS) return;
  g_tagwrite_mode = v;
  prefsPutUChar("tagwr_mode", v);
  logSDf("BTN: Tag write -> mode %u", (unsigned)v);
}

static void pickFormat(uint8_t v) {
  bool offered = false;
  for (uint8_t f : FMT_ORDER) offered |= f == v;
  if (!offered) return;
  g_tagwrite_fmt = v;
  prefsPutUChar("tagwrite_fmt", v);
  logSDf("BTN: Tag write -> format %s", tagFormatLabel(v));
}

static void pickTiger(uint8_t v) {
  if (v > TIGER_WEIGHT_ALL) return;
  g_tiger_write_weight = v;
  prefsPutUChar("tt_wr_weight", v);
  logSDf("BTN: TigerTag weight -> %u", (unsigned)v);
}

static void pickCreality(uint8_t v)  { tagReadSetMode(TAG_READ_CREALITY, v); }
static void pickSnapmaker(uint8_t v) { tagReadSetMode(TAG_READ_SNAPMAKER, v); }
static void pickQidi(uint8_t v)      { tagReadSetMode(TAG_READ_QIDI, v); }

// A three way choice whose names and lines are indexed by value.
static void openThreeWay(StringID title, const StringID* names, const StringID* subs,
                         uint8_t chosen, const PickerSpec& how) {
  PickerEntry e[THREE_WAY];
  for (uint8_t v = 0; v < THREE_WAY; v++) e[v] = { v, T(names[v]), T(subs[v]) };
  PickerSpec spec = how;
  spec.title = T(title);
  spec.entries = e;
  spec.count = THREE_WAY;
  spec.chosen = chosen;
  showOptionPicker(spec);
}

static void openFormat() {
  PickerEntry e[FMT_COUNT];
  for (uint8_t i = 0; i < FMT_COUNT; i++) e[i] = { FMT_ORDER[i], T(FMT_NAME[i]), T(FMT_SUB[i]) };
  showOptionPicker({ T(STR_TW_OPT_FMT), e, FMT_COUNT, g_tagwrite_fmt, T(STR_TWF_FOOTER),
                     pickFormat, backWrite });
}

static void openRead(TagReadFamily family, StringID title, void (*pick)(uint8_t)) {
  const StringID subs[THREE_WAY] = {
    tagReadSeen(family) ? STR_TRM_AUTO_SEEN : STR_TRM_AUTO_UNSEEN, STR_TRM_ON_SUB, STR_TRM_OFF_SUB };
  openThreeWay(title, READ_NAME, subs, tagReadModeOf(family),
               { nullptr, nullptr, 0, 0, nullptr, pick, backRead });
}

static void openPicker(uint8_t which) {
  switch (which) {
    case TAGPICK_WRITE_MODE:
      openThreeWay(STR_TW_ROW_AFTER_LINK, MODE_NAME, MODE_SUB, g_tagwrite_mode,
                   { nullptr, nullptr, 0, 0, nullptr, pickMode, backWrite });
      break;
    case TAGPICK_FORMAT: openFormat(); break;
    case TAGPICK_TIGER_WEIGHT:
      openThreeWay(STR_TTW_ROW, TIGER_NAME, TIGER_SUB, g_tiger_write_weight,
                   { nullptr, nullptr, 0, 0, nullptr, pickTiger, backWrite });
      break;
    case TAGPICK_READ_CREALITY:  openRead(TAG_READ_CREALITY, STR_TR_ROW_CREALITY, pickCreality); break;
    case TAGPICK_READ_SNAPMAKER: openRead(TAG_READ_SNAPMAKER, STR_TR_ROW_SNAPMAKER, pickSnapmaker); break;
    case TAGPICK_READ_QIDI:      openRead(TAG_READ_QIDI, STR_TR_ROW_QIDI, pickQidi); break;
    default: break;
  }
}

void tagSettingsTick() {
  if (show_tagread_pending) {
    show_tagread_pending = false;
    buildTagReadScreen();
    hideAllOverlays();
    lv_obj_clear_flag(scr_tagread, LV_OBJ_FLAG_HIDDEN);
  }
  if (show_tagpick_pending) {
    const uint8_t which = show_tagpick_pending;
    show_tagpick_pending = TAGPICK_NONE;
    openPicker(which);
  }
}
