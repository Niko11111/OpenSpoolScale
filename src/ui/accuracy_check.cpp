#include "accuracy_check.h"
#include "navigation.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"

#include <Arduino.h>
#include <lvgl.h>
#include <math.h>

#include "hardware/display_power.h"
#include "hardware/sd_logger.h"
#include "scale_menu.h"
#include "services/accuracy_rules.h"
#include "theme.h"
#include "ui_common.h"
#include "weight_format.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

// ---- the flow ------------------------------------------------------------
//
// WAIT_LOAD: "put any object on" - wait for a reading above ACC_LOAD_MIN_G
// that has sat still (window spread <= ACC_SETTLE_SPREAD_G) for ACC_SETTLE_MS.
// WAIT_LIFT: "lift it off" - wait for a reading near zero, equally still. One
// reading per cycle is recorded; the zero after the last lift is the return.
// After ACCURACY_CYCLES the spread of the readings is judged
// (services/accuracy_rules.h). Only the repeatability is measured, so any
// object works and no reference weight is needed.

#define ACC_LOAD_MIN_G        20.0f   // below this the pad counts as empty
#define ACC_LIFT_MAX_G         2.0f   // a lifted pad reads within this of zero
#define ACC_SETTLE_SPREAD_G    1.0f   // peak to peak of the filter window
#define ACC_SETTLE_MS       1500UL

enum AccuracyPhase : uint8_t { ACC_IDLE, ACC_WAIT_LOAD, ACC_WAIT_LIFT, ACC_DONE };

static AccuracyPhase s_phase = ACC_IDLE;
static uint8_t  s_cycle = 0;         // lifts done, 0..ACCURACY_CYCLES
static uint8_t  s_readings = 0;      // load readings recorded
static float    s_r[ACCURACY_CYCLES];
static float    s_zero = 0.0f;       // the zero after the last lift
static bool     s_settle_armed = false;
static unsigned long s_settle_since = 0;

static void dropPointers();

// ---- the screen ----------------------------------------------------------
static lv_obj_t *lbl_prompt  = nullptr;
static lv_obj_t *lbl_weight  = nullptr;
static lv_obj_t *lbl_progress = nullptr;
static lv_obj_t *result_box  = nullptr;
static lv_obj_t *lbl_verdict = nullptr;
static lv_obj_t *lbl_spread  = nullptr;
static lv_obj_t *lbl_zero    = nullptr;

#define ACC_PROMPT_Y  88
#define ACC_WEIGHT_Y 136
#define ACC_PROGRESS_Y 196
#define ACC_RESULT_TITLE_Y 96
#define ACC_RESULT_SPREAD_Y 148
#define ACC_RESULT_ZERO_Y 184
#define ACC_BTN_Y     240
#define ACC_BTN_H      48

static void start() {
  s_phase = ACC_WAIT_LOAD;
  s_cycle = 0;
  s_readings = 0;
  s_zero = 0.0f;
  s_settle_armed = false;
}

static void cancel() {
  s_phase = ACC_IDLE;
  s_settle_armed = false;
}

// ---- leaving -------------------------------------------------------------
static void backToScaleMenu() {
  hideAllOverlays();
  if (scr_scale_sub) { lv_obj_del(scr_scale_sub); scr_scale_sub = nullptr; }
  buildScaleSubScreen();
  lv_obj_clear_flag(scr_scale_sub, LV_OBJ_FLAG_HIDDEN);
}

void accuracyCheckClose() {
  cancel();
  dropPointers();
  if (scr_accuracy_check) { lv_obj_del(scr_accuracy_check); scr_accuracy_check = nullptr; }
  backToScaleMenu();
}

// Cancels and frees the screen without rebuilding the menu, for the global
// navigation that is already rebuilding everything (showMainScreen /
// showSettingsScreen). Through releaseScreen(), because the close X on the
// screen leads here from its own callback, and deleting the screen a button
// sits on straight from that callback is the one thing the house rules forbid.
void accuracyCheckForget() {
  cancel();
  dropPointers();
  releaseScreen(&scr_accuracy_check);
}

static void onBack(lv_event_t *e) {
  (void)e;
  logSD("BTN: AccuracyCheck -> Back");
  accuracy_check_back_pending = true;
}

