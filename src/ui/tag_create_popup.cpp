#include "ui/tag_create_popup.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <lvgl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// backend_api.h brings ArduinoJson, whose templates have a parameter T:
// before lang.h, which defines T().
#include "services/backend_api.h"
#include "ui/spoolman_lookup.h"
#include "app/app_state.h"
#include "app/backend_switch.h"
#include "app_config.h"
#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/density_rules.h"
#include "services/load_cell.h"
#include "services/server_reach.h"
#include "services/spool_cache.h"
#include "services/spool_start.h"
#include "services/tag_create.h"
#include "services/tag_db_match.h"
#include "services/user_options.h"
#include "ui/main_screen_helpers.h"
#include "ui/num_pad.h"
#include "ui/price_pad.h"
#include "ui/spool_flow_internal.h"
#include "ui/spool_options_popup.h"
#include "ui/tag_db_diff_popup.h"
#include "ui/new_spool_done_popup.h"
#include "ui/theme.h"
#include "ui/ui_common.h"

// The lines of the card, as on the copy confirmation.
#define TCP_LINE_H   26
#define TCP_SWATCH   18
#define TCP_GAP       8
// The answer row: create and cancel on either side, Options between them.
#define TCP_PRICE_W  80
#define TCP_ANSWER_W ((UI_POPUP_W - 2 * UI_CARD_ROW_X - 2 * TCP_GAP - TCP_PRICE_W) / 2)
// Options with what was set under it as a second line: the two lines' tops.
#define TCP_OPT_LINE1_Y  9
#define TCP_OPT_LINE2_Y  29
// A density typed in when no source had one: "1.24".
#define TCP_DENSITY_MAX_CHARS  4

// What the loop is to do for the card on its next pass.
enum TcpJob : uint8_t { TCP_IDLE = 0, TCP_PLAN, TCP_CREATE };

static lv_obj_t*       s_scr    = nullptr;
static lv_obj_t*       s_status = nullptr;
static lv_obj_t*       s_btn_ok = nullptr;
static lv_obj_t*       s_lbl_opt  = nullptr;   // "Options"
static lv_obj_t*       s_lbl_opt_value = nullptr;   // what was set under it
static lv_obj_t*       s_swatch = nullptr;
static lv_obj_t*       s_name   = nullptr;   // the product and colour beside it
static lv_obj_t*       s_meta   = nullptr;
// Where the tag and the database entry for its filament disagree.
static TagDbDiff       s_diffs[TAG_DB_DIFFS_MAX];
static int             s_diff_n = 0;
// What the spool cost, 0 while none was typed in.
static float           s_price  = 0.0f;
// The empty spool picked under Options, inactive for the card's own chain.
static SpoolChoice     s_choice;
// Its weight when the Options opened: the label weight is guessed again only
// when it changed, not off a reading that may have moved since the card.
static uint16_t        s_choice_was_g = 0;
static TcpJob          s_job    = TCP_IDLE;
static TagCreateInput  s_in;
// The input came from the database picker, not from the tag: its colours are
// drawn from the input, the tag on the pad may have none.
static bool            s_picked = false;
static TagFilamentPlan s_plan;
// The full weight the spool is filed with (labelWeight()), whether nothing
// named it and it is only assumed, and the one typed in under Options, 0
// while none was.
static int             s_label_weight = 0;
static bool            s_label_assumed = false;
// The assumed weight came off a spool on the pad, not from an empty one.
static bool            s_label_from_reading = false;
static int             s_label_typed_g = 0;
static int             s_label_typed_was_g = 0;
// Cancel hides the card from its own callback; the loop deletes it.
static bool            s_close_pending = false;
// The plan is asked again before a create when it may no longer hold: after
// a failed try that left no filament behind, so a vendor made on the way, or
// a filament the server made although its answer was lost, is found rather
// than made twice; and after a switch of backend or host.
static bool            s_plan_stale = false;
static uint32_t        s_plan_gen   = 0;

lv_obj_t* tagCreatePopupScreen() { return s_scr; }

bool tagCreateOffered() {
  TagCreateInput in;
  return backendCanCreateFromTag() && tagCreateInputFromTag(&in);
}

void tagCreateEntryTap(lv_event_t*) {
  logSD("BTN: New from tag");
  newtag_open_pending = true;
}

