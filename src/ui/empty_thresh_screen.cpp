#include "empty_thresh_screen.h"
#include "navigation.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"

#include <Arduino.h>
#include <lvgl.h>
#include <cmath>
#include <cstdlib>

#include "hardware/sd_logger.h"
#include "lang.h"
#include "num_pad.h"
#include "scale_menu.h"
#include "services/app_settings.h"

// Whole grams up to EMPTY_THRESHOLD_MAX_G (200): every place that reads the
// threshold rounds to whole grams, as the bag does.
#define THRESH_INPUT_MAX_CHARS  3

static void backToScaleMenu() {
  hideAllOverlays();
  if (scr_scale_sub) { lv_obj_del(scr_scale_sub); scr_scale_sub = nullptr; }
  buildScaleSubScreen();
  lv_obj_clear_flag(scr_scale_sub, LV_OBJ_FLAG_HIDDEN);
}

static bool onThreshDone(const char *text) {
  const float w = roundf(atof(text));
  if (!isfinite(w) || w < 0.0f || w > EMPTY_THRESHOLD_MAX_G) {
    numPadSetHint(T(STR_BAG_INVALID), true);
    return false;
  }
  saveEmptyThreshold(w);
  backToScaleMenu();
  return true;
}

void showEmptyThreshPad() {
  char initial[12] = "";
  if (g_empty_threshold_g >= 0.0f)
    snprintf(initial, sizeof(initial), "%.0f", g_empty_threshold_g);
  NumPadSpec spec = {};
  spec.title      = T(STR_EMPTY_THRESH_ROW);
  spec.hint       = T(STR_EMPTY_THRESH_INFO);
  spec.unit       = "g";
  spec.primary    = T(STR_BTN_SAVE);
  spec.initial    = initial;
  spec.max_chars  = THRESH_INPUT_MAX_CHARS;
  spec.decimal    = false;
  spec.help_title = STR_EMPTY_THRESH_ROW;
  spec.help_text  = STR_EMPTY_THRESH_INFO;
  spec.on_done    = onThreshDone;
  spec.on_leave   = backToScaleMenu;
  hideAllOverlays();
  showNumPad(spec);
}