static void onAgain(lv_event_t *e) {
  (void)e;
  logSD("BTN: AccuracyCheck -> Again");
  start();
  // Back to the working view: the result box goes away, the prompt returns.
  if (result_box) lv_obj_add_flag(result_box, LV_OBJ_FLAG_HIDDEN);
  if (lbl_prompt) lv_obj_clear_flag(lbl_prompt, LV_OBJ_FLAG_HIDDEN);
  if (lbl_weight) lv_obj_clear_flag(lbl_weight, LV_OBJ_FLAG_HIDDEN);
  if (lbl_progress) lv_obj_clear_flag(lbl_progress, LV_OBJ_FLAG_HIDDEN);
}

// ---- pieces --------------------------------------------------------------
static lv_obj_t *mkLabel(lv_obj_t *parent, int y, const lv_font_t *font, uint32_t col,
                         bool centered) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
  lv_obj_set_style_text_align(l, centered ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT, 0);
  lv_obj_set_width(l, 456);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

static lv_obj_t *mkButton(lv_obj_t *parent, int x, int w, int str_id, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_size(btn, w, ACC_BTN_H);
  lv_obj_set_pos(btn, x, ACC_BTN_Y);
  lv_obj_set_style_radius(btn, UI_RADIUS_BTN, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *l = lv_label_create(btn);
  char b[40];
  copyT(b, sizeof(b), str_id);
  lv_label_set_text(l, b);
  lv_obj_set_style_text_font(l, UI_FONT_BODY, 0);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 0);
  return btn;
}