void closeTagCreatePopup() {
  closeSpoolOptions();
  closePricePad();
  closeTagDbDiffPopup();
  releaseScreen(&s_scr);
  s_status = nullptr;
  s_btn_ok = nullptr;
  s_lbl_opt = nullptr;
  s_lbl_opt_value = nullptr;
  s_swatch = nullptr;
  s_name = nullptr;
  s_meta = nullptr;
  s_job = TCP_IDLE;
}

// ------------------------------------------------------------
//  Weights
// ------------------------------------------------------------

// What the new spool starts with, off the pad as it stands (spool_start.h),
// weighed against the empty spool the inventory has on file for it. The plan
// brings that in, so the line is refreshed once the plan is.
static uint8_t s_tare_from = TARE_NONE;

static SpoolStart startValues() {
  TareQuality q = TARE_Q_NONE;
  const int tare = spoolChoiceTare(s_choice, tagCreateTare(s_in, s_plan, &s_tare_from, &q),
                                   &s_tare_from, &q);
  const float gross = (g_scale_fitted && scale_ready) ? scale_weight_g : 0.0f;
  return spoolStartValues(gross, tare, q, s_label_weight);
}

static bool tareInherited() { return s_tare_from == TARE_FILAMENT || s_tare_from == TARE_VENDOR; }

// The full weight to file: the one typed in under Options, the tag's own
// (or the database entry's, merged into the input), the found filament's;
// with none of them, assumed from the reading (spoolAssumedLabelG()).
static int labelWeight() {
  s_label_assumed = false;
  s_label_from_reading = false;
  if (s_label_typed_g > 0) return s_label_typed_g;
  if (s_in.net_weight_g > 0) return s_in.net_weight_g;
  if (s_plan.state == TFS_FOUND && s_plan.found_net_weight_g > 0) return s_plan.found_net_weight_g;
  s_label_assumed = true;
  uint8_t from = TARE_NONE;
  TareQuality q = TARE_Q_NONE;
  const int tare = spoolChoiceTare(s_choice, tagCreateTare(s_in, s_plan, nullptr, nullptr), &from, &q);
  const bool weighed = g_scale_fitted && scale_ready && tare > 0;
  const float net = weighed ? scale_weight_g - (float)tare : -1.0f;
  s_label_from_reading = net >= START_MIN_NET_G;
  return spoolAssumedLabelG(net);
}

// After the plan or a database entry: a weight they name replaces the guess,
// but a guess made off a spool on the pad stays the one the card showed, not
// one off a reading that has moved since (the spool lifted before Create).
static void relabel() {
  const int was = s_label_weight;
  const bool keep = s_label_assumed && s_label_from_reading;
  s_label_weight = labelWeight();
  if (keep && s_label_assumed) {
    s_label_weight = was;
    s_label_from_reading = true;
  }
}

// ------------------------------------------------------------
//  The status line and the create button
// ------------------------------------------------------------

static void showStatus(const char* text, uint32_t color, bool can_create) {
  if (!s_status) return;
  lv_label_set_text(s_status, text);
  lv_obj_set_style_text_color(s_status, lv_color_hex(color), 0);
  if (!s_btn_ok) return;
  if (can_create) lv_obj_clear_state(s_btn_ok, LV_STATE_DISABLED);
  else            lv_obj_add_state(s_btn_ok, LV_STATE_DISABLED);
}

// The plan lacks a density and the table has one for the material: the card
// offers it, and the Options offer changing it.
static bool densityOffered() {
  return s_plan.state == TFS_NEEDS_DENSITY && densityTypical(s_in.material) > 0.0f;
}

// What the card says while the plan lacks a density, with the material's
// typical value where there is one.
static void showDensityStatus() {
  const float typical = densityTypical(s_in.material);
  if (typical <= 0.0f) { showStatus(T(STR_TAGNEW_NEEDS_DENSITY), UI_COL_WARN, true); return; }
  char buf[96];
  snprintf(buf, sizeof(buf), T(STR_TAGNEW_DENSITY_TYPICAL), s_in.material, typical);
  showStatus(buf, UI_COL_WARN, true);
}

