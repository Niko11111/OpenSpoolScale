#include "load_cell_ui.h"

#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "app/setup_flow.h"
#include "hardware/sd_logger.h"
#include "factor_screen.h"
#include "info_popup.h"
#include "navigation.h"
#include "option_picker.h"
#include "scale_menu.h"
#include "setup_done_screen.h"
#include "setup_frame.h"
#include "services/load_cell.h"
#include "services/settings_registry.h"
#include "theme.h"
#include "ui_common.h"
// Last, as everywhere: T() is a macro and collides with ArduinoJson's
// template parameter.
#include "lang.h"

// The settings table's id for the row, which is also its NVS key.
#define LOAD_CELL_SETTING_ID "cell_cap"

// Set by the picker's own event, carried out on the next pass: going back
// deletes the picker the event belongs to.
static bool s_back_pending = false;

// The first setup's question, asked after the calibration (issue #116): set
// by the calibration's end, by the step's own buttons, and whether the picker
// was opened from it, so its back returns there and not to Spools & scale.
static lv_obj_t *s_setup_scr          = nullptr;
static bool      s_setup_ask_pending  = false;
static bool      s_setup_next_pending = false;
static bool      s_setup_back_pending = false;
static bool      s_picker_from_setup  = false;

// Where the step's parts sit, below the setup header and above its bar.
#define SETUP_CELL_X       12
#define SETUP_CELL_TEXT_Y  58
#define SETUP_CELL_TEXT_W 456
#define SETUP_CELL_ROW_Y  170

// The value goes through the settings table, like the browser's: NVS, the
// variable and the log line in one place (settingSet()).
static void pick(uint8_t v) {
  const SettingDesc *d = settingById(LOAD_CELL_SETTING_ID);
  if (d) settingSet(*d, v);
}

static void back() { s_back_pending = true; }

void loadCellAskInSetup() { s_setup_ask_pending = true; }

static void releaseSetupStep() {
  if (s_setup_scr) { lv_obj_del(s_setup_scr); s_setup_scr = nullptr; }
}