// The result: the verdict message, the spread and the zero return, plus
// "Again" and "OK". Built hidden; shown when the last lift settles.
static void buildResult(lv_obj_t *parent) {
  result_box = lv_obj_create(parent);
  lv_obj_remove_style_all(result_box);
  lv_obj_set_size(result_box, 480, 320);
  lv_obj_set_pos(result_box, 0, 0);
  lv_obj_clear_flag(result_box, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(result_box, LV_OBJ_FLAG_SCROLLABLE);

  lbl_verdict = mkLabel(result_box, ACC_RESULT_TITLE_Y, UI_FONT_TITLE, UI_COL_INK, true);
  lbl_spread  = mkLabel(result_box, ACC_RESULT_SPREAD_Y, UI_FONT_BODY, UI_COL_INK_2, true);
  lbl_zero    = mkLabel(result_box, ACC_RESULT_ZERO_Y, UI_FONT_BODY, UI_COL_INK_2, true);

  uiBtnRole(mkButton(result_box, 12, 212, STR_ACC_AGAIN, onAgain), BTN_NEUTRAL);
  uiBtnRole(mkButton(result_box, 236, 232, STR_BTN_OK, onBack), BTN_CONFIRM);

  lv_obj_add_flag(result_box, LV_OBJ_FLAG_HIDDEN);
}

static void dropPointers() {
  lbl_prompt = nullptr;
  lbl_weight = nullptr;
  lbl_progress = nullptr;
  result_box = nullptr;
  lbl_verdict = nullptr;
  lbl_spread = nullptr;
  lbl_zero = nullptr;
}

static void buildAccuracyCheck() {
  logSD("BUILD: AccuracyCheck");
  releaseScreen(&scr_accuracy_check);
  dropPointers();
  scr_accuracy_check = buildOverlayScreen();
  buildSubHeader(scr_accuracy_check, T(STR_ACC_CHECK), onBack);

  lbl_prompt  = mkLabel(scr_accuracy_check, ACC_PROMPT_Y, UI_FONT_HEADLINE, UI_COL_INK, true);
  lbl_weight  = mkLabel(scr_accuracy_check, ACC_WEIGHT_Y, UI_FONT_BIG_NUMBER, UI_COL_ACCENT, true);
  lbl_progress = mkLabel(scr_accuracy_check, ACC_PROGRESS_Y, UI_FONT_CAPTION, UI_COL_INK_SOFT, true);

  // Set once so the screen reads from the first frame, even if the ADC is not
  // answering yet; the loop then keeps them current.
  lv_label_set_text(lbl_prompt, T(STR_ACC_PUT_ON));
  lv_label_set_text(lbl_weight, "-- g");
  char p[24];
  snprintf(p, sizeof(p), T(STR_ACC_PROGRESS), 0, (int)ACCURACY_CYCLES);
  lv_label_set_text(lbl_progress, p);

  buildResult(scr_accuracy_check);
}

void showAccuracyCheck() {
  logSD("SHOW: AccuracyCheck");
  logSD("UI: Screen -> Check accuracy");
  dropPointers();
  if (scr_accuracy_check) { lv_obj_del(scr_accuracy_check); scr_accuracy_check = nullptr; }
  buildAccuracyCheck();
  hideAllOverlays();
  lv_obj_clear_flag(scr_accuracy_check, LV_OBJ_FLAG_HIDDEN);
  start();
  resetActivityTimer();
}

bool accuracyCheckVisible() {
  return scr_accuracy_check && !lv_obj_has_flag(scr_accuracy_check, LV_OBJ_FLAG_HIDDEN);
}

// ---- the loop drives the flow -------------------------------------------
static void refresh(float weight_g) {
  if (!accuracyCheckVisible()) return;

  // The working view, while the test is running.
  if (lbl_prompt) {
    if (s_phase == ACC_WAIT_LIFT) lv_label_set_text(lbl_prompt, T(STR_ACC_LIFT_OFF));
    else if (s_phase != ACC_DONE) lv_label_set_text(lbl_prompt, T(STR_ACC_PUT_ON));
  }
  if (lbl_progress && s_phase != ACC_DONE) {
    char p[24];
    snprintf(p, sizeof(p), T(STR_ACC_PROGRESS), (int)s_cycle, (int)ACCURACY_CYCLES);
    lv_label_set_text(lbl_progress, p);
  }
  if (lbl_weight && s_phase != ACC_DONE) {
    char w[16];
    fmtG(w, sizeof(w), weight_g);
    lv_label_set_text(lbl_weight, w);
  }

  if (s_phase != ACC_DONE) return;

  // The result, once: the spread of the five readings, the zero return and the
  // verdict. The labels are filled here and the box shown only then.
  if (result_box && lv_obj_has_flag(result_box, LV_OBJ_FLAG_HIDDEN)) {
    if (lbl_prompt) lv_obj_add_flag(lbl_prompt, LV_OBJ_FLAG_HIDDEN);
    if (lbl_weight) lv_obj_add_flag(lbl_weight, LV_OBJ_FLAG_HIDDEN);
    if (lbl_progress) lv_obj_add_flag(lbl_progress, LV_OBJ_FLAG_HIDDEN);
    if (lbl_verdict) {
      int msg = STR_ACC_GOOD;
      switch (accuracyVerdict(accuracySpreadG(s_r, s_readings))) {
        case ACCURACY_SLIGHT: msg = STR_ACC_SLIGHT; break;
        case ACCURACY_LARGE:  msg = STR_ACC_LARGE;  break;
        default:             msg = STR_ACC_GOOD;   break;
      }
      lv_label_set_text(lbl_verdict, T(msg));
    }
    if (lbl_spread) {
      char b[48];
      snprintf(b, sizeof(b), T(STR_ACC_SPREAD_FMT), accuracySpreadG(s_r, s_readings));
      lv_label_set_text(lbl_spread, b);
    }
    if (lbl_zero) {
      char b[48];
      snprintf(b, sizeof(b), T(STR_ACC_ZERO_FMT), s_zero);
      lv_label_set_text(lbl_zero, b);
    }
    lv_obj_clear_flag(result_box, LV_OBJ_FLAG_HIDDEN);
  }
}

void accuracyCheckTick(float weight_g, float spread_g) {
  if (s_phase == ACC_IDLE || !accuracyCheckVisible()) return;
  const unsigned long now = millis();

  if (s_phase == ACC_WAIT_LOAD) {
    const bool settled = weight_g >= ACC_LOAD_MIN_G && spread_g <= ACC_SETTLE_SPREAD_G;
    if (settled) {
      if (!s_settle_armed) { s_settle_armed = true; s_settle_since = now; }
      else if (now - s_settle_since >= ACC_SETTLE_MS) {
        s_r[s_readings++] = weight_g;
        s_settle_armed = false;
        s_phase = ACC_WAIT_LIFT;
        logSDf("Accuracy check: reading %u settled at %.1f g", (unsigned)s_readings, weight_g);
      }
    } else {
      s_settle_armed = false;
    }
  } else if (s_phase == ACC_WAIT_LIFT) {
    const bool settled = fabsf(weight_g) < ACC_LIFT_MAX_G && spread_g <= ACC_SETTLE_SPREAD_G;
    if (settled) {
      if (!s_settle_armed) { s_settle_armed = true; s_settle_since = now; }
      else if (now - s_settle_since >= ACC_SETTLE_MS) {
        s_zero = weight_g;
        s_cycle++;
        s_settle_armed = false;
        s_phase = (s_cycle >= ACCURACY_CYCLES) ? ACC_DONE : ACC_WAIT_LOAD;
        logSDf("Accuracy check: lifted, zero returns to %.1f g", weight_g);
      }
    } else {
      s_settle_armed = false;
    }
  }

  refresh(weight_g);
}
