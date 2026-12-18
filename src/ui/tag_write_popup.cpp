#include "tag_write_popup.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <lvgl.h>
#include <cstring>

#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/cfs_offer.h"
#include "services/mifare_write.h"
#include "services/tag_create_ntag.h"
#include "services/tag_pending.h"
#include "services/tag_tiger.h"
#include "services/tag_write.h"
#include "services/user_options.h"
#include "confirm_popup.h"
#include "info_popup.h"
#include "second_tag_popup.h"
#include "tag_busy_popup.h"
#include "tag_display.h"
#include "spool_flow.h"
#include "spoolman_lookup.h"
#include "ui_common.h"
#include "ui/theme.h"

// The house measurements for a two button question, same as confirm_popup.cpp:
// buttons 170 wide with 12 px gutters on a 400 px box, and 18 px of air below
// them.
#define BOX_W  400
#define BOX_H  260   // room for the hint at 16 px
#define BTN_W  170
#define BTN_H  56
#define BTN_Y  (BOX_H - BTN_H - 18)

// Which of the questions is on screen. They differ in their words and in
// what confirming does, in nothing else - one builder serves them all.
// ASK_UNFINISHED is a write too: the one services/tag_pending.h remembers.
enum AskMode : uint8_t { ASK_WRITE, ASK_ERASE, ASK_REWRITE, ASK_UNFINISHED };

static lv_obj_t *scr_tag_write = nullptr;
static bool     close_pending   = false;
static bool     confirm_pending = false;
static bool     erase_ask_pending = false;
static bool     erase_now_pending = false;   // erase already agreed to, no question
static bool     mismatch_ask_pending = false;
static int      s_spool_id      = 0;
static AskMode  s_mode          = ASK_WRITE;
// The format the open question writes: the setting, or Creality CFS for a
// blank MIFARE tag that was just linked.
static uint8_t  s_write_fmt     = 0;
// The tag the CFS write was last offered for, so it is offered once per tag
// and not on every poll. Cleared when that write found no tag, so putting the
// spool back offers it again.
static char     s_cfs_asked_uid[24] = "";
// 0 = blank tag, 1 = own tag to update, 2 = original tag to overwrite,
// 3 = spool id onto an original tag, CFS_VARIANT_HELD = factory key with data.
static uint8_t  s_cfs_variant = 0;
#define CFS_VARIANT_HELD  CFS_ASK_HELD
#define CFS_VARIANT_SPOOL_ID  3
// What that card holds, said in the question: "an unfinished CFS record (PLA,
// #1144BB)", "the text \"ACCESS 0815\"".
static char     s_held_desc[96] = "";

// A tag put down whose write was cut short, waiting for the screen to be free:
// the lookup of the same placement and any question already up go first.
#define UNFINISHED_ASK_WAIT_MS  20000UL

static bool          s_unf_ask_pending = false;
static unsigned long s_unf_since_ms = 0;
static char          s_unf_uid[26] = "";
static TagPendingMark s_unf_mark{};

// While a CFS write waits for a tag that stopped answering: say so on the
// busy card, and keep the screen drawing; once the tag is back, the card says
// again what it said before. Runs inside tagWriteTick().
static void cfsWaitNotice(int phase, int seconds_left) {
  if (phase == MIFARE_WAIT_OVER) tagBusyAskDone();
  else tagBusyAskReplace(seconds_left);
  lv_timer_handler();
}

static void armCfsTarget() {
  if (tagFormatIsMifare(s_write_fmt))
    tagWriteMifareTarget(s_cfs_asked_uid, cfsWaitNotice, s_cfs_variant != 0,
                         s_cfs_variant == CFS_VARIANT_SPOOL_ID);
}

bool tagCfsAskedFor(const char *uid) {
  return uid && uid[0] && strcmp(s_cfs_asked_uid, uid) == 0;
}
// What the tag held when the unlink asked. Taken then and not later, because
// clearTagDisplay() runs immediately afterwards and sets tag_present false and
// g_tag.uid_str empty - by the next loop pass refreshCache() has wiped the
// cache, and the question about a tag that is still lying there would never be
// asked at all.
static char     s_erase_fmt[12] = "";
static char     s_erase_uid[26] = "";       // the tag the erase is for, as the question saw it