// The create button takes the offered density, asks for one where there is
// none, and creates otherwise.
static void setOkCaption() {
  if (!s_btn_ok) return;
  int text_id = STR_COPY_CARD_CREATE;
  if (s_plan.state == TFS_NEEDS_DENSITY)
    text_id = densityOffered() ? STR_DENSITY_TAKE : STR_TAGNEW_DENSITY_BTN;
  lv_label_set_text(lv_obj_get_child(s_btn_ok, 0), T(text_id));
}

static void refreshOptions();

static void showPlan() {
  char buf[96];
  setOkCaption();
  refreshOptions();
  switch (s_plan.state) {
    case TFS_FOUND:
      snprintf(buf, sizeof(buf), T(STR_TAGNEW_FOUND), s_plan.filament_id);
      showStatus(buf, UI_COL_GOOD, true);
      break;
    case TFS_CREATE_DB:
      // A tag the database knows: the tag's values, the entry's for the rest.
      if (!s_picked && (s_plan.db_found || s_in.db_id[0]))
        showStatus(T(STR_TAGNEW_TAG_PLUS_DB), UI_COL_ACCENT, true);
      else
        showStatus(T(backendIsFilaMan() ? STR_TAGNEW_FROM_FDB : STR_TAGNEW_FROM_DB), UI_COL_ACCENT, true);
      break;
    case TFS_CREATE_TAG:    showStatus(T(STR_TAGNEW_FROM_TAG), UI_COL_ACCENT, true);        break;
    case TFS_NOT_NEEDED:    showStatus(T(STR_TAGNEW_BAMBUDDY), UI_COL_INK_SOFT, true);      break;
    case TFS_NEEDS_CATALOG: showStatus(T(STR_TAGNEW_NEEDS_CATALOG), UI_COL_WARN, false);    break;
    case TFS_NEEDS_DENSITY: showDensityStatus();                                           break;
    default:
      snprintf(buf, sizeof(buf), T(STR_TAGNEW_FAILED), s_plan.http_code);
      showStatus(buf, UI_COL_BAD_TEXT, false);
      break;
  }
}

// ------------------------------------------------------------
//  The card
// ------------------------------------------------------------