// One value row that opens the same picker as in the settings - seven
// choices are a picker, never a stack of tiles (option_picker.h) - with what
// the size is for above it. Nothing is chosen for the user: a 2 kg guess on a
// 5 kg cell would refuse every heavy spool, so the build guide's size is only
// named, and Next without a pick leaves the check off, as before.
static void buildSetupStep() {
  releaseSetupStep();
  s_setup_scr = buildOverlayScreen();
  setupHeader(s_setup_scr, T(STR_LOAD_CELL), SETUP_STEP_SCALE,
              [](lv_event_t *e) { s_setup_back_pending = true; });

  lv_obj_t *t = lv_label_create(s_setup_scr);
  lv_label_set_text(t, T(STR_SETUP_CELL_TEXT));
  lv_label_set_long_mode(t, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(t, SETUP_CELL_TEXT_W);
  lv_obj_set_style_text_font(t, UI_FONT_BODY, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_pos(t, SETUP_CELL_X, SETUP_CELL_TEXT_Y);

  const SettingDesc *d = settingById(LOAD_CELL_SETTING_ID);
  char sub[64] = "";
  if (d) settingSubtitle(*d, sub, sizeof(sub));
  lv_obj_t *row = makeListBtn(s_setup_scr, LV_SYMBOL_DOWNLOAD, T(STR_LOAD_CELL), sub,
                              loadCellKg() != 0);
  lv_obj_set_pos(row, SETUP_CELL_X, SETUP_CELL_ROW_Y);
  lv_obj_add_event_cb(row, [](lv_event_t *e) {
    s_picker_from_setup = true;
    show_load_cell_pending = true;
  }, LV_EVENT_CLICKED, NULL);

  char next[40];
  snprintf(next, sizeof(next), "%s  " LV_SYMBOL_RIGHT, T(STR_BTN_NEXT));
  setupActionBar(s_setup_scr, nullptr, nullptr, next,
                 [](lv_event_t *e) { s_setup_next_pending = true; });
  hideAllOverlays();
  lv_obj_clear_flag(s_setup_scr, LV_OBJ_FLAG_HIDDEN);
}

// The setup's own deferred steps: open the question, go on to the closing
// screen, or back to the calibration. Loop task, so screens may go.
static void setupTick() {
  if (s_setup_ask_pending) {
    s_setup_ask_pending = false;
    logSD("SHOW: Setup load cell");
    closeFactorScreen();
    buildSetupStep();
  }
  if (s_setup_next_pending) {
    s_setup_next_pending = false;
    logSDf("Setup: load cell %u kg (0 = not set)", (unsigned)loadCellKg());
    releaseSetupStep();
    showSetupDoneScreen();
  }
  if (s_setup_back_pending) {
    s_setup_back_pending = false;
    releaseSetupStep();
    releaseSetupScreens();
    showFactorScreen();
  }
}

static void openPicker() {
  // The names are built here; the picker copies them.
  static char names[LOAD_CELL_OPTION_COUNT][LOAD_CELL_NAME_BYTES];
  PickerEntry e[LOAD_CELL_OPTION_COUNT];
  for (uint8_t v = 0; v < LOAD_CELL_OPTION_COUNT; v++) {
    loadCellOptionName(v, names[v], sizeof(names[v]));
    const bool recommended = loadCellKgOf(v) == LOAD_CELL_RECOMMENDED_KG;
    e[v] = { v, names[v], recommended ? T(STR_LOAD_CELL_RECOMMENDED) : nullptr };
  }
  showOptionPicker({ T(STR_LOAD_CELL), e, LOAD_CELL_OPTION_COUNT, g_load_cell,
                     T(STR_LOAD_CELL_FOOTER), pick, back });
}

// Back to Spools & scale with the new value in its row, the scroll position
// kept, and only then the picker released (option_picker.h).
static void backToScaleMenu() {
  if (scr_scale_sub) {
    scaleSubScrollRemember();
    lv_obj_del(scr_scale_sub);
    scr_scale_sub = nullptr;
  }
  buildScaleSubScreen();
  hideAllOverlays();
  lv_obj_clear_flag(scr_scale_sub, LV_OBJ_FLAG_HIDDEN);
  releaseOptionPicker();
}

// Out of range in red, the same red as a status line that failed; otherwise
// the amber the live zone gives the scale's own figure.
//
// Read back from the label rather than remembered: the live zone rebuilds it
// with its default colour, and a new label can sit at the old one's address.
// Set only when it differs, so the label is not redrawn every pass.
static void tintWeight() {
  if (!lbl_scale_weight) return;
  const bool over = loadCellCurrent() == LOAD_OVER;
  const lv_color_t want = lv_color_hex(over ? UI_COL_BAD_TEXT : UI_COL_WARN);
  if (lv_obj_get_style_text_color(lbl_scale_weight, LV_PART_MAIN).full == want.full) return;
  lv_obj_set_style_text_color(lbl_scale_weight, want, LV_PART_MAIN);
}

// Why nothing was saved, after the gate refused (services/load_cell.h). The
// weight popup is gone by then and the automatic weighing has no popup at
// all, so without this the refusal would look like a save.
static void showRefusal() {
  char kg[LOAD_CELL_NAME_BYTES];
  loadCellOptionName(g_load_cell, kg, sizeof(kg));
  showInfoPopupArg(STR_LOAD_REFUSED_TITLE, STR_LOAD_REFUSED_TEXT, kg, INFO_WARN);
}

void loadCellUiTick() {
  // Judged from the filtered reading the scale block left. Between two
  // samples the same value comes in again, which changes nothing: the state
  // only moves when the reading does.
  loadCellNoteSample(scale_weight_g);
  if (show_load_cell_pending) {
    show_load_cell_pending = false;
    openPicker();
  }
  if (s_back_pending) {
    s_back_pending = false;
    if (s_picker_from_setup) {
      s_picker_from_setup = false;
      buildSetupStep();          // with the new value in its row
      releaseOptionPicker();
    } else {
      backToScaleMenu();
    }
  }
  setupTick();
  if (loadCellTakeRefusal()) showRefusal();
  tintWeight();
}
