#include "empty_threshold_screen.h"

#include <Arduino.h>
#include <lvgl.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "app/app_state.h"
#include "hardware/sd_logger.h"
#include "services/empty_spool.h"
#include "services/empty_spool_rules.h"
#include "lang.h"
#include "navigation.h"
#include "num_pad.h"
#include "scale_menu.h"

// Whole grams up to 999, like the bag: every row that shows the threshold
// rounds to them.
#define EMPTY_THRESHOLD_INPUT_MAX_CHARS 3

static void backToScaleMenu() {
  hideAllOverlays();
  if (scr_scale_sub) { lv_obj_del(scr_scale_sub); scr_scale_sub = nullptr; }
  buildScaleSubScreen();
  lv_obj_clear_flag(scr_scale_sub, LV_OBJ_FLAG_HIDDEN);
}

static bool onEmptyThresholdDone(const char *text) {
  const float g = roundf(atof(text));
  if (g < 0.0f || g > EMPTY_SPOOL_THRESHOLD_MAX_G) {
    numPadSetHint(T(STR_BAG_INVALID), true);
    return false;
  }
  emptySpoolThresholdSet(g);
  logSDf("Empty spool: threshold -> %.0f g", g);
  backToScaleMenu();
  return true;
}

void showEmptyThresholdPad() {
  char initial[12] = "";
  if (g_empty_spool_threshold_g > 0.0f) {
    snprintf(initial, sizeof(initial), "%.0f", g_empty_spool_threshold_g);
  }
  NumPadSpec spec = {};
  spec.title      = T(STR_EMPTY_SPOOL_THRESHOLD);
  spec.hint       = T(STR_EMPTY_SPOOL_THRESHOLD_DESC);
  spec.unit       = "g";
  spec.primary    = T(STR_BTN_SAVE);
  spec.initial    = initial;
  spec.max_chars  = EMPTY_THRESHOLD_INPUT_MAX_CHARS;
  spec.decimal    = false;
  spec.help_title = STR_EMPTY_SPOOL_THRESHOLD;
  spec.help_text  = STR_EMPTY_SPOOL_THRESHOLD_INFO;
  spec.on_done    = onEmptyThresholdDone;
  spec.on_leave   = backToScaleMenu;
  hideAllOverlays();
  showNumPad(spec);
}