// Both sides of a mismatch, one line each, plus the colour of each side as a
// swatch: a hex code says two colours differ, a swatch says how. Built while
// the spool is still in hand, because the question is shown a pass later.
static char     s_mismatch_detail[96] = "";    // both lines, for the log and the gate
static char     s_mism_tag_line[56] = "";
static char     s_mism_srv_line[56] = "";
static bool     s_mism_tag_has_color = false, s_mism_srv_has_color = false;
static uint32_t s_mism_tag_rgb = 0,           s_mism_srv_rgb = 0;
static bool     s_mism_makers = false;         // the tag's side is a maker's original

#define MISM_SWATCH_PX  18
#define MISM_LOSS_Y     155   // between the second row and the buttons

// One line of the comparison: who says it, the swatch when that side has a
// colour, and the words. A flex row, so the three stay centred as a group
// whatever the text's width.
static void mismatchRow(lv_obj_t *box, int y, StringID caption, const char *text,
                        bool has_color, uint32_t rgb) {
  lv_obj_t *row = lv_obj_create(box);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, BOX_W - 40, MISM_SWATCH_PX + 6);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, y);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 8, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *cap = lv_label_create(row);
  { char cb[24]; snprintf(cb, sizeof(cb), "%s:", T(caption)); lv_label_set_text(cap, cb); }
  lv_obj_set_style_text_color(cap, lv_color_hex(UI_COL_INK_SOFT), 0);
  lv_obj_set_style_text_font(cap, &lv_font_montserrat_ext_16, 0);
  if (has_color) {
    lv_obj_t *sw = lv_obj_create(row);
    lv_obj_remove_style_all(sw);
    lv_obj_set_size(sw, MISM_SWATCH_PX, MISM_SWATCH_PX);
    lv_obj_set_style_radius(sw, 4, 0);
    lv_obj_set_style_bg_color(sw, lv_color_hex(rgb), 0);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sw, 1, 0);
    lv_obj_set_style_border_color(sw, lv_color_hex(UI_COL_CAPTION), 0);
    lv_obj_clear_flag(sw, LV_OBJ_FLAG_CLICKABLE);
  }
  lv_obj_t *l = lv_label_create(row);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_16, 0);
}

// Under the two rows of a maker's tag: a yes costs the original.
static void mismatchLossLine(lv_obj_t *box) {
  lv_obj_t *l = lv_label_create(box);
  lv_label_set_text(l, T(STR_TW_MISM_LOSS));
  lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_WARN), 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_16, 0);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, MISM_LOSS_Y);
}

// Set while a write is on its way, so the result is picked up once.
static bool s_watching = false;

bool isTagWritePopupOpen() { return scr_tag_write != nullptr; }

// A CFS record on the tag on the reader: emptied like an NTAG's record, its
// key left as it is (mifareErase()).
static bool cfsRecordOnReader() { return cfsErasableOnReader(); }

// What an erase may touch: an NTAG with a record of ours, or a CFS record.
// Never a maker's record (tag_create_ntag.h), which nobody can restore.
static bool eraseWorthAsking() {
  return (tagIsWritableNtag() && tagCachedHasRecord() && !tagOnReaderIsMakers()) ||
         cfsRecordOnReader();
}

void requestTagEraseAsk() {
  s_erase_fmt[0] = 0;
  // Only worth asking when there is something to erase. An unlink from the
  // more info screen usually happens with no tag anywhere near the reader, and
  // a tag that carries nothing has nothing to lose.
  if (!eraseWorthAsking()) return;
  snprintf(s_erase_fmt, sizeof(s_erase_fmt), "%s", tagCachedInfo()->fmt);
  snprintf(s_erase_uid, sizeof(s_erase_uid), "%s", tagCachedUid());
  erase_ask_pending = true;
}

void requestTagEraseNow(const char* uid) {
  // The same gate as the question: a Bambu tag, or one carrying nothing of
  // ours, is left alone even though the user agreed to an erase.
  if (!eraseWorthAsking()) return;
  // The question named a tag; the unlink took seconds. Another one by now
  // was never agreed to.
  if (uid && uid[0] && strcmp(uid, tagCachedUid()) != 0) {
    logSDf("TagWritePopup: erase was agreed for %s, the reader holds %s - dropped",
           uid, tagCachedUid());
    return;
  }
  snprintf(s_erase_fmt, sizeof(s_erase_fmt), "%s", tagCachedInfo()->fmt);
  snprintf(s_erase_uid, sizeof(s_erase_uid), "%s", tagCachedUid());
  erase_now_pending = true;
}

