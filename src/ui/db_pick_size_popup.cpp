#include "ui/db_pick_size_popup.h"

#include <stdint.h>
#include <stdio.h>

// filament_db.h brings tag_create.h; lang.h after it, which defines T().
#include "services/filament_db.h"
#include "hardware/sd_logger.h"
#include "lang.h"
#include "ui/entry_tile.h"
#include "ui/theme.h"
#include "ui/ui_common.h"

#define DBS_GRAMS_PER_KG     1000
#define DBS_BTN_H            44
#define DBS_GAP              4
#define DBS_BORDER           2
// Positions count from inside the border.
#define DBS_LEFT_X           (UI_CARD_ROW_X - DBS_BORDER)
#define DBS_FULL_W           (UI_POPUP_W - 2 * UI_CARD_ROW_X)
#define DBS_HALF_W           ((DBS_FULL_W - DBS_GAP) / 2)
// This many sizes in one column; more take two, and four rows of two fit.
#define DBS_ONE_COLUMN_MAX   4
#define DBS_SIZES_MAX        8

// What the buttons park: an entry, or one of these.
#define DBS_ANSWER_NONE      (-1)
#define DBS_ANSWER_CANCEL    (-2)

static lv_obj_t* s_scr = nullptr;
static int       s_answer = DBS_ANSWER_NONE;

void dbPickWeightText(int grams, char* out, size_t out_size) {
  if (grams <= 0) { out[0] = '\0'; return; }
  if (grams % DBS_GRAMS_PER_KG == 0) snprintf(out, out_size, "%d kg", grams / DBS_GRAMS_PER_KG);
  else if (grams > DBS_GRAMS_PER_KG) snprintf(out, out_size, "%.1f kg", grams / (float)DBS_GRAMS_PER_KG);
  else snprintf(out, out_size, "%d g", grams);
}

void dbPickSizeClose() {
  if (s_scr) lv_obj_del(s_scr);
  s_scr = nullptr;
  s_answer = DBS_ANSWER_NONE;
}

int dbPickSizeTake() {
  if (s_answer == DBS_ANSWER_NONE) return -1;
  const int answer = s_answer;
  dbPickSizeClose();
  return answer == DBS_ANSWER_CANCEL ? -1 : answer;
}

static void park(lv_event_t* e) { s_answer = (int)(intptr_t)lv_event_get_user_data(e); }

static void button(lv_obj_t* box, const EntryRect& r, const char* text, int answer) {
  const bool cancel = answer == DBS_ANSWER_CANCEL;
  lv_obj_t* b = lv_btn_create(box);
  lv_obj_set_size(b, r.w, r.h);
  lv_obj_set_pos(b, r.x, r.y);
  lv_obj_set_style_radius(b, UI_RADIUS_BTN, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  if (!cancel) lv_obj_set_style_bg_color(b, lv_color_hex(UI_COL_ROW), 0);
  if (!cancel) lv_obj_set_style_bg_color(b, lv_color_hex(UI_COL_ROW_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_add_event_cb(b, park, LV_EVENT_CLICKED, (void*)(intptr_t)answer);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  if (!cancel) lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(l, UI_FONT_TITLE, 0);
  lv_obj_center(l);
  if (cancel) styleLeaveButton(b);
}

static lv_obj_t* buildBox(lv_obj_t* parent, int box_h) {
  s_scr = lv_obj_create(parent);
  lv_obj_set_size(s_scr, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_pos(s_scr, 0, 0);
  lv_obj_set_style_bg_color(s_scr, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(s_scr, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(s_scr, 0, 0);
  lv_obj_set_style_radius(s_scr, 0, 0);
  lv_obj_clear_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t* box = lv_obj_create(s_scr);
  lv_obj_set_size(box, UI_POPUP_W, box_h);
  lv_obj_center(box);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_border_width(box, DBS_BORDER, 0);
  lv_obj_set_style_radius(box, UI_RADIUS_BOX, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  return box;
}

void dbPickSizeAsk(lv_obj_t* parent, int first, int n) {
  dbPickSizeClose();
  if (n > DBS_SIZES_MAX) { logSDf("DbPick: %d sizes, %d shown", n, DBS_SIZES_MAX); n = DBS_SIZES_MAX; }
  const int cols = n > DBS_ONE_COLUMN_MAX ? 2 : 1;
  const int rows = (n + cols - 1) / cols;
  const lv_coord_t btn_w = cols == 1 ? DBS_FULL_W : DBS_HALF_W;
  lv_obj_t* box = buildBox(parent, UI_CARD_TITLE_Y + (rows + 1) * (DBS_BTN_H + DBS_GAP) + UI_CARD_ROW_X);
  lv_obj_t* title = lv_label_create(box);
  lv_label_set_text(title, T(STR_DBPICK_SIZE_TITLE));
  lv_obj_set_style_text_color(title, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(title, UI_FONT_HEADLINE, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, UI_CARD_ICON_Y);
  for (int k = 0; k < n; k++) {
    char w[12];
    dbPickWeightText(fdbEntry(first + k)->weight_g, w, sizeof(w));
    const EntryRect r = { (lv_coord_t)(DBS_LEFT_X + (k % cols) * (DBS_HALF_W + DBS_GAP)),
                          (lv_coord_t)(UI_CARD_TITLE_Y + (k / cols) * (DBS_BTN_H + DBS_GAP)), btn_w, DBS_BTN_H };
    button(box, r, w, first + k);
  }
  const EntryRect r = { DBS_LEFT_X, (lv_coord_t)(UI_CARD_TITLE_Y + rows * (DBS_BTN_H + DBS_GAP)),
                        DBS_FULL_W, DBS_BTN_H };
  button(box, r, T(STR_CANCEL), DBS_ANSWER_CANCEL);
}
