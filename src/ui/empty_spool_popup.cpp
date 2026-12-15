#include "empty_spool_popup.h"

#include <Arduino.h>
#include <lvgl.h>
#include <cstdio>
#include <cstring>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "hardware/sd_logger.h"
#include "services/empty_spool.h"
#include "services/empty_spool_rules.h"
#include "services/spoolman_actions.h"
#include "services/tag_tiger.h"
#include "services/tag_write.h"
#include "services/tare_chain.h"
#include "more_info_screen.h"
#include "lang.h"
#include "theme.h"
#include "ui_common.h"

// One question, three answers. The question and the reading sit on top, the
// three buttons stack under them: archive and release, archive only, no.
#define ES_BOX_W   400
#define ES_BTN_X    12
#define ES_BTN_W   (ES_BOX_W - 2 * ES_BTN_X)
#define ES_BTN_H    48
#define ES_BTN_GAP   8
#define ES_BTN_Y0  132
#define ES_BOX_H   300
#define ES_ICON_Y   14
#define ES_TITLE_Y  52
#define ES_SUB_Y   110
#define ES_TEXT_PAD 40   // what the question stays clear of the box edge, both sides

static lv_obj_t *s_popup = nullptr;
// The offer the popup is about. Re-checked when an answer runs: a spool
// swapped while the question stood must not get the archive.
static int   s_spool_id = 0;
static float s_gross_g  = 0.0f;

bool isEmptySpoolPopupOpen() { return s_popup != nullptr; }

void emptySpoolClosePopups() {
  // The pointer is dropped now, so the popup counts as closed from this line;
  // the object itself is deleted on the next pass (releaseScreen()).
  if (s_popup) releaseScreen(&s_popup);
}

static void emptySpoolButtonY(int i, int *y) { *y = ES_BTN_Y0 + i * (ES_BTN_H + ES_BTN_GAP); }

// Parks the answer and closes the popup. Runs from the loop a pass later.
static void emptySpoolAnswer(uint8_t action) {
  empty_spool_action_pending   = action;
  empty_spool_action_spool_id  = s_spool_id;
  emptySpoolClosePopups();
}

// One button's colours, carried together so the helper stays within the
// five-parameter rule.
struct EsBtnStyle { uint32_t bg, bg_pressed, ink; };

static void emptySpoolAddButton(lv_obj_t *box, int i, const char *text,
                                EsBtnStyle style, lv_event_cb_t cb) {
  int y;
  emptySpoolButtonY(i, &y);
  lv_obj_t *b = padButton(box, ES_BTN_X, y, ES_BTN_W, ES_BTN_H, style.bg, style.bg_pressed);
  lv_obj_set_style_radius(b, UI_RADIUS_BTN, 0);
  padLabel(b, text, style.ink, UI_FONT_BODY);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
}

// The trash icon, the question and the reading it was computed from.
static void emptySpoolAddHeader(lv_obj_t *box, int title_id) {
  lv_obj_t *icon = lv_label_create(box);
  lv_label_set_text(icon, LV_SYMBOL_TRASH);
  lv_obj_set_style_text_color(icon, lv_color_hex(UI_COL_ARCHIVE_TEXT), 0);
  lv_obj_set_style_text_font(icon, UI_FONT_ICON, 0);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, ES_ICON_Y);

  lv_obj_t *title = lv_label_create(box);
  lv_label_set_text(title, T(title_id));
  lv_obj_set_style_text_color(title, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(title, UI_FONT_BODY, 0);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(title, ES_BOX_W - ES_TEXT_PAD);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, ES_TITLE_Y);

  char sub[40];
  const float remaining = emptySpoolRemainingG(s_gross_g, sm_spool_weight, 0.0f);
  snprintf(sub, sizeof(sub), T(STR_EMPTY_SPOOL_SUB), remaining);
  lv_obj_t *lbl_sub = lv_label_create(box);
  lv_label_set_text(lbl_sub, sub);
  lv_obj_set_style_text_color(lbl_sub, lv_color_hex(UI_COL_CAPTION), 0);
  lv_obj_set_style_text_font(lbl_sub, UI_FONT_CAPTION, 0);
  lv_obj_align(lbl_sub, LV_ALIGN_TOP_MID, 0, ES_SUB_Y);
}