// A modal, not the status line. lbl_status is repainted by the NFC poll from
// app_loop.cpp:984 onward, which runs after the deferred handlers in the same
// pass - a result put there was overwritten before anyone could read it, and
// a refused write looked like nothing had happened at all.
static void showResult(uint8_t code) {
  const bool ok = (code == TW_OK);
  const uint8_t tone = ok ? INFO_DONE : INFO_WARN;
  if (s_mode == ASK_ERASE)
    showInfoPopup(ok ? STR_TW_ERASED : STR_TW_ERASE_FAILED,
                  ok ? STR_TW_ERASED_INFO : tagWriteResultString(code), tone);
  else if (ok)
    // The format that went on: a fixed "OpenSpool" here was read after an ACE
    // or a CFS write as well (22.11.2026).
    showInfoPopupArg(STR_TW_OK, STR_TW_OK_INFO, tagFormatLabel(s_write_fmt), tone);
  else
    showInfoPopup(STR_TW_FAILED, tagWriteResultString(code), tone);
}

// Title, consequence, and the two answers. Everything else is fixed.
static void buildAsk(StringID title, StringID hint, StringID yes, StringID no) {
  scr_tag_write = lv_obj_create(lv_scr_act());
  lv_obj_set_size(scr_tag_write, 480, 320);
  lv_obj_set_pos(scr_tag_write, 0, 0);
  lv_obj_set_style_bg_color(scr_tag_write, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(scr_tag_write, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(scr_tag_write, 0, 0);
  lv_obj_set_style_radius(scr_tag_write, 0, 0);
  lv_obj_set_style_pad_all(scr_tag_write, 0, 0);
  lv_obj_clear_flag(scr_tag_write, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *box = lv_obj_create(scr_tag_write);
  lv_obj_set_size(box, BOX_W, BOX_H);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, 12, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  // The erase is the one of the three that destroys something: a bin in red,
  // the same glyph the tag view's erase button carries. The write and the
  // rewrite keep the amber warning.
  const bool erase = (s_mode == ASK_ERASE);
  lv_obj_t *icon = lv_label_create(box);
  lv_label_set_text(icon, erase ? LV_SYMBOL_TRASH : LV_SYMBOL_WARNING);
  lv_obj_set_style_text_color(icon, lv_color_hex(erase ? UI_COL_BAD_TEXT : UI_COL_WARN), 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_ext_24, 0);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 14);

  lv_obj_t *lbl_q = lv_label_create(box);
  { char qb[48]; copyT(qb, sizeof(qb), title); lv_label_set_text(lbl_q, qb); }
  lv_obj_set_style_text_color(lbl_q, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(lbl_q, &lv_font_montserrat_ext_20, 0);
  lv_obj_set_style_text_align(lbl_q, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_q, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(lbl_q, BOX_W - 40);
  lv_obj_align(lbl_q, LV_ALIGN_TOP_MID, 0, 52);

  // The format belongs in the sentence. "The tag is written" says nothing about
  // what a reader will make of it afterwards, and for the erase it is the only
  // thing that says what is about to be lost.
  if (s_mode == ASK_REWRITE) {
    // The rewrite's hint is the comparison itself: the tag's side and the
    // server's, each with its colour where it has one.
    mismatchRow(box, 98,  STR_TW_MISM_TAG,    s_mism_tag_line, s_mism_tag_has_color, s_mism_tag_rgb);
    mismatchRow(box, 126, STR_TW_MISM_SERVER, s_mism_srv_line, s_mism_srv_has_color, s_mism_srv_rgb);
    if (s_mism_makers) mismatchLossLine(box);
  } else {
    lv_obj_t *lbl_hint = lv_label_create(box);
    { char hb[192];
      // The erase says what is about to be lost, the write says what is about
      // to be put there - and that is now a setting, not a constant.
      const char *arg = (s_mode == ASK_ERASE) ? s_erase_fmt
                      : (s_cfs_variant == CFS_VARIANT_HELD) ? s_held_desc
                                              : tagFormatLabel(s_write_fmt);
      snprintf(hb, sizeof(hb), T(hint), arg[0] ? arg : "OpenSpool");
      lv_label_set_text(lbl_hint, hb); }
    // Body text, not a caption: this line carries what is about to be written
    // or lost, and at 14 px in the caption colour it was the one thing on the
    // popup people could not read from where they stand.
    lv_obj_set_style_text_color(lbl_hint, lv_color_hex(UI_COL_INK_2), 0);
    lv_obj_set_style_text_font(lbl_hint, &lv_font_montserrat_ext_16, 0);
    lv_obj_set_style_text_align(lbl_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(lbl_hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(lbl_hint, BOX_W - 40);
    lv_obj_align(lbl_hint, LV_ALIGN_TOP_MID, 0, 98);
  }

  lv_obj_t *btn_ok = lv_btn_create(box);
  lv_obj_set_size(btn_ok, BTN_W, BTN_H);
  lv_obj_set_pos(btn_ok, 12, BTN_Y);
  // Green says "this is the good outcome", red "this stops something". For an
  // erase that is backwards: the confirming answer is the destructive one, so
  // it is red, and keeping the tag is the neutral way out.
  lv_obj_set_style_radius(btn_ok, 8, 0);
  lv_obj_add_event_cb(btn_ok, [](lv_event_t *e) {
    // Flags only. The NFC work takes as long as it takes and must not run
    // inside the callback, and the overlay cannot delete itself here.
    confirm_pending = true;
    close_pending   = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_ok = lv_label_create(btn_ok);
  { char bb[40];
    if (erase) snprintf(bb, sizeof(bb), LV_SYMBOL_TRASH " %s", T(yes));
    else       copyT(bb, sizeof(bb), yes);
    lv_label_set_text(lbl_ok, bb); }
  lv_obj_set_style_text_font(lbl_ok, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_ok);
  uiBtnRole(btn_ok, erase ? BTN_DANGER : BTN_CONFIRM);

  lv_obj_t *btn_no = lv_btn_create(box);
  lv_obj_set_size(btn_no, BTN_W, BTN_H);
  lv_obj_set_pos(btn_no, BOX_W - BTN_W - 12, BTN_Y);
  lv_obj_set_style_radius(btn_no, 8, 0);
  lv_obj_set_style_shadow_width(btn_no, 0, 0);
  lv_obj_add_event_cb(btn_no, [](lv_event_t *e) {
    close_pending = true;
  }, LV_EVENT_CLICKED, NULL);
  lv_obj_t *lbl_no = lv_label_create(btn_no);
  { char cb[32]; copyT(cb, sizeof(cb), no); lv_label_set_text(lbl_no, cb); }
  lv_obj_set_style_text_font(lbl_no, &lv_font_montserrat_ext_18, 0);
  lv_obj_center(lbl_no);
  // "Not now" and "Keep" are the other fine answer, not a way out of a task.
  uiBtnRole(btn_no, BTN_NEUTRAL);
}

void startTagWriteNoAsk(int spool_id) {
  if (spool_id <= 0 || scr_tag_write) return;
  s_spool_id = spool_id;
  s_mode     = ASK_WRITE;
  s_write_fmt = g_tagwrite_fmt;
  s_cfs_variant = 0;
  logSDf("TagWrite: writing spool %d without asking", spool_id);
  // A question about the same tag waiting to be shown is answered by this.
  mismatch_ask_pending = false;
  if (tagWriteRequest(spool_id, (TagFormat)s_write_fmt, false)) {
    // The same watch a confirmed question sets, so the result popup appears
    // through the one path that already knows how to show it.
    s_watching = true;
    tagBusyShow(false, tagFormatIsMifare(s_write_fmt));
  } else {
    showResult(TW_ERR_WRITE);
    logSD("TagWrite: writer busy, nothing queued");
  }
}

void showTagWriteAskPopup(int spool_id) {
  showTagWriteAskPopupFmt(spool_id, g_tagwrite_fmt);
}

// Says what a card that opens with the factory key already holds, from what
// the probe read. False when the probe found it blank, or never saw it: then
// it is offered as a blank tag. The tag page asks the same (services/cfs_offer).
static bool describeHeldData(const char* uid_str, char* out, size_t out_len) {
  return cfsHeldText(uid_str, out, out_len);
}

void showTagWriteAskPopupFmt(int spool_id, uint8_t fmt, uint8_t variant) {
  if (scr_tag_write || spool_id <= 0) return;
  // Offered as blank, but the probe found data under the factory key: the
  // write would refuse it, so the question says what is there and asks.
  // Also when the caller already named HELD (the tag card decides through
  // services/cfs_offer): the description is filled here either way, and a
  // HELD whose data is gone by now is a blank tag again.
  if (fmt == TAG_FMT_CREALITY && (variant == 0 || variant == CFS_VARIANT_HELD)) {
    const bool held = describeHeldData(g_tag.uid_str, s_held_desc, sizeof(s_held_desc));
    variant = held ? CFS_VARIANT_HELD : 0;
    if (held) logSDf("TagWrite: %s opens with the factory key and holds %s", g_tag.uid_str, s_held_desc);
  }
  s_spool_id  = spool_id;
  s_mode      = ASK_WRITE;
  s_write_fmt = fmt;
  s_cfs_variant = (fmt == TAG_FMT_CREALITY) ? variant : 0;
  if (fmt == TAG_FMT_CREALITY)
    snprintf(s_cfs_asked_uid, sizeof(s_cfs_asked_uid), "%s", g_tag.uid_str);
  logSDf("SHOW: TagWriteAskPopup spool=%d fmt=%s variant=%u", spool_id, tagFormatLabel(fmt),
         (unsigned)s_cfs_variant);
  if (fmt == TAG_FMT_CREALITY && variant == 1)
    buildAsk(STR_TW_CFS_UPD_TITLE, STR_TW_CFS_UPD_HINT, STR_TW_BTN_REWRITE, STR_TW_BTN_SKIP);
  else if (fmt == TAG_FMT_CREALITY && variant == 2)
    buildAsk(STR_TW_CFS_OVR_TITLE, STR_TW_CFS_OVR_HINT, STR_TW_BTN_REWRITE, STR_TW_BTN_SKIP);
  else if (fmt == TAG_FMT_CREALITY && variant == CFS_VARIANT_SPOOL_ID)
    buildAsk(STR_TW_CFS_SID_TITLE, STR_TW_CFS_SID_HINT, STR_TW_BTN_REWRITE, STR_TW_BTN_SKIP);
  else if (fmt == TAG_FMT_CREALITY && variant == CFS_VARIANT_HELD)
    buildAsk(STR_TW_CFS_DATA_TITLE, STR_TW_CFS_DATA_HINT, STR_TW_BTN_OVERWRITE, STR_TW_BTN_SKIP);
  else if (fmt == TAG_FMT_CREALITY)
    buildAsk(STR_TW_CFS_ASK_TITLE, STR_TW_CFS_ASK_HINT, STR_TW_BTN_WRITE, STR_TW_BTN_SKIP);
  else if (tagOnReaderIsMakersTiger())
    buildAsk(STR_TT_MAKER_TITLE, STR_TT_MAKER_HINT, STR_TW_BTN_OVERWRITE, STR_TW_BTN_SKIP);
  else
    buildAsk(STR_TW_ASK_TITLE, STR_TW_ASK_HINT, STR_TW_BTN_WRITE, STR_TW_BTN_SKIP);
}

// The decision was taken in requestTagEraseAsk(); by now the tag state is gone.
static void showTagEraseAskPopup() {
  if (scr_tag_write || !s_erase_fmt[0]) return;
  s_mode = ASK_ERASE;
  logSDf("SHOW: TagEraseAskPopup, tag holds %s", s_erase_fmt);
  buildAsk(STR_TW_ERASE_ASK_TITLE, STR_TW_ERASE_ASK_HINT,
           STR_TW_BTN_ERASE, STR_TW_BTN_KEEP);
}

void askTagEraseFromView() {
  // The view offers the erase only where it can be done, CFS tags included.
  if (scr_tag_write || (!tagIsWritableNtag() && tagCachedKindCode() != TAG_KIND_MIFARE)) return;
  // Kept for the log and for the gate showTagEraseAskPopup() shares; the
  // question itself names no format, it says what erasing does.
  snprintf(s_erase_fmt, sizeof(s_erase_fmt), "%s",
           tagCachedInfo()->fmt[0] ? tagCachedInfo()->fmt : "?");
  snprintf(s_erase_uid, sizeof(s_erase_uid), "%s", tagCachedUid());
  s_mode = ASK_ERASE;
  logSDf("SHOW: TagEraseAskPopup from the tag view, tag holds %s", s_erase_fmt);
  // A maker's signature goes with the erase and cannot be put back.
  if (tagOnReaderIsMakersTiger())
    buildAsk(STR_TT_MAKER_TITLE, STR_TT_MAKER_HINT, STR_TW_BTN_ERASE, STR_TW_BTN_KEEP);
  else
    buildAsk(STR_TV_ERASE_TITLE, STR_TV_ERASE_HINT, STR_TW_BTN_ERASE, STR_TW_BTN_KEEP);
}

// The decision was taken in tagMismatchTick(), which also built the two lines.
static void showTagMismatchPopup() {
  if (scr_tag_write || !s_mismatch_detail[0]) return;
  s_mode = ASK_REWRITE;
  s_write_fmt = g_tagwrite_fmt;
  s_cfs_variant = 0;
  logSDf("SHOW: TagMismatchPopup spool=%d", s_spool_id);
  buildAsk(STR_TW_MISM_TITLE, STR_TW_MISM_HINT, STR_TW_BTN_REWRITE, STR_TW_BTN_KEEP);
}

// Asks once per tag and spool whether a record that disagrees with the spool
// should be written again. Off by default - see g_tagmismatch_ask.
//
// On the loop task and nowhere else: it fetches the spool to compare against.
// The marker survives lifting the spool off the pad on purpose: answering
// "keep" and being asked again the next time the same spool is weighed is the
// behaviour testers reported as the most annoying thing the scale did.
// The tag and spool last asked about, or written: see tagMismatchTick().
static char s_mism_asked_uid[26] = "";
static int  s_mism_asked_id = 0;

// A write of this spool to this tag settles the question. The cached record
// the comparison reads is the one from before the write, so without this the
// question came up right after a write that had worked, and "rewrite" wrote
// the same thing a second and third time (log 25.09.2026, spool 226).
static void mismatchSettle(const char* uid, int spool_id) {
  snprintf(s_mism_asked_uid, sizeof(s_mism_asked_uid), "%s", uid);
  s_mism_asked_id = spool_id;
  mismatch_ask_pending = false;
}

// Compares the tag with the spool and keeps both sides for the question. False
// when they agree. Fetches the spool, so loop task only.
static bool mismatchTake(int spool_id) {
  TagInfo want;
  if (!tagDiffersFromSpool(spool_id, (TagFormat)g_tagwrite_fmt, &want)) return false;

  const TagInfo *have = tagCachedInfo();
  char have_col[10] = "", want_col[10] = "";
  if (have->has_color) snprintf(have_col, sizeof(have_col), " #%02X%02X%02X",
                                have->r, have->g, have->b);
  if (want.has_color)  snprintf(want_col, sizeof(want_col), " #%02X%02X%02X",
                                want.r, want.g, want.b);
  // The words alone; the popup puts the caption and the swatch in front.
  snprintf(s_mism_tag_line, sizeof(s_mism_tag_line), "%s %s%s",
           have->brand, have->material, have_col);
  snprintf(s_mism_srv_line, sizeof(s_mism_srv_line), "%s %s%s",
           want.brand, want.material, want_col);
  snprintf(s_mismatch_detail, sizeof(s_mismatch_detail), "%s: %s\n%s: %s",
           T(STR_TW_MISM_TAG), s_mism_tag_line, T(STR_TW_MISM_SERVER), s_mism_srv_line);
  s_mism_tag_has_color = have->has_color;
  s_mism_srv_has_color = want.has_color;
  s_mism_tag_rgb = ((uint32_t)have->r << 16) | ((uint32_t)have->g << 8) | have->b;
  s_mism_srv_rgb = ((uint32_t)want.r  << 16) | ((uint32_t)want.g  << 8) | want.b;
  s_mism_makers = tagOnReaderIsMakers();
  s_spool_id = spool_id;
  return true;
}

void askMakersTagIfDiffers(int spool_id) {
  if (scr_tag_write || spool_id <= 0) return;
  if (!tagOnReaderIsMakers()) {
    logSD("Tag: the maker's tag left before it was compared, not asking");
    return;
  }
  // The question is settled either way: tagMismatchTick() would ask it again.
  mismatchSettle(g_tag.uid_str, spool_id);
  if (mismatchTake(spool_id)) showTagMismatchPopup();
  else logSDf("Tag: the maker's record agrees with spool %d, not asking", spool_id);
}

void tagMismatchTick() {
  if (!g_tagmismatch_ask) return;
  // Not while a write runs: it compares against what the tag held before.
  if (s_watching || strcmp(tagWriteState(), "pending") == 0) return;
  if (!wifi_ok || !tag_present || !sm_found || sm_id <= 0) return;
  if (!tagIsWritableNtag() || !tagCachedHasRecord()) return;
  if (tagOnReaderNeverOffered()) return;
  if (scr_tag_write || erase_ask_pending || mismatch_ask_pending) return;
  // Not over somebody else's question, and not while a list is being worked
  // through: this one can wait, all of those were asked for.
  //
  // The second tag question is in that list for a further reason: it is
  // waiting for a tag to change, and this popup goes up precisely because one
  // did. Both at once would ask about the same tag twice.
  if (isConfirmPopupOpen() || isSpoolFlowIdInputOpen() ||
      isSpoolFlowLinkEntryOpen() || isSecondTagPopupOpen())
    return;

  if (s_mism_asked_id == sm_id && strcmp(s_mism_asked_uid, g_tag.uid_str) == 0) return;
  // Before the request, not after: the comparison costs a GET, and a pair that
  // turns out to agree must not pay for it again on the very next pass.
  snprintf(s_mism_asked_uid, sizeof(s_mism_asked_uid), "%s", g_tag.uid_str);
  s_mism_asked_id = sm_id;

  // An original Anycubic tag holds 144 bytes: no question that could only end
  // in "does not fit".
  if (!tagFormatFitsBytes(g_tagwrite_fmt, tagCachedBytes())) return;
  if (!mismatchTake(sm_id)) return;
  mismatch_ask_pending = true;
  logSDf("Tag: spool %d disagrees with the tag, asking", sm_id);
}

int tagWriteAskSpool() {
  if (!scr_tag_write || close_pending || s_mode == ASK_ERASE) return 0;
  return s_spool_id;
}

bool tagWriteAskIsRewrite() { return s_mode == ASK_REWRITE; }

int tagWriteAskCfsVariant() {
  // Only the write question has the CFS wording; an unfinished write asks
  // about finishing, which the page's generic card says.
  if (!tagWriteAskSpool() || s_mode != ASK_WRITE || s_write_fmt != TAG_FMT_CREALITY) return -1;
  return s_cfs_variant;
}

const char* tagWriteAskHeldText() { return s_held_desc; }

void tagWriteAskAnswer(bool yes) {
  if (!tagWriteAskSpool()) return;
  logSDf("TagWritePopup: answered from the browser, %s", yes ? "yes" : "no");
  confirm_pending = yes;
  close_pending   = true;
}

// The agreed write as a request. Finishing a cut write goes to that tag and no
// other: the question may have stood while the spools were swapped.
// The CFS target is armed only once the request is parked. Armed before a
// request the writer turned down, it stayed standing and the next MIFARE job,
// whoever parked it, ran with this question's tag, wait notice and overwrite.
static bool requestWrite() {
  const bool queued = (s_mode == ASK_UNFINISHED)
    ? tagWriteRequestFor(s_spool_id, (TagFormat)s_write_fmt, s_unf_uid)
    : tagWriteRequest(s_spool_id, (TagFormat)s_write_fmt, false);
  if (queued) armCfsTarget();
  return queued;
}

// Hands the agreed write or erase to the writer and puts up the busy card.
// s_mode says which of the two it is.
static void queueTagJob() {
  // No link flag any of the three ways: the write follows a link that already
  // happened, the rewrite a spool that is already bound, and the erase an
  // unlink. The format is the one set in Settings > Scale; it used to be
  // OpenSpool with no way to say otherwise, which left an ACE user no path at
  // all from the device.
  // A 4 byte UID is a MIFARE tag: its erase waits for the tag like a CFS write.
  // Armed after it is parked, for the reason requestWrite() gives.
  const bool mifare_erase = (s_mode == ASK_ERASE) && strlen(s_erase_uid) == TAG_UID_STR_LEN_MIFARE;
  const bool queued = (s_mode == ASK_ERASE)
                        ? tagWriteRequestErase(s_erase_uid)
                        : requestWrite();
  if (queued && mifare_erase) tagWriteMifareTarget(s_erase_uid, cfsWaitNotice, true);
  if (queued) {
    s_watching = true;
    // From here to the result the loop is busy with the tag and the screen
    // would say nothing. The question is gone by now, so the pool holds one
    // of the two at a time.
    tagBusyShow(s_mode == ASK_ERASE,
                mifare_erase || (s_mode != ASK_ERASE && tagFormatIsMifare(s_write_fmt)));
  } else {
    // Only reachable when another write is still parked, which the tag page
    // could have started. Saying so beats a popup that closes and does nothing.
    showResult(TW_ERR_WRITE);
    logSDf("TagWritePopup: writer busy, nothing queued");
  }
}

void tagUnfinishedNotice(const uint8_t* uid, uint8_t uid_len, const char* uid_str) {
  // Any other tag put down replaces a question still waiting for its turn.
  s_unf_ask_pending = tagPendingFor(uid, uid_len, &s_unf_mark);
  if (!s_unf_ask_pending) return;
  s_unf_since_ms = millis();
  snprintf(s_unf_uid, sizeof(s_unf_uid), "%s", uid_str ? uid_str : "");
  logSDf("Tag: %s was left half written (spool %d, %s)", s_unf_uid, s_unf_mark.spool_id,
         tagFormatLabel(s_unf_mark.fmt));
}

// Asks once the screen is free, as long as the tag is still lying there.
static void unfinishedAskTick() {
  if (!s_unf_ask_pending) return;
  if (!tag_present || millis() - s_unf_since_ms > UNFINISHED_ASK_WAIT_MS) {
    s_unf_ask_pending = false;
    return;
  }
  if (scr_tag_write || s_watching || uiModalWaiting() || lookupPending() ||
      strcmp(tagWriteState(), "pending") == 0) return;
  s_unf_ask_pending = false;
  // A question that came up first may have written the tag in the meantime.
  if (!tagPendingFor(s_unf_mark.uid, s_unf_mark.uid_len, &s_unf_mark)) return;
  s_spool_id    = s_unf_mark.spool_id;
  s_mode        = ASK_UNFINISHED;
  s_write_fmt   = s_unf_mark.fmt;
  // A CFS write goes to this tag and no other, and finishes over whatever
  // the cut left on it: the marker is what lets mifareWrite() do that, so no
  // overwrite is asked for.
  s_cfs_variant = 0;
  snprintf(s_cfs_asked_uid, sizeof(s_cfs_asked_uid), "%s", s_unf_uid);
  mismatch_ask_pending = false;
  logSDf("SHOW: TagUnfinishedPopup spool=%d fmt=%s", s_spool_id, tagFormatLabel(s_write_fmt));
  buildAsk(STR_TW_UNF_TITLE, STR_TW_UNF_HINT, STR_TW_BTN_WRITE, STR_TW_BTN_LEAVE);
}

void handleTagWritePopupDeferredActions() {
  // The result of a write or erase that is already running. tagWriteTick()
  // carries it out on this same loop task, so the state settles within a pass.
  if (s_watching && strcmp(tagWriteState(), "pending") != 0) {
    s_watching = false;
    const uint8_t code = tagWriteResultCode();
    tagBusyHide();
    if (code == TW_OK && s_mode != ASK_ERASE) mismatchSettle(g_tag.uid_str, s_spool_id);
    // The screen still shows what the half written tag read as. Cleared, the
    // next poll reads the finished record like a tag just put down.
    if (code == TW_OK && s_mode == ASK_UNFINISHED) clearTagDisplay();
    if (s_write_fmt == TAG_FMT_CREALITY && code == TW_ERR_NO_TAG) s_cfs_asked_uid[0] = '\0';
    showResult(code);
    logSDf("TagWritePopup: finished, mode=%d code=%u", (int)s_mode,
           (unsigned)code);

  }

  // An erased tag keeps its record on screen: the display was painted from the
  // cache when the tag was read, and nothing reads it again by itself.
  //
  // Outside the block above on purpose. That one only fires for a write this
  // popup started, while the web interface erases through the same tick and
  // never touches this popup at all - so asking the writer covers both ways
  // out with one mechanism.
  //
  // clearTagDisplay() is the same handle the unlink uses: labels, tag state
  // and both lookup markers go, so the next poll treats the tag on the pad as
  // new, reads it again and paints what is actually on it now - nothing.
  if (tagWriteTakeErased()) {
    logSD("Tag: erased, clearing it off the screen so the next poll re-reads");
    clearTagDisplay();
  }

  if (erase_ask_pending) {
    erase_ask_pending = false;
    showTagEraseAskPopup();
  }

  // Agreed to together with the unlink, so straight to the writer. Never
  // parked while another popup or write is busy: the tag on the reader by then
  // may be a different one, and nothing checks it again before the erase.
  if (erase_now_pending) {
    erase_now_pending = false;
    if (scr_tag_write || s_watching) {
      logSD("TagWritePopup: erase dropped, the writer is busy");
    } else {
      s_mode = ASK_ERASE;
      logSDf("TagWritePopup: erasing without a question, tag holds %s", s_erase_fmt);
      queueTagJob();
    }
  }

  if (mismatch_ask_pending) {
    mismatch_ask_pending = false;
    // A write that started after the question was taken answers it.
    if (!s_watching) showTagMismatchPopup();
  }

  unfinishedAskTick();

  if (!close_pending) return;
  close_pending = false;

  if (scr_tag_write) { lv_obj_del(scr_tag_write); scr_tag_write = nullptr; }

  if (!confirm_pending) {
    logSDf("TagWritePopup: declined, mode=%d", (int)s_mode);
    // Left as it is on purpose - written elsewhere, or not wanted any more:
    // asking on every placement from now on would only be in the way.
    if (s_mode == ASK_UNFINISHED) tagPendingDrop(s_unf_mark.uid, s_unf_mark.uid_len);
    return;
  }
  confirm_pending = false;

  queueTagJob();
}