static lv_obj_t* buildBox() {
  s_scr = lv_obj_create(lv_scr_act());
  lv_obj_set_size(s_scr, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_pos(s_scr, 0, 0);
  lv_obj_set_style_bg_color(s_scr, lv_color_hex(UI_COL_SCRIM), 0);
  lv_obj_set_style_bg_opa(s_scr, UI_OPA_SCRIM, 0);
  lv_obj_set_style_border_width(s_scr, 0, 0);
  lv_obj_set_style_radius(s_scr, 0, 0);
  lv_obj_set_style_pad_all(s_scr, 0, 0);
  lv_obj_clear_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* box = lv_obj_create(s_scr);
  lv_obj_set_size(box, UI_POPUP_W, UI_CARD_H);
  lv_obj_align(box, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(UI_COL_SURFACE), 0);
  lv_obj_set_style_border_color(box, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_radius(box, UI_RADIUS_BOX, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  return box;
}

static void buildHead(lv_obj_t* box) {
  lv_obj_t* icon = lv_label_create(box);
  lv_label_set_text(icon, LV_SYMBOL_PLUS);
  lv_obj_set_style_text_color(icon, lv_color_hex(UI_COL_ACCENT), 0);
  lv_obj_set_style_text_font(icon, UI_FONT_ICON, 0);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, UI_CARD_ICON_Y);

  lv_obj_t* title = lv_label_create(box);
  lv_label_set_text(title, T(s_picked ? STR_COPY_CONFIRM_TITLE : STR_NEWTAG_TITLE));
  lv_obj_set_style_text_color(title, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(title, UI_FONT_HEADLINE, 0);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(title, UI_POPUP_W - UI_CARD_TEXT_PAD);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, UI_CARD_TITLE_Y);
}

// Product and colour. A tag that names no colour (ACE, OpenSpool, Creality,
// Snapmaker) takes the name of the database entry it was matched with, once
// the plan has found one: the entry's own, which holds the line as well -
// FilaMan's "Matte - Sakura Pink", whose colour name alone drops "Matte".
static void identityName(char* out, size_t out_size) {
  const char* color = s_in.color_name[0] ? s_in.color_name
                    : s_in.db_name[0]    ? s_in.db_name : s_in.db_color_name;
  joinMaterialName(s_in.product, color, out, out_size);
}

// Line 1: the colour and the product, as one centred group.
static void buildIdentity(lv_obj_t* box) {
  lv_obj_t* row = lv_obj_create(box);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, UI_POPUP_W - UI_CARD_TEXT_PAD, TCP_LINE_H);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, UI_CARD_TEXT_Y - 4);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, TCP_GAP, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t* sw = lv_obj_create(row);
  lv_obj_set_size(sw, TCP_SWATCH, TCP_SWATCH);
  lv_obj_set_style_radius(sw, UI_RADIUS_INPUT, 0);
  lv_obj_set_style_border_width(sw, 1, 0);
  lv_obj_set_style_border_color(sw, lv_color_hex(UI_COL_POPUP_BORDER), 0);
  lv_obj_set_style_pad_all(sw, 0, 0);
  lv_obj_clear_flag(sw, LV_OBJ_FLAG_SCROLLABLE);
  s_swatch = sw;
  if (s_picked) {
    char rgba[10];
    snprintf(rgba, sizeof(rgba), "%s", s_in.clear ? "FFFFFF00" : s_in.color_hex);
    swatchPaintHex(sw, rgba);
  } else if (g_tag.color.valid || s_in.color_count == 0) {
    swatchPaint(sw, g_tag.color);
  } else {
    // An NTAG of another maker: its colour is in the input, not in g_tag.
    swatchPaintHex(sw, s_in.color_hex);
  }
  // A gradient or dual colour spool: its first two colours, the way the tag
  // view draws it.
  if (s_in.color_count >= 2) {
    lv_obj_set_style_bg_grad_color(sw, lv_color_hex(strtoul(s_in.colors_hex[1], nullptr, 16)), 0);
    lv_obj_set_style_bg_grad_dir(sw, LV_GRAD_DIR_VER, 0);
  }

  char name[80];
  identityName(name, sizeof(name));
  lv_obj_t* lbl = lv_label_create(row);
  s_name = lbl;
  lv_label_set_text(lbl, name);
  lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(lbl, UI_FONT_TITLE, 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_style_max_width(lbl, UI_POPUP_W - UI_CARD_TEXT_PAD - TCP_SWATCH - TCP_GAP, 0);
}

static lv_obj_t* textLine(lv_obj_t* box, const lv_font_t* font, uint32_t color, int y) {
  lv_obj_t* lbl = lv_label_create(box);
  lv_obj_set_style_text_color(lbl, lv_color_hex(color), 0);
  lv_obj_set_style_text_font(lbl, font, 0);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_width(lbl, UI_POPUP_W - UI_CARD_TEXT_PAD);
  lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, y);
  return lbl;
}

// Line 2: whose it is, the article number, and what the spool starts with.
// A reading that could not be taken as the spool's says why instead, and
// stands alone on the line: the hint matters more than the maker's name.
static void refreshMeta() {
  if (!s_meta) return;
  const SpoolStart start = startValues();
  char weight[64], meta[112];
  spoolStartText(start, tareInherited(), weight, sizeof(weight));
  const bool plain = start.verdict == START_FULL || start.verdict == START_PARTIAL;
  // Only where the line names the assumed weight: a full spool against a
  // stored empty one files what it reads instead. A line that is a hint
  // already ("empty spool unknown") would wrap into the status below; the
  // Options' full weight row says it there in amber.
  if (s_label_assumed && plain && start.initial_g == start.label_g) {
    const size_t n = strlen(weight);
    snprintf(weight + n, sizeof(weight) - n, " %s", T(STR_TAGNEW_W_ASSUMED));
  }
  if (!plain)               snprintf(meta, sizeof(meta), "%s", weight);
  else if (s_in.article[0]) snprintf(meta, sizeof(meta), "%s | %s | %s", s_in.vendor, s_in.article, weight);
  else                      snprintf(meta, sizeof(meta), "%s | %s", s_in.vendor, weight);
  lv_label_set_text(s_meta, meta);
}