// The three answers: archive and release, archive only, no.
static void emptySpoolAddButtons(lv_obj_t *box) {
  // Archive and release the tag: the positive answer, what the offer is for.
  emptySpoolAddButton(box, 0, T(STR_EMPTY_SPOOL_YES),
                      {UI_COL_OK_BG, UI_COL_OK_BG_PRESSED, UI_COL_OK_TEXT},
                      [](lv_event_t *e) {
                        logSDf("BTN: EmptySpool -> archive and release spool %d", s_spool_id);
                        emptySpoolAnswer(EMPTY_SPOOL_ACT_RELEASE);
                      });
  // Archive, but keep the tag: for a tag glued to the reel that goes with it.
  emptySpoolAddButton(box, 1, T(STR_EMPTY_SPOOL_ARCHIVE_ONLY),
                      {UI_COL_ROW, UI_COL_ROW_PRESS_FILL, UI_COL_INK_2},
                      [](lv_event_t *e) {
                        logSDf("BTN: EmptySpool -> archive only spool %d", s_spool_id);
                        emptySpoolAnswer(EMPTY_SPOOL_ACT_ARCHIVE);
                      });
  // No: nothing changes, and the same spool is not asked again until it moves.
  int y;
  emptySpoolButtonY(2, &y);
  lv_obj_t *no = padButton(box, ES_BTN_X, y, ES_BTN_W, ES_BTN_H, UI_COL_ROW, UI_COL_ROW_PRESS_FILL);
  lv_obj_set_style_radius(no, UI_RADIUS_BTN, 0);
  padLabel(no, T(STR_EMPTY_SPOOL_NO), UI_COL_INK_2, UI_FONT_BODY);
  styleLeaveButton(no);
  lv_obj_add_event_cb(no, [](lv_event_t *e) {
    logSDf("BTN: EmptySpool -> no, spool %d stays", s_spool_id);
    emptySpoolRefuse(s_spool_id, s_gross_g);
    emptySpoolClosePopups();
  }, LV_EVENT_CLICKED, NULL);
}

void emptySpoolShow(int spool_id, float gross_g) {
  // A stale offer: the spool left the pad while the flag waited a pass.
  if (!sm_found || sm_id != spool_id || sm_id <= 0 || sm_archived) {
    logSDf("Empty spool: offer for spool %d dropped, spool %d is loaded now", spool_id, sm_id);
    return;
  }
  emptySpoolClosePopups();
  s_spool_id = spool_id;
  s_gross_g  = gross_g;
  // A tare stored for this spool is a measurement; a filament or vendor
  // default is a catalog value, so the question words it as "looks empty".
  const int title_id = (sm_tare_source == TARE_SPOOL) ? STR_EMPTY_SPOOL_TITLE
                                                      : STR_EMPTY_SPOOL_TITLE_LOOKS;
  lv_obj_t *box = uiPopupBox(&s_popup, ES_BOX_W, ES_BOX_H);
  emptySpoolAddHeader(box, title_id);
  emptySpoolAddButtons(box);
}

void emptySpoolHandleActions() {
  if (!empty_spool_action_pending) return;
  const uint8_t action = empty_spool_action_pending;
  empty_spool_action_pending = 0;
  const int spool_id = empty_spool_action_spool_id;
  if (!sm_found || sm_id != spool_id || sm_id <= 0) {
    logSDf("Empty spool: answer was for spool %d, spool %d is loaded now - dropped", spool_id, sm_id);
    return;
  }
  // The archive first, as the offer said; the release only after it landed, so
  // a failed archive never leaves an active spool without its tag.
  if (!patchArchiveSpool()) return;
  if (action == EMPTY_SPOOL_ACT_RELEASE) {
    // The same steps as today's Archive -> Release, without the second
    // question: only when there is a binding or a tag to release, and the
    // erase only for a tag the reader would actually erase right now.
    if (smBoundUidCount() == 0 && !tag_present) return;
    const bool erase = tagIsWritableNtag() && tagCachedHasRecord() && !tagOnReaderIsMakersTiger();
    char erase_uid[26];
    snprintf(erase_uid, sizeof(erase_uid), "%s", erase ? tagCachedUid() : "");
    requestSpoolUnlink(spool_id, true, true, erase_uid);
  }
}