// Line 3: the filament, filled in once the lookup has answered.
static void buildLines(lv_obj_t* box) {
  s_meta = textLine(box, UI_FONT_SMALL, UI_COL_INK_SOFT, UI_CARD_TEXT_Y - 4 + TCP_LINE_H + 4);
  refreshMeta();

  s_status = textLine(box, UI_FONT_BODY, UI_COL_INK_SOFT, UI_CARD_TEXT_Y - 4 + 2 * TCP_LINE_H + 8);
  lv_label_set_text(s_status, T(STR_TAGNEW_SEARCHING));
}

static lv_obj_t* answerButton(lv_obj_t* box, int x, int w, bool ok, int text_id) {
  lv_obj_t* btn = lv_btn_create(box);
  lv_obj_set_size(btn, w, UI_POPUP_BTN_H);
  lv_obj_set_pos(btn, x, UI_CARD_ROW_Y);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_DISABLED_BG), LV_STATE_DISABLED);
  lv_obj_set_style_radius(btn, UI_RADIUS_BTN, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_t* lbl = lv_label_create(btn);
  lv_label_set_text(lbl, T(text_id));
  lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_DISABLED_TEXT), LV_STATE_DISABLED);
  lv_obj_set_style_text_font(lbl, UI_FONT_TITLE, 0);
  lv_obj_center(lbl);
  // The decline is dressed by the caller (styleLeaveButton), not here.
  if (ok) uiBtnRole(btn, BTN_CONFIRM);
  return btn;
}

// Options says what was set under it on a second line: the empty spool
// picked, else the price; alone in the middle while nothing was.
static void refreshOptions() {
  if (!s_lbl_opt || !s_lbl_opt_value) return;
  char buf[16] = "";
  uint32_t col = UI_COL_INK_2;
  if (spoolChoiceActive(s_choice)) { snprintf(buf, sizeof(buf), "%u g", (unsigned)s_choice.weight_g); col = UI_COL_ACCENT; }
  else if (s_price > 0.0f)         snprintf(buf, sizeof(buf), "%.2f", s_price);
  lv_label_set_text(s_lbl_opt_value, buf);
  lv_obj_set_style_text_color(s_lbl_opt_value, lv_color_hex(col), 0);
  if (buf[0]) lv_obj_align(s_lbl_opt, LV_ALIGN_TOP_MID, 0, TCP_OPT_LINE1_Y);
  else        lv_obj_center(s_lbl_opt);
}

static void showDensityPad();

// Back from the Options: the card reads its values again.
static void onOptionsClosed(bool density) {
  if (s_choice.weight_g != s_choice_was_g || s_label_typed_g != s_label_typed_was_g) {
    s_label_weight = labelWeight();
    if (s_label_typed_g != s_label_typed_was_g)
      logSDf("TagCreate: full weight %d g typed in", s_label_typed_g);
  }
  refreshOptions();
  refreshMeta();
  if (density) showDensityPad();
}

// Where the empty spool the card weighs against comes from, for Automatic.
static int autoTareFrom(uint8_t from) {
  if (from == TARE_FILAMENT) return STR_SPICK_FROM_FILAMENT;
  if (from == TARE_VENDOR)   return STR_SPICK_FROM_VENDOR;
  return s_picked ? STR_SPICK_FROM_DB : STR_SPICK_FROM_TAG;
}

static void openOptions() {
  uint8_t from = TARE_NONE;
  const int auto_tare = tagCreateTare(s_in, s_plan, &from, nullptr);
  SpoolOptionsSpec spec = {};
  spec.card        = s_scr;
  spec.price       = &s_price;
  spec.choice      = &s_choice;
  spec.auto_tare_g = auto_tare;
  spec.auto_from   = autoTareFrom(from);
  spec.maker       = s_in.vendor;
  spec.density     = densityOffered();
  spec.full_g      = &s_label_typed_g;
  spec.full_auto_g = s_label_typed_g > 0 ? 0 : s_label_weight;
  spec.full_assumed = s_label_assumed;
  s_choice_was_g   = s_choice.weight_g;
  s_label_typed_was_g = s_label_typed_g;
  spec.on_close    = onOptionsClosed;
  showSpoolOptions(spec);
}

static void buildOptionsButton(lv_obj_t* box) {
  lv_obj_t* btn = lv_btn_create(box);
  lv_obj_set_size(btn, TCP_PRICE_W, UI_POPUP_BTN_H);
  lv_obj_set_pos(btn, UI_CARD_ROW_X + TCP_ANSWER_W + TCP_GAP, UI_CARD_ROW_Y);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_ROW), 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_ROW_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(UI_COL_LINE), 0);
  lv_obj_set_style_radius(btn, UI_RADIUS_BTN, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_pad_all(btn, 0, 0);
  lv_obj_add_event_cb(btn, [](lv_event_t*) {
    if (s_job != TCP_IDLE || spoolOptionsOpen()) return;
    logSD("BTN: TagCreate -> Options");
    openOptions();
  }, LV_EVENT_CLICKED, NULL);
  s_lbl_opt = lv_label_create(btn);
  lv_label_set_text(s_lbl_opt, T(STR_WP_OPTIONS));
  lv_obj_set_style_text_color(s_lbl_opt, lv_color_hex(UI_COL_INK_2), 0);
  lv_obj_set_style_text_font(s_lbl_opt, UI_FONT_SMALL, 0);
  s_lbl_opt_value = lv_label_create(btn);
  lv_obj_set_style_text_font(s_lbl_opt_value, UI_FONT_CAPTION, 0);
  lv_obj_align(s_lbl_opt_value, LV_ALIGN_TOP_MID, 0, TCP_OPT_LINE2_Y);
  refreshOptions();
}

// Only the plan is asked for: the loop runs it with the density in the
// input, and the card says what it found.
static void takeDensity(float density) {
  s_in.user_density = density;
  const bool typical = fabsf(density - densityTypical(s_in.material)) < 0.005f;
  logSDf("TagCreate: density %.2f %s", density,
         typical ? "taken from the typical values" : "typed in");
  showStatus(T(STR_TAGNEW_SEARCHING), UI_COL_INK_SOFT, false);
  s_job = TCP_PLAN;
}

// From the pad's own button.
static bool onDensityDone(const char* text) {
  const float d = atof(text);
  if (!densityPlausible(d)) {
    numPadSetHint(T(STR_DENSITY_PAD_HINT), true);
    return false;
  }
  takeDensity(d);
  return true;
}

// Over the card, which stays as it is: leaving the pad is back on it. With a
// typical value it opens on that value: OK takes it, the first key replaces it.
static void showDensityPad() {
  const float typical = densityTypical(s_in.material);
  char initial[8] = "", hint[160];
  if (typical > 0.0f) {
    snprintf(initial, sizeof(initial), "%.2f", typical);
    snprintf(hint, sizeof(hint), T(STR_DENSITY_PAD_TYPICAL), s_in.material, typical);
  } else {
    copyT(hint, sizeof(hint), STR_DENSITY_PAD_HINT);
  }
  NumPadSpec spec = {};
  spec.title      = T(STR_DENSITY_PAD_TITLE);
  spec.hint       = hint;
  spec.unit       = "";
  spec.primary    = T(STR_BTN_OK);
  spec.initial    = initial;
  spec.max_chars  = TCP_DENSITY_MAX_CHARS;
  spec.decimal    = true;
  spec.help_title = -1;
  spec.on_done    = onDensityDone;
  spec.on_leave   = nullptr;
  showNumPad(spec);
}

static void buildAnswers(lv_obj_t* box) {
  s_btn_ok = answerButton(box, UI_CARD_ROW_X, TCP_ANSWER_W, true, STR_COPY_CARD_CREATE);
  lv_obj_add_state(s_btn_ok, LV_STATE_DISABLED);   // until the lookup has answered
  lv_obj_add_event_cb(s_btn_ok, [](lv_event_t*) {
    if (s_job != TCP_IDLE) return;
    if (densityOffered()) {
      logSD("BTN: TagCreate -> Take density");
      takeDensity(densityTypical(s_in.material));
      return;
    }
    if (s_plan.state == TFS_NEEDS_DENSITY) {
      logSD("BTN: TagCreate -> Density");
      showDensityPad();
      return;
    }
    logSD("BTN: TagCreate -> Create");
    showStatus(T(STR_TAGNEW_CREATING), UI_COL_INK_SOFT, false);
    s_job = TCP_CREATE;
  }, LV_EVENT_CLICKED, NULL);

  buildOptionsButton(box);

  lv_obj_t* no = answerButton(box, UI_POPUP_W - TCP_ANSWER_W - UI_CARD_ROW_X, TCP_ANSWER_W,
                              false, STR_CANCEL);
  styleLeaveButton(no);
  lv_obj_add_event_cb(no, [](lv_event_t*) {
    logSD("BTN: TagCreate -> Cancel");
    // Hidden here, deleted by the loop: this is the button's own callback.
    if (s_scr) lv_obj_add_flag(s_scr, LV_OBJ_FLAG_HIDDEN);
    s_job = TCP_IDLE;
    s_close_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

static void buildCard() {
  spoolChoiceClear(&s_choice);
  s_label_typed_g = 0;
  tagFilamentPlanClear(&s_plan);
  s_label_weight = labelWeight();
  s_price = 0.0f;

  lv_obj_t* box = buildBox();
  buildHead(box);
  buildIdentity(box);
  buildLines(box);
  buildAnswers(box);
  s_job = TCP_PLAN;
}

void showTagCreatePopup() {
  logSD("SHOW: TagCreatePopup");
  closeTagCreatePopup();
  if (!tagCreateInputFromTag(&s_in)) {
    logSD("TagCreate: no tag to create from");
    return;
  }
  s_picked = false;
  buildCard();
}

void showTagCreatePopupFor(const TagCreateInput& in) {
  logSD("SHOW: TagCreatePopup (picked)");
  closeTagCreatePopup();
  s_in = in;
  s_picked = true;
  buildCard();
}

// ------------------------------------------------------------
//  The loop's part
// ------------------------------------------------------------

// The user's answer to the differences: the database's values, or the tag's
// as they stand.
static void onDiffAnswer(bool take_db) {
  logSDf("TagCreate: %d difference(s), %s", s_diff_n, take_db ? "database taken" : "tag kept");
  if (!take_db) return;
  for (int i = 0; i < s_diff_n; i++) {
    tagDbTake(&s_in, s_diffs[i]);
    if (s_diffs[i].field == TDF_COLOR && s_swatch) swatchPaintHex(s_swatch, s_in.color_hex);
  }
  relabel();
  refreshMeta();
}

// The database knows the tag's filament: what the tag lacks comes from the
// entry, and where both say something different, the user is asked. The
// tag stays as it is until then (tag_db_match.h).
static void mergeDbEntry() {
  s_diff_n = tagDbCompare(s_in, s_plan.db, s_diffs, TAG_DB_DIFFS_MAX);
  tagDbFill(&s_in, s_plan.db);
  if (s_name) {
    char name[80];
    identityName(name, sizeof(name));
    lv_label_set_text(s_name, name);
  }
  // The plan was made from the tag alone; the create asks it again with the
  // entry linked, so the backend writes what the card now holds.
  s_plan_stale = true;
  logSDf("TagCreate: database entry #%s merged, %d difference(s)", s_plan.db.id, s_diff_n);
  relabel();
  refreshMeta();
  if (s_diff_n > 0) showTagDbDiffPopup(s_diffs, s_diff_n, onDiffAnswer);
}

static void runPlan() {
  s_plan_stale = false;
  s_plan_gen   = backendGeneration();
  if (!wifi_ok) { s_plan.state = TFS_FAILED; showPlan(); return; }
  backendPlanTagFilament(s_in, &s_plan);
  serverReachNote(s_plan.state == TFS_FAILED ? s_plan.http_code : 200, true);
  showPlan();
  // The plan may have brought an empty spool weight and the found filament's
  // full weight.
  relabel();
  refreshMeta();
  if (s_plan.state == TFS_CREATE_DB && s_plan.db_found && !s_in.db_id[0]) mergeDbEntry();
}

// What the create button can act on.
static bool planCanCreate(TagFilamentState state) {
  return state == TFS_FOUND || state == TFS_CREATE_DB ||
         state == TFS_CREATE_TAG || state == TFS_NOT_NEEDED;
}

// The request reached the server but its answer did not come back, so the
// server may have done it: a read timeout, a dropped link, a proxy that gave
// up waiting. A refused connection or a 502 never got that far.
static bool answerLost(int code) {
  return code == HTTPC_ERROR_READ_TIMEOUT || code == HTTPC_ERROR_CONNECTION_LOST ||
         code == HTTP_CODE_GATEWAY_TIMEOUT;
}

static void runCreate() {
  // Without Wi-Fi the create would sit in the HTTP stack until its connect
  // timeout; the plan's own path says so on the card instead.
  if (!wifi_ok) { runPlan(); return; }
  if (s_plan_stale || s_plan_gen != backendGeneration()) {
    logSD("TagCreate: plan asked again before the create");
    runPlan();
    if (!planCanCreate(s_plan.state)) return;   // showPlan() has said why
  }
  // The new spool starts with what lies on the pad; out of the load cell's
  // range that is no weight to file. The card stays open for another try
  // once the spool is off (services/load_cell.h).
  if (!loadCellMayWrite(scale_weight_g, "new spool")) return;
  TagCreateResult r;
  const SpoolStart start = startValues();
  logSDf("TagCreate: start %s gross=%.0f tare=%d (%s%s) label=%d%s -> initial=%d remaining=%.0f",
         spoolStartVerdictName(start.verdict), scale_weight_g, start.tare_g,
         tareSourceName(s_tare_from), spoolChoiceActive(s_choice) ? ", picked" : "",
         s_label_weight, s_label_assumed ? " (assumed)" : (s_label_typed_g > 0 ? " (typed)" : ""),
         start.initial_g, start.remaining_g);
  TagSpoolValues values = { start.initial_g, start.remaining_g, s_price };
  if (spoolChoiceActive(s_choice)) {
    values.chosen_tare_g     = s_choice.weight_g;
    values.chosen_catalog_id = s_choice.catalog_id;
  }
  const int code = serverReachNote(backendCreateFromTag(s_in, s_plan, values, &r), true);
  logSDf("TagCreate: HTTP %d, spool %d, filament %d, full %d g, price %.2f, link %s",
         code, r.spool_id, r.filament_id, start.initial_g, s_price, s_in.link_id);
  char buf[96];
  if ((code == 200 || code == 201) && r.spool_id > 0) {
    spoolCacheForget("spool created from a tag");
    char link_id[sizeof(s_in.link_id)];
    memcpy(link_id, s_in.link_id, sizeof(link_id));
    const bool with_filament = r.filament_id > 0;
    const bool price_lost = r.price_lost;
    closeTagCreatePopup();
    // The spool exists either way; a tag that could not be bound has said so
    // on the status line, and that must stay readable.
    if (!finishCopyFlow(r.spool_id, link_id)) {
      if (price_lost) newSpoolDonePriceLost();   // without a tag the card says it
      return;
    }
    if (price_lost) statusMessageShow(T(STR_TAGNEW_PRICE_LOST), UI_COL_WARN);
    else statusMessageShow(T(with_filament ? STR_TAGNEW_OK_BOTH : STR_NEWTAG_OK), UI_COL_GOOD);
    return;
  }
  // The spool may exist without the tag's link. Another try would make a
  // second one, so the card stops here and the inventory has the answer.
  if (r.spool_sent && answerLost(code)) {
    showStatus(T(STR_TAGNEW_SPOOL_UNSURE), UI_COL_BAD_TEXT, false);
    return;
  }
  // A filament that was created stays; the next try uses it.
  if (r.filament_id > 0) {
    s_plan.state = TFS_FOUND;
    s_plan.filament_id = r.filament_id;
    snprintf(buf, sizeof(buf), T(STR_TAGNEW_FILAMENT_ONLY), r.filament_id, code);
  } else {
    s_plan_stale = true;
    snprintf(buf, sizeof(buf), T(STR_TAGNEW_CREATE_FAIL), code);
  }
  showStatus(buf, UI_COL_BAD_TEXT, true);
}

void tagCreatePopupTick() {
  pricePadTick();
  tagDbDiffPopupTick();
  if (s_close_pending) {
    s_close_pending = false;
    closeTagCreatePopup();
    return;
  }
  if (!s_scr || s_job == TCP_IDLE) return;
  const TcpJob job = s_job;
  s_job = TCP_IDLE;
  // The card as it stands now, before the loop waits on the server.
  lv_refr_now(NULL);
  if (job == TCP_PLAN) runPlan();
  else                 runCreate();
}
