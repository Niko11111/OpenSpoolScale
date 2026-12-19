#include "ams_view.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <string.h>

#include "app_config.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "services/ams_job.h"
#include "hardware/display_power.h"
#include "hardware/psram_new.h"
#include "hardware/sd_logger.h"
#include "services/ams_refresh.h"
#include "services/ams_weights.h"
#include "services/backend_api.h"
#include "services/http_progress.h"
#include "services/server_reach.h"
#include "services/prefs_store.h"
#include "ui/ams_detail_popup.h"
#include "ui/ams_job_row.h"
#include "ui/ams_mark.h"
#include "ui/loading_overlay.h"
#include "ui/navigation.h"
#include "ui/theme.h"
#include "ui/ams_rack.h"
#include "ui/icons.h"
#include "ui/ui_common.h"

// Last, and after everything that pulls in ArduinoJson: its template
// parameter T collides with the T() macro this header defines.
#include "lang.h"

// ---- geometry ------------------------------------------------
// Everything is derived from the 480x320 panel and the four bays of an AMS,
// so a change to one number keeps the grid intact.
#define AMSV_MARGIN       8
// The scrollbar is drawn inside the body, so anything aligned to its right
// edge has to stay clear of it or the last glyph disappears under the bar.
#define AMSV_MARGIN_R     16
#define AMSV_TILE_GAP     6
#define AMSV_TILE_W       ((480 - AMSV_MARGIN - AMSV_MARGIN_R - 3 * AMSV_TILE_GAP) / 4)
#define AMSV_TILE_H       58
// Room kept free left and right of a tile's text, inside its border.
#define AMSV_TILE_TEXT_PAD 4
// Room a corner badge takes from the tile's text: the badge with its inset.
#define AMSV_MARK_RESERVE 22
// The bay in use: its frame, and the half-transparent ring around it.
#define AMSV_MARK_BORDER  3
#define AMSV_MARK_GLOW    2
// The filament stroke below the bay being printed from: its width, where it
// starts (clear of the frame and its ring), and the room a unit gains below
// its bays so the stroke is long enough to read.
#define AMSV_FEED_W       3
#define AMSV_FEED_CLEAR   (AMSV_MARK_GLOW + 1)
#define AMSV_FEED_EXTRA   8
#define AMSV_FEED_FILLET  4   // radius where the frame turns into the stroke
#define AMSV_UNIT_HDR_H   17
// The flame in front of a drying unit's header line, and its distance to it.
#define AMSV_FLAME_PX     16
#define AMSV_FLAME_GAP    4
// Below the last row of a unit, before the next header.
#define AMSV_UNIT_FOOT    9
// The width a regular AMS gets: four tiles across.
#define AMSV_COLS_REGULAR 4
// An external holder with more bays than this (an H3C has nine, one per
// hotend) shows only the bays that hold something.
#define AMSV_EXT_ALL_MAX  2
// Room between a unit's header and a frame around its bays, the chamber of
// an AMS 3H (ams_rack.h) or a whole unit that dries: the frame starts 3 px
// above the tiles, and without this it ran into the 16 px header line.
#define AMSV_FRAME_HDR_EXTRA 4
#define AMSV_BODY_TOP     40
#define AMSV_HEADLINE_H   24
// The status row: the printer's name, as a chip when there is more than one
// printer to step through, and what the printer is doing beside it. The row
// has the whole width since the reload chip moved up into the header - it
// used to share this row, which squeezed the printer into 12 px of text that
// was hard to read and, with two printers, did not look like the switch it is.
#define AMSV_STATUS_ROW_H 36
#define AMSV_CHIP_H       28
#define AMSV_CHIP_PAD_X   12
// The label inside the chip gets this much more than its text, so the
// simulator's check does not count a chip sized to its text as tight.
#define AMSV_CHIP_TXT_SLACK 10
#define AMSV_CHIP_GAP     10
// Room the status keeps beside the widest printer chip, so a long name cuts
// with dots inside the chip rather than pushing the status off the row.
#define AMSV_STATUS_MIN_W 120
#define AMSV_RELOAD_W     88
// The header's buttons are 44 px tall and 2 px down (addBackButton and
// addCloseButton in ui_common.cpp), so their middle is at 24; the reload chip
// sits on that line, centred between the title and the close button.
#define AMSV_HDR_MID      24
#define AMSV_HDR_BTN_W    44
#define AMSV_HDR_BTN_IN   4
// Finger room around the printer chip beyond its 28 px. Four, not more:
// the chip sits under the back button's corner, and a wider halo would take
// that button's lowest taps.
#define AMSV_STATUS_EXT_CLICK 4
// Air between the printer chip and the back button above it. The row and
// the grid move down by this much, but only with two or more printers -
// only then is there a chip, and a single printer page should not lose
// height to a control it does not have.
#define AMSV_CHIP_AIR     8
// What the row offers a line of text: from the left margin to the scrollbar's
// margin on the right.
#define AMSV_STATUS_W     (480 - AMSV_MARGIN - AMSV_MARGIN_R)
// A quiet refresh gives up sooner than a fetch by hand (8 s): it holds the
// loop, and nobody is waiting for it.
#define AMSV_REFRESH_TIMEOUT_MS 4000
// Quiet failures in a row before the status line admits the page is old:
// one lost answer is a blip, two is a minute without news of a running job.
#define AMSV_REFRESH_FAILS_SHOWN 2
// How the page is pumped before a blocking fetch, so the loading line is
// drawn and a tap on back is seen: passes and the pause between them.
#define AMSV_PUMP_PASSES  5
#define AMSV_PUMP_MS      5
// The PICK headline: the spool name and the question around it. Sized to
// what amsPickShow() builds, so nothing is cut on the way in.
#define AMSV_HEADLINE_MAX 80
// The footer of a PICK or WINDOW page: one strip for the buttons, kept low
// so it costs less than a row of bays, with the hit area widened instead.
#define AMSV_FOOT_H       40
#define AMSV_FOOT_BTN_W   150
#define AMSV_FOOT_BTN_H   30
#define AMSV_FOOT_BTN_EXT 6
#define AMSV_FOOT_GAP     12

// Palette, from the one table in theme.h. The local names stay so the
// drawing code below reads as before; what they mean is decided there.
#define AMSV_COL_BG       UI_COL_SURFACE
#define AMSV_COL_LINE     UI_COL_ROW_PRESSED
#define AMSV_COL_ACCENT   UI_COL_ACCENT
#define AMSV_COL_MUTED    UI_COL_CAPTION
// A running cycle: amber, because the unit is warm. Green read as a state
// that is fine rather than as something happening.
#define AMSV_COL_WARM     UI_COL_WARN
#define AMSV_COL_EMPTY    UI_COL_EMPTY

// Above this a filament colour is bright enough to need dark text on it.
// Weighted the way the eye sees the channels, not a plain average: pure
// green would otherwise take white text and become unreadable.
#define AMSV_LUMA_SWITCH  140

static lv_obj_t*    s_scr       = nullptr;
static lv_obj_t*    s_body      = nullptr;   // scrolling container
static lv_obj_t*    s_status    = nullptr;   // the line shown while loading
// The printer's name as a chip, built once and shown only with two or more
// printers; the status label moves right to make room for it.
static lv_obj_t*    s_printer_btn = nullptr;
static lv_obj_t*    s_printer_lbl = nullptr;
// Where the status row and the body were built, so applyRowDrop() can move
// them by AMSV_CHIP_AIR once the printers are known and there are two.
static int          s_row_top  = 0;
static int          s_body_top = 0;
static int          s_body_h   = 0;
static AmsViewMode  s_mode      = AMS_VIEW_BROWSE;
static AmsPickCb    s_cb        = nullptr;
static char         s_headline[AMSV_HEADLINE_MAX] = "";
// The printer's answer the page is drawn from. In PSRAM, taken when the page
// is first built and kept (psram_new.h): 3.7 kB that BSS held for good.
// buildScreen() sets s_scr only once this exists, so code that has checked
// s_scr or s_body may use it without a check of its own.
static AmsSlotState* s_state = nullptr;
// Width of the tiles of the unit being laid out: four across on a regular
// AMS, five narrower ones on an AMS 3H.
static int          s_tile_w = AMSV_TILE_W;
// The bay the printer is printing from, noted while its unit is laid out:
// a short accent stroke then runs down from it, like the filament on its way
// to the hotend. Drawn by the unit rather than the tile, because whether
// there is room below a tile is only known once the whole unit stands.
struct AmsFeedMark { bool set; int x; int top; };
static AmsFeedMark  s_feed;
static bool         s_printing = false;

// The right hand label of each unit header, by unit index, so a refresh that
// changed only the climate rewrites the text instead of the whole grid.
// Null where a unit had nothing to say; freed with the body.
static lv_obj_t*    s_unit_right[AMS_UNITS_TOTAL];

// The quiet refresh (quietRefreshTick()): the last fetch, by hand or quiet,
// failures in a row for the backoff, and the fresh answer, in PSRAM and kept
// like s_state, so the shown one stays intact until the two are compared.
static unsigned long s_fetched_ms    = 0;
// The grid ran out of pool and says so in the status row (layoutGrid()); a
// refresh that redraws only the status row must not paper over that.
static bool          s_grid_cut      = false;
static uint8_t       s_refresh_fails = 0;
static AmsSlotState* s_fresh         = nullptr;

static bool s_build_pending = false;
static bool s_fetch_pending = false;
// Weights came in while the detail card stood over the grid. Drawn as soon
// as the card is gone; without this they would wait for the next fetch.
static bool s_weights_redraw = false;
// A weights start was refused only because the task of the printer before was
// still busy. Made up by the loop once the task is idle (startWeights()).
static bool s_weights_owed = false;
static bool s_close_pending = false;
// The printers, fetched once and kept: their names are what the status line
// shows, and asking again on every redraw would double the cost of a reload.
static AmsPrinterList s_printers;
static uint8_t s_printer_idx = 0;
static bool s_pick_pending  = false;
static int  s_pick_ams      = -1;
static int  s_pick_tray     = -1;
static int  s_printer_id    = 0;
// A bay was tapped for its detail card. Carried like every other answer:
// parked here, acted on from the loop, because the fetch behind it blocks.
static bool s_detail_pending = false;
static int  s_detail_ams     = -1;
static int  s_detail_tray    = -1;
// PICK only. While it is on, a tap opens the card instead of answering the
// question, so the bays can be read before one of them is chosen.
static bool s_info_mode      = false;
static lv_obj_t* s_info_btn  = nullptr;
static lv_obj_t* s_headline_lbl = nullptr;
// PICK only: the footer's Cancel drains over PICK_COUNTDOWN_MS and the page
// closes as if it was pressed. The clock restarts on every tap on the page
// and stands still while a detail card is open, so it only runs out on a
// question nobody is looking at. Measured like the AMS question's, minus the
// time a blocking fetch held the loop.
static lv_obj_t*     s_cancel_fill   = nullptr;
static lv_coord_t    s_cancel_fill_w = -1;
static unsigned long s_pick_start_ms = 0;
static uint32_t      s_pick_stall    = 0;
// Where the page goes back to. Opened from the scale menu it returns there;
// from the header chip, the zone-4 button or the picker it lands on the main
// screen, which is where those were pressed.
static bool s_return_to_scale_menu = false;

// Packs a bay into user_data. A pointer sized integer holds both, and the
// pair is what the callback needs - an index into the grid would be wrong
// the moment a refresh reorders it.
#define AMSV_KEY(ams, tray)   ((void*)(intptr_t)(((ams) << 8) | (tray)))
#define AMSV_KEY_AMS(k)       ((int)(((intptr_t)(k) >> 8) & 0xFF))
#define AMSV_KEY_TRAY(k)      ((int)((intptr_t)(k) & 0xFF))

// The chosen printer survives a restart. Not through the settings registry:
// that stores bool and uint8_t, and a database id can exceed 255.
#define AMSV_NVS_PRINTER  "ams_printer"

void requestAmsView(AmsViewMode mode, AmsPickCb cb, const char* headline) {
  s_mode = mode;
  s_cb   = cb;
  s_headline[0] = '\0';
  if (headline) snprintf(s_headline, sizeof(s_headline), "%s", headline);
  // Re-read on every opening. One request more per visit, and in exchange a
  // backend switch, a renamed printer or a removed one can never leave a
  // stale name on the line - this screen is opened rarely enough that the
  // trade is not close.
  s_printers.count = 0;
  // A fresh question. An answer parked by an earlier page must not be handed
  // to this one's callback.
  s_pick_pending = false;
  s_pick_ams     = -1;
  s_pick_tray    = -1;
  // And a fresh switch. Only the close through showMainScreen() reaches
  // destroyAmsView(); coming back from the scale menu does not, so without
  // this an info mode left on once would still be on the next time a
  // question was asked - and the tap that was meant to choose a bay would
  // open a card instead.
  s_info_mode      = false;
  s_detail_pending = false;
  s_detail_ams     = -1;
  s_detail_tray    = -1;
  s_return_to_scale_menu = false;
  s_build_pending = true;
}

void requestAmsViewFromScaleMenu() {
  requestAmsView(AMS_VIEW_BROWSE);
  s_return_to_scale_menu = true;
}

bool isAmsViewOpen() { return s_scr != nullptr; }

int  amsViewPrinterId() { return s_printer_id; }
const char* amsViewPrinterName() { return s_state && s_state->valid ? s_state->printer : ""; }

// One place that lets go of the page. The fetch pumps LVGL, so the pointers
// have to be cleared together with the screen: a stale s_body outliving its
// parent is the kind of leftover that writes into freed memory later.
static void closeAmsView() {
  // The card sits on lv_scr_act(), not inside the page, so freeing the page
  // would leave it standing over whatever comes next.
  closeAmsDetailPopup();
  s_weights_owed = false;   // nothing left to draw the grams on
  releaseScreen(&s_scr);
  s_body     = nullptr;
  s_status   = nullptr;
  s_info_btn = nullptr;
  s_headline_lbl = nullptr;
  s_printer_btn  = nullptr;
  s_printer_lbl  = nullptr;
  s_cancel_fill  = nullptr;
  s_cancel_fill_w = -1;
  amsJobRowForget();
  memset(s_unit_right, 0, sizeof(s_unit_right));
}

void hideAmsViewOverlays() {
  closeAmsDetailPopup();
  if (s_scr) lv_obj_add_flag(s_scr, LV_OBJ_FLAG_HIDDEN);
}

// Hands the callback "no answer" when a PICK page goes away without a tap,
// so the note behind the question is dropped rather than asked again on the
// next removal. Not while an answer is already parked: that one is the
// answer, and it runs one pass later.
static bool modeAsks() {
  return s_mode == AMS_VIEW_PICK || s_mode == AMS_VIEW_WINDOW;
}

static void signalDismissIfUnanswered() {
  if (!modeAsks() || !s_cb || s_pick_pending) return;
  s_pick_ams     = -1;
  s_pick_tray    = -1;
  s_pick_pending = true;
}

void destroyAmsView() {
  if (s_scr) signalDismissIfUnanswered();
  closeAmsView();
  s_build_pending = false;
  s_fetch_pending = false;
  s_close_pending = false;
  s_return_to_scale_menu = false;
  // Unlike s_pick_pending below, this one goes: it opens a card over a page
  // that is being torn down, and there is nothing left to open it against.
  s_detail_pending = false;
  s_info_mode = false;
  // s_pick_pending stays. Every pick closes the page first, and that close
  // goes through showMainScreen() and lands here - clearing the flag would
  // swallow the user's answer one pass before it runs, which is exactly what
  // beta.28 did: no bay was ever assigned.
}

// The row as one line of text: the printer chip hidden, the label from the
// margin across the width. What every message wants - loading, an error, a
// note - and what a single printer setup shows all the time. The chip comes
// back with the next drawn state.
// Keyed on the printer count rather than on the chip's visibility, so a
// reload - which lays the row plain while it loads - does not bounce the
// grid up and down by eight pixels every time.
static int rowDrop() { return (s_printers.count > 1) ? AMSV_CHIP_AIR : 0; }

// The job row sits under the status row, overlapping its lower air, and
// pushes the grid down by its own height while a job runs (ams_job_row.h).
#define AMSV_JOB_ROW_OVERLAP 4

static AmsJobRowArea jobRowArea() {
  return { AMSV_MARGIN, 480 - AMSV_MARGIN_R,
           s_row_top + AMSV_STATUS_ROW_H + rowDrop() - AMSV_JOB_ROW_OVERLAP };
}

static void applyRowDrop() {
  const int drop   = rowDrop();
  const int below  = drop + amsJobRowHeight();
  const int chip_y = s_row_top + (AMSV_STATUS_ROW_H - AMSV_CHIP_H) / 2 + drop;
  const lv_coord_t lh = lv_font_get_line_height(UI_FONT_BODY);
  if (s_printer_btn) lv_obj_set_y(s_printer_btn, chip_y);
  if (s_status)      lv_obj_set_y(s_status, chip_y + (AMSV_CHIP_H - lh) / 2);
  amsJobRowPlace(jobRowArea());
  if (s_body) {
    lv_obj_set_y(s_body, s_body_top + below);
    lv_obj_set_height(s_body, s_body_h - below);
  }
}

static void statusRowPlain() {
  applyRowDrop();
  if (s_printer_btn) lv_obj_add_flag(s_printer_btn, LV_OBJ_FLAG_HIDDEN);
  if (s_status) {
    lv_obj_set_x(s_status, AMSV_MARGIN);
    lv_obj_set_width(s_status, AMSV_STATUS_W);
  }
}

// A message in the status row. The job row goes with it, except while a
// reload is loading: the grid would jump up and back down for the moment the
// fetch takes.
static void setStatus(const char* text, bool keep_job = false) {
  if (!s_status) return;
  if (!keep_job) amsJobRowHide();
  statusRowPlain();
  char buf[128];
  strncpy(buf, text ? text : "", sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';
  lv_label_set_text(s_status, buf);
  lv_obj_clear_flag(s_status, LV_OBJ_FLAG_HIDDEN);
}

static void setStatusFmt(int str_id, int value) {
  if (!s_status) return;
  amsJobRowHide();
  statusRowPlain();
  char fmt[48], buf[64];
  copyT(fmt, sizeof(fmt), str_id);
  snprintf(buf, sizeof(buf), fmt, value);
  lv_label_set_text(s_status, buf);
  lv_obj_clear_flag(s_status, LV_OBJ_FLAG_HIDDEN);
}

// The bay behind a packed key, or nullptr. Looked up by the pair rather than
// by a grid index for the same reason the callback carries the pair: a
// refresh can reorder the grid between the tap and the answer.
static const AmsSlotTray* findTray(int ams_id, int tray_id,
                                   const AmsSlotUnit** out_unit) {
  if (!s_state) return nullptr;
  for (uint8_t u = 0; u < s_state->unit_count; u++) {
    const AmsSlotUnit& unit = s_state->unit[u];
    if (unit.ams_id != (uint8_t)ams_id) continue;
    for (uint8_t t = 0; t < unit.tray_count; t++) {
      if (unit.tray[t].tray_id != (uint8_t)tray_id) continue;
      if (out_unit) *out_unit = &unit;
      return &unit.tray[t];
    }
  }
  return nullptr;
}

static bool trayExists(int ams_id, int tray_id) {
  const AmsSlotTray* t = findTray(ams_id, tray_id, nullptr);
  return t && t->exists;
}

static bool unitIsExt(int ams_id) {
  if (!s_state) return false;
  for (uint8_t u = 0; u < s_state->unit_count; u++) {
    if (s_state->unit[u].ams_id == (uint8_t)ams_id) return s_state->unit[u].is_ext;
  }
  return false;
}

// Whether a tap means "show me this spool" rather than "put it here".
// Everywhere except a question, and inside a question while the info switch
// is on. The future FilaMan picker will be AMS_VIEW_PICK as well, so it
// inherits this without a line of its own.
static bool modeShowsDetail() {
  return s_mode != AMS_VIEW_PICK || s_info_mode;
}

static void tileClicked(lv_event_t* e) {
  lv_obj_t* tile = lv_event_get_target(e);
  void* key = lv_obj_get_user_data(tile);
  const int ams  = AMSV_KEY_AMS(key);
  const int tray = AMSV_KEY_TRAY(key);

  if (modeShowsDetail()) {
    // Only a bay with something in it has anything to tell. An empty one is
    // not clickable outside PICK at all, and inside PICK the info switch
    // makes it inert rather than answering the question by accident.
    if (!trayExists(ams, tray)) return;
    s_detail_ams     = ams;
    s_detail_tray    = tray;
    s_detail_pending = true;
    // No close: the card lies over the page, and there is nothing to come
    // back to because it answers nothing.
    return;
  }

  if (!s_cb) return;
  // The external holder is not a bay a spool can be pinned to - the server
  // refuses it. It used to be built unclickable, which left a tap on it
  // silent; now it says why.
  if (unitIsExt(ams)) {
    setStatus(T(STR_AMSV_EXT_NO_PICK));
    return;
  }
  // Nothing but remembering. The callback sends the assignment, and an HTTP
  // request out of an LVGL callback is what this firmware never does: the
  // page it would run from is still on screen and would freeze mid tap.
  s_pick_ams   = ams;
  s_pick_tray  = tray;
  s_pick_pending  = true;
  s_close_pending = true;
}

// Shared tile styles, as db_pick_screen.cpp keeps them: a local style
// property is stored per object, so 20 tiles of an H3C setup held the same
// radius, padding, frame and font 20 times over. What differs per tile - the
// filament colour - stays local.
enum AmsvText { AMSV_TEXT_MUTED, AMSV_TEXT_ON_BRIGHT, AMSV_TEXT_ON_DARK, AMSV_TEXT_KINDS };
static lv_style_t s_st_tile, s_st_tile_active;
static lv_style_t s_st_text[AMSV_TEXT_KINDS];
static bool       s_tile_styles_ready = false;

// Once, after boot: the palette is chosen at boot and fixed until a restart.
static void initTileStyles() {
  if (s_tile_styles_ready) return;
  lv_style_init(&s_st_tile);
  lv_style_set_radius(&s_st_tile, UI_RADIUS_INPUT);
  lv_style_set_pad_all(&s_st_tile, 0);
  lv_style_set_shadow_width(&s_st_tile, 0);
  lv_style_set_border_width(&s_st_tile, 1);
  lv_style_set_border_color(&s_st_tile, lv_color_hex(AMSV_COL_LINE));
  // Added after s_st_tile, so it wins where both say something.
  lv_style_init(&s_st_tile_active);
  lv_style_set_border_width(&s_st_tile_active, AMSV_MARK_BORDER);
  lv_style_set_border_color(&s_st_tile_active, lv_color_hex(AMSV_COL_ACCENT));
  lv_style_set_outline_width(&s_st_tile_active, AMSV_MARK_GLOW);
  lv_style_set_outline_pad(&s_st_tile_active, 1);
  lv_style_set_outline_color(&s_st_tile_active, lv_color_hex(AMSV_COL_ACCENT));
  lv_style_set_outline_opa(&s_st_tile_active, LV_OPA_50);
  static const uint32_t text_col[AMSV_TEXT_KINDS] = {
    AMSV_COL_MUTED, UI_COL_ON_BRIGHT_FILL, UI_COL_ON_DARK_FILL
  };
  for (int i = 0; i < AMSV_TEXT_KINDS; i++) {
    lv_style_init(&s_st_text[i]);
    lv_style_set_text_color(&s_st_text[i], lv_color_hex(text_col[i]));
    lv_style_set_text_font(&s_st_text[i], &lv_font_montserrat_ext_12);
    lv_style_set_text_align(&s_st_text[i], LV_TEXT_ALIGN_CENTER);
  }
  s_tile_styles_ready = true;
}

// The bay the printer feeds from gets the heavy accent frame; on a
// dual-nozzle printer each bay a hotend holds also carries the hotend's
// letter, filled for the one in use. A single-nozzle printer and the H3C have
// nothing to tell apart beyond the frame, so they get no badge.
// Returns the width the text has to leave free for the badge, 0 without.
static int markBay(lv_obj_t* tile, const AmsSlotTray& tray) {
  const bool active = tray.active;
  if (active) lv_obj_add_style(tile, &s_st_tile_active, 0);
  if (tray.hotend == AMS_HOTEND_NONE) return 0;
  if (!amsMarkBadge(tile, tray.hotend, active)) return 0;
  return AMSV_MARK_RESERVE;
}

// One bay. Two objects: the tile carries the filament colour itself, and a
// single label carries material and fill level on two lines. Four objects a
// tile would be 21 kB of pool for a full AMS setup, which is more than the
// largest free block after a few minutes of navigating.
static lv_obj_t* buildTile(lv_obj_t* parent, const AmsSlotUnit& unit,
                           const AmsSlotTray& tray, int x, int y) {
  // No room check here: the printer's units bound the tiles, and once LVGL has
  // filled the internal heap to its reserve a check cut a four-unit setup
  // after 8 or 9 tiles at random (06.12.2026, issue #114). Past the reserve
  // the last tiles come from PSRAM; a tile is null only when PSRAM is out too.
  initTileStyles();

  lv_obj_t* tile = lv_obj_create(parent);
  if (!tile) return nullptr;
  lv_obj_set_size(tile, s_tile_w, AMSV_TILE_H);
  lv_obj_set_pos(tile, x, y);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_style(tile, &s_st_tile, 0);

  // A see-through filament fades from its hue into the ground, like every
  // other swatch, so a clear spool reads as glass instead of an empty bay.
  const bool filled = tray.exists && tray.color.valid;
  if (filled) swatchPaint(tile, tray.color);
  else        lv_obj_set_style_bg_color(tile, lv_color_hex(AMSV_COL_EMPTY), 0);

  const int reserve = markBay(tile, tray);
  if (tray.active && s_printing) s_feed = { true, x + s_tile_w / 2, y + AMSV_TILE_H };

  AmsvText text = AMSV_TEXT_MUTED;
  if (filled) {
    // Judged where the text sits, the middle of the tile, which on a fade is
    // darker than the hue at the top.
    const uint32_t mid = swatchCenterRgb(tray.color);
    const uint32_t r = (mid >> 16) & 0xFF;
    const uint32_t g = (mid >> 8) & 0xFF;
    const uint32_t b = mid & 0xFF;
    const uint32_t luma = (299 * r + 587 * g + 114 * b) / 1000;
    text = (luma > AMSV_LUMA_SWITCH) ? AMSV_TEXT_ON_BRIGHT : AMSV_TEXT_ON_DARK;
  }

  // A filled bay is always three lines, in the same order, with a dash where
  // a value is missing. Built the other way round - a line only when there is
  // something to put on it - the same bay read as two lines on one tile and
  // three on the next, and because the label is centred the text sat at a
  // different height in each. Nothing was wrong with any single tile; the row
  // of them looked broken.
  char line[72];
  if (!tray.exists) {
    // An empty bay stays one line. There is nothing to line up with, and the
    // difference between "nothing in here" and "something with no data"
    // should stay visible at a glance.
    copyT(line, sizeof(line), STR_AMSV_EMPTY);
  } else {
    // Room for the dots uiFitLine() may add.
    char name[AMS_NAME_MAX + 3];
    strncpy(name, tray.name[0] ? tray.name : T(STR_AMSV_EMPTY), sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';

    // color_name arrives cleaned - the parser drops a hex code and strips an
    // article number before it stores anything, because the field is too
    // short to hold "Charcoal (11101)" and clean it afterwards.

    // Grams say more than a percentage when both are known, and the
    // percentage is all there is on a spool the server never weighed.
    char amount[24] = "";
    if (tray.remain_g > 0) {
      snprintf(amount, sizeof(amount), "%d g", (int)tray.remain_g);
    } else if (tray.remain >= 0) {
      snprintf(amount, sizeof(amount), "%d%%", (int)tray.remain);
    }

    // The bay that stands in for this one, appended to the amount rather than
    // given a line of its own: it is a footnote, and a fourth row of text on a
    // tile this size costs more than it tells.
    if (tray.backup_of[0]) {
      char b[16];
      snprintf(b, sizeof(b), "%s%s", amount[0] ? " - " : "", tray.backup_of);
      strncat(amount, b, sizeof(amount) - strlen(amount) - 1);
    }

    // Each line cut to the tile with "..." on its own: one label holds all
    // three, and centred text that overflows lost both of its ends.
    char color[sizeof(tray.color_name) + 3];
    snprintf(color, sizeof(color), "%s", tray.color_name[0] ? tray.color_name : "-");
    if (!amount[0]) snprintf(amount, sizeof(amount), "-");
    const lv_coord_t text_w = s_tile_w - 2 * AMSV_TILE_TEXT_PAD - reserve;
    uiFitLine(name,   sizeof(name),   &lv_font_montserrat_ext_12, text_w);
    uiFitLine(color,  sizeof(color),  &lv_font_montserrat_ext_12, text_w);
    uiFitLine(amount, sizeof(amount), &lv_font_montserrat_ext_12, text_w);
    snprintf(line, sizeof(line), "%s\n%s\n%s", name, color, amount);
  }

  lv_obj_t* lbl = lv_label_create(tile);
  if (!lbl) return tile;
  lv_label_set_text(lbl, line);
  lv_obj_add_style(lbl, &s_st_text[text], 0);
  // Centred in what the badge leaves, so a long name clears it.
  lv_obj_align(lbl, LV_ALIGN_CENTER, -reserve / 2, 0);

  lv_obj_set_user_data(tile, AMSV_KEY(unit.ams_id, tray.tray_id));
  // In a question every bay answers, including the external holder, which
  // tileClicked() then turns down with a reason - the tap used to land in
  // silence. Elsewhere only a filled bay is worth a tap, because all it can
  // do is show what is in it.
  const bool pickable = (s_mode == AMS_VIEW_PICK) || tray.exists;
  if (pickable) {
    lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tile, tileClicked, LV_EVENT_CLICKED, nullptr);
  } else {
    lv_obj_clear_flag(tile, LV_OBJ_FLAG_CLICKABLE);
  }
  return tile;
}

// The right hand side of a unit's header: how the unit feels, and while a
// cycle runs what it is doing as well. Drying leads and the climate follows
// it rather than being replaced - a heated unit is exactly when its own
// temperature is worth reading. Returns whether a cycle runs here, which
// colours the line. Its own function so the quiet refresh can rewrite the
// line in place (updateUnitHeaders()).
static bool unitHeaderRight(const AmsSlotUnit& unit, char* line, size_t n) {
  char right[40] = "";
  if (unit.humidity != AMS_HUMIDITY_NA) {
    char fmt[16];
    copyT(fmt, sizeof(fmt), unit.humidity_is_level ? STR_AMSV_HUM_LEVEL : STR_AMSV_HUM_PCT);
    snprintf(right, sizeof(right), fmt, (int)unit.humidity);
  }
  if (unit.temp_c10 != AMS_TEMP_NA) {
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%s%d.%d °C", right[0] ? "   " : "",
             unit.temp_c10 / 10, abs(unit.temp_c10 % 10));
    strncat(right, tmp, sizeof(right) - strlen(right) - 1);
  }

  // An AMS 3H dries in its chamber only, and says so inside the chamber's
  // frame (ams_rack.cpp); up here it would read as the whole unit drying.
  const bool dry_here = unit.drying && !unit.dryer_mask;
  if (!dry_here) {
    snprintf(line, n, "%s", right);
    return false;
  }
  // Only the figures the printer really reported. An AMS HT sends the
  // minutes left and no target temperature at all, and printing it anyway
  // put the sentinel on the screen as "Trocknet -1 °C, 674 min".
  char dfmt[40], dbuf[48];
  const bool with_time = (unit.dry_minutes > 0);
  const bool with_temp = (unit.dry_target_c > 0);
  if (with_temp && with_time) {
    copyT(dfmt, sizeof(dfmt), STR_AMSV_DRYING_TIME);
    snprintf(dbuf, sizeof(dbuf), dfmt, (int)unit.dry_target_c,
             unit.dry_minutes / 60, unit.dry_minutes % 60);
  } else if (with_temp) {
    copyT(dfmt, sizeof(dfmt), STR_AMSV_DRYING_TEMP);
    snprintf(dbuf, sizeof(dbuf), dfmt, (int)unit.dry_target_c);
  } else if (with_time) {
    // Hours and minutes, as the AMS 3H's chamber shows them: "9:29 h" reads
    // at a glance where "569 min" has to be worked out.
    copyT(dfmt, sizeof(dfmt), STR_AMSV_DRYING_MIN);
    snprintf(dbuf, sizeof(dbuf), dfmt, unit.dry_minutes / 60, unit.dry_minutes % 60);
  } else {
    copyT(dbuf, sizeof(dbuf), STR_AMSV_DRYING);
  }
  snprintf(line, n, "%s%s%s", dbuf, right[0] ? "   " : "", right);
  return true;
}

// The flame of the AMS 3H's chamber, in front of a drying unit's line. A
// child of the label, drawn outside it, so it follows the text when a quiet
// refresh rewrites the line. A unit starting or ending a cycle rebuilds the
// grid (amsUnitGridSame()), so a line never has to gain or lose it.
static void addHeaderFlame(lv_obj_t* label) {
  lv_obj_add_flag(label, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
  lv_obj_t* img = lv_img_create(label);
  if (!img) return;
  lv_img_set_src(img, &ICON_FLAME);
  lv_obj_set_style_img_recolor(img, lv_color_hex(AMSV_COL_WARM), 0);
  lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
  const int line_h = lv_font_get_line_height(&lv_font_montserrat_ext_12);
  lv_obj_set_pos(img, -(AMSV_FLAME_PX + AMSV_FLAME_GAP), (line_h - AMSV_FLAME_PX) / 2);
}

// A new text for a header line that may carry the flame. The line is right
// aligned, so a narrower text ("9:59 h" after "10:00 h") moves it and the
// flame with it, but LVGL redraws only the label's own area on a move: the
// flame, outside it, would stay where it was and appear a second time where
// it went. Both places are redrawn here.
static void setHeaderText(lv_obj_t* label, const char* text) {
  lv_obj_t* flame = lv_obj_get_child(label, 0);
  if (flame) lv_obj_invalidate(flame);
  lv_label_set_text(label, text);
  if (!flame) return;
  lv_obj_update_layout(label);
  lv_obj_invalidate(flame);
}

// The line above a unit's bays: what it is called on the left, how it feels
// on the right. Returns the right hand label, nullptr when there was nothing
// to put on it.
static lv_obj_t* buildUnitHeader(lv_obj_t* parent, const AmsSlotUnit& unit,
                                 int index, int y) {
  char title[32];
  if (unit.label[0]) {
    strncpy(title, unit.label, sizeof(title) - 1);
    title[sizeof(title) - 1] = '\0';
  } else if (unit.is_ext) {
    copyT(title, sizeof(title), STR_AMSV_UNIT_EXT);
  } else if (unit.model == AMS_MODEL_AMS_3H) {
    copyT(title, sizeof(title), STR_AMSV_UNIT_3H);
  } else {
    char fmt[24];
    copyT(fmt, sizeof(fmt), unit.is_ht ? STR_AMSV_UNIT_HT : STR_AMSV_UNIT);
    // An AMS HT numbers itself from 128 up, a regular AMS from 0.
    const int shown = unit.is_ht ? (unit.ams_id - 127) : (unit.ams_id + 1);
    snprintf(title, sizeof(title), fmt, shown > 0 ? shown : index + 1);
  }

  lv_obj_t* l = lv_label_create(parent);
  if (!l) return nullptr;
  lv_label_set_text(l, title);
  lv_obj_set_style_text_color(l, lv_color_hex(AMSV_COL_MUTED), 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_ext_12, 0);
  lv_obj_set_pos(l, AMSV_MARGIN, y);

  char line[96];
  const bool dry_here = unitHeaderRight(unit, line, sizeof(line));
  if (!line[0]) return nullptr;

  lv_obj_t* r = lv_label_create(parent);
  if (!r) return nullptr;
  lv_label_set_text(r, line);
  lv_obj_set_style_text_color(r,
    lv_color_hex(dry_here ? AMSV_COL_WARM : AMSV_COL_MUTED), 0);
  lv_obj_set_style_text_font(r, &lv_font_montserrat_ext_12, 0);
  lv_obj_align(r, LV_ALIGN_TOP_RIGHT, -AMSV_MARGIN_R, y);
  if (dry_here) addHeaderFlame(r);
  return r;
}

static bool bayShown(const AmsSlotUnit& unit, const AmsSlotTray& tray) {
  if (!unit.is_ext || unit.tray_count <= AMSV_EXT_ALL_MAX) return true;
  return tray.exists || tray.spool_id > 0;
}

// An AMS 2 Pro or an AMS HT dries all its bays at once. An AMS 3H dries its
// chamber only and frames that itself (ams_rack.cpp), and an external holder
// has no dryer.
static bool unitDriesWhole(const AmsSlotUnit& unit) {
  return unit.drying && !unit.dryer_mask && !unit.is_ext;
}

// The amber frame around every bay of a unit that dries, the same frame the
// AMS 3H draws around its chamber: the bays that sit in the heat together
// read as one group, not only as a line above them. Built before the tiles,
// so it lies under them. False when the pool ran out.
static bool buildUnitDryFrame(const AmsSlotUnit& unit, int top) {
  int shown = 0;
  for (uint8_t t = 0; t < unit.tray_count; t++) {
    if (bayShown(unit, unit.tray[t])) shown++;
  }
  if (shown == 0) return true;
  const int cols = shown < AMSV_COLS_REGULAR ? shown : AMSV_COLS_REGULAR;
  const int rows = (shown + AMSV_COLS_REGULAR - 1) / AMSV_COLS_REGULAR;
  const int w = cols * AMSV_TILE_W + (cols - 1) * AMSV_TILE_GAP;
  const int h = rows * AMSV_TILE_H + (rows - 1) * AMSV_TILE_GAP;
  return amsDryFrame(s_body, {AMSV_MARGIN, top, w, h}, true) != nullptr;
}

// The AMS 3H's tiles, built by the same buildTile() as every other bay.
static lv_obj_t* rackTile(const AmsSlotUnit& unit, const AmsSlotTray& tray,
                          int x, int y, int w) {
  s_tile_w = w;
  return buildTile(s_body, unit, tray, x, y);
}

// One unit's bays, row by row. Returns the height used, -1 when the pool ran out.
static int layoutUnitBays(const AmsSlotUnit& unit, int y, int& tiles) {
  if (amsUnitIsRack(unit)) {
    const int top = y + AMSV_UNIT_HDR_H + AMSV_FRAME_HDR_EXTRA;
    const AmsRackArea area = { s_body, AMSV_MARGIN, 480 - AMSV_MARGIN_R, top,
                               AMSV_TILE_H, AMSV_TILE_GAP };
    const int h = amsRackBuild(area, unit, rackTile, tiles);
    return h < 0 ? -1 : (top - y) + h;
  }
  // An external holder with nine inputs wraps onto more rows of four.
  const int cols = AMSV_COLS_REGULAR;
  s_tile_w = AMSV_TILE_W;
  // Only a framed unit moves its bays down; one at rest keeps its place.
  const int extra = unitDriesWhole(unit) ? AMSV_FRAME_HDR_EXTRA : 0;
  const int top   = y + AMSV_UNIT_HDR_H + extra;
  if (extra && !buildUnitDryFrame(unit, top)) return -1;
  int col = 0, row = 0;
  for (uint8_t t = 0; t < unit.tray_count; t++) {
    if (!bayShown(unit, unit.tray[t])) continue;
    const int x  = AMSV_MARGIN + col * (s_tile_w + AMSV_TILE_GAP);
    const int ty = top + row * (AMSV_TILE_H + AMSV_TILE_GAP);
    if (!buildTile(s_body, unit, unit.tray[t], x, ty)) return -1;
    tiles++;
    if (++col == cols) { col = 0; row++; }
  }
  const int rows = row + (col > 0 ? 1 : 0);
  return AMSV_UNIT_HDR_H + extra + rows * AMSV_TILE_H + (rows - 1) * AMSV_TILE_GAP;
}

static bool printerIsPrinting(const char* st);   // defined behind the grid

// The stroke from the printed bay down to bottom. A regular unit has room
// only below its last row; in an AMS 3H a back bay sits over the gap between
// two front bays, so its stroke runs down through that gap.
// Returns whether it was drawn, so the unit only grows when it was.
// A plain rectangle on the body: the stroke and its joint are built from these.
struct FeedRect { int x, y, w, h; };

static lv_obj_t* feedPart(const FeedRect& r, uint32_t col, int radius) {
  lv_obj_t* o = lv_obj_create(s_body);
  if (!o) return nullptr;
  lv_obj_set_size(o, r.w, r.h);
  lv_obj_set_pos(o, r.x, r.y);
  lv_obj_set_style_bg_color(o, lv_color_hex(col), 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

static bool drawFeed(const AmsSlotUnit& unit, int unit_bottom, int bottom) {
  if (!s_feed.set) return false;
  if (!amsUnitIsRack(unit) && s_feed.top != unit_bottom) return false;
  const int x   = s_feed.x - AMSV_FEED_W / 2;
  const int top = s_feed.top;
  if (!feedPart({x, top, AMSV_FEED_W, bottom - top}, AMSV_COL_ACCENT, 1)) return false;
  // The joint: a block as wide as the stroke plus a fillet each side, from
  // the frame through its ring, with two discs of the ground carving the
  // fillets out of its lower corners. The frame flows into the stroke
  // instead of the stroke standing against it.
  const int r   = AMSV_FEED_FILLET;
  const int y0  = top + AMSV_FEED_CLEAR;
  feedPart({x - r, top, AMSV_FEED_W + 2 * r, AMSV_FEED_CLEAR + r}, AMSV_COL_ACCENT, 0);
  feedPart({x - 2 * r, y0, 2 * r, 2 * r}, AMSV_COL_BG, LV_RADIUS_CIRCLE);
  feedPart({x + AMSV_FEED_W, y0, 2 * r, 2 * r}, AMSV_COL_BG, LV_RADIUS_CIRCLE);
  return true;
}

static bool unitHasShownBay(const AmsSlotUnit& unit) {
  for (uint8_t t = 0; t < unit.tray_count; t++) {
    if (bayShown(unit, unit.tray[t])) return true;
  }
  return false;
}

// The grid. Kept as its own function because the plan keeps a two step
// fallback in reserve for the case the pool cannot hold a full setup: that
// would be a second function of this shape, over the same tiles.
static void layoutGrid(const AmsSlotState& st) {
  if (!s_body) return;
  logLvMem("amsview/pre", 0);
  int tiles = 0;
  int y = 0;
  s_printing = printerIsPrinting(st.state);
  s_grid_cut = false;
  memset(s_unit_right, 0, sizeof(s_unit_right));

  for (uint8_t u = 0; u < st.unit_count; u++) {
    const AmsSlotUnit& unit = st.unit[u];
    if (!unitHasShownBay(unit)) continue;
    s_unit_right[u] = buildUnitHeader(s_body, unit, u, y);
    s_feed.set = false;
    const int used = layoutUnitBays(unit, y, tiles);
    if (used < 0) {
      // Out of pool. Says so instead of leaving a short grid that looks
      // like the printer reported fewer bays than it has.
      setStatus(T(STR_AMSV_ERR_FULL));
      s_grid_cut = true;
      logSDf("AMSVIEW: pool exhausted after %d tiles", tiles);
      logLvMem("amsview/post", tiles);
      return;
    }
    // While printing every unit keeps the stroke's room, drawn or not: on an
    // H2D the bay in use moves between units, and the units below would
    // otherwise jump by eight pixels with every refresh that moves it.
    const bool fed = drawFeed(unit, y + used, y + used + AMSV_UNIT_FOOT + AMSV_FEED_EXTRA - 1);
    if (fed || s_printing) y += AMSV_FEED_EXTRA;
    y += used + AMSV_UNIT_FOOT;
  }
  logLvMem("amsview/post", tiles);
}

// The grid again, over the same printer, for the weights that came in behind
// the first frame. The body is emptied first, as fetchAndDraw() does: laid on
// the full body, every weights result put a second set of tiles exactly over
// the first, nothing to see, but the pool held both, and with many bays it
// could run out. lv_obj_clean() also scrolls the body back to the top, so the
// offset is taken before and put back after; the layout runs first, or LVGL
// clamps the offset against a content height of zero. The grams come a moment
// after the page opens, and whoever had scrolled to a lower unit would be
// thrown back to the top.
static void redrawGrid() {
  if (!s_body) return;
  const lv_coord_t scroll_y = lv_obj_get_scroll_y(s_body);
  lv_obj_clean(s_body);
  layoutGrid(*s_state);
  lv_obj_update_layout(s_body);
  lv_obj_scroll_to_y(s_body, scroll_y, LV_ANIM_OFF);
}

static void backCb(lv_event_t* e) {
  s_close_pending = true;
}

// The footer's Cancel: the same "not now" the X in the header gives, as a
// word at the bottom where the finger already is.
static void footCancelCb(lv_event_t* e) {
  s_close_pending = true;
}

// WINDOW: open FilaMan's assignment window. (0, 0) is the answer the
// callback reads as "open"; the request itself runs one pass later, with
// the page gone.
static void footOpenCb(lv_event_t* e) {
  s_pick_ams      = 0;
  s_pick_tray     = 0;
  s_pick_pending  = true;
  s_close_pending = true;
}

static lv_obj_t* footButton(int x, int str_id, bool primary, lv_event_cb_t cb) {
  lv_obj_t* b = lv_btn_create(s_scr);
  if (!b) return nullptr;
  lv_obj_set_size(b, AMSV_FOOT_BTN_W, AMSV_FOOT_BTN_H);
  lv_obj_set_pos(b, x, 320 - AMSV_FOOT_H + (AMSV_FOOT_H - AMSV_FOOT_BTN_H) / 2);
  lv_obj_set_style_radius(b, UI_RADIUS_BTN, 0);
  // Under the 44 px touch minimum by design, so the strip stays small; the
  // hit area is widened instead.
  lv_obj_set_ext_click_area(b, AMSV_FOOT_BTN_EXT);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* l = lv_label_create(b);
  if (l) {
    char t[24];
    copyT(t, sizeof(t), str_id);
    lv_label_set_text(l, t);
    lv_obj_set_style_text_font(l, UI_FONT_SMALL, 0);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, 0);
  }
  uiBtnRole(b, primary ? BTN_CONFIRM : BTN_NEUTRAL);
  return b;
}

// Puts the info switch and the headline into whichever state s_info_mode is
// in. Both change together and neither needs a redraw of the grid: the tiles
// stay clickable either way, only what a tap means changes.
static void applyInfoMode() {
  if (s_info_btn) {
    // On is the one local look; off hands the button back to its neutral role.
    lv_obj_t* l = lv_obj_get_child(s_info_btn, 0);
    if (s_info_mode) {
      lv_obj_set_style_border_width(s_info_btn, 2, 0);
      lv_obj_set_style_border_color(s_info_btn, lv_color_hex(UI_COL_ACCENT), 0);
      lv_obj_set_style_bg_color(s_info_btn, lv_color_hex(UI_COL_GO_BG), 0);
      if (l) lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_ACCENT), 0);
    } else {
      lv_obj_remove_local_style_prop(s_info_btn, LV_STYLE_BORDER_WIDTH, 0);
      lv_obj_remove_local_style_prop(s_info_btn, LV_STYLE_BORDER_COLOR, 0);
      lv_obj_remove_local_style_prop(s_info_btn, LV_STYLE_BG_COLOR, 0);
      if (l) lv_obj_remove_local_style_prop(l, LV_STYLE_TEXT_COLOR, 0);
    }
  }
  if (s_headline_lbl) {
    // The headline is the one line that says what a tap will do, so it is the
    // line that has to change when that changes.
    char buf[AMSV_HEADLINE_MAX];
    if (s_info_mode) copyT(buf, sizeof(buf), STR_AMSV_INFO_HINT);
    else             snprintf(buf, sizeof(buf), "%s", s_headline);
    lv_label_set_text(s_headline_lbl, buf);
    lv_obj_set_style_text_color(s_headline_lbl,
      lv_color_hex(s_info_mode ? UI_COL_INK_SOFT : AMSV_COL_ACCENT), 0);
  }
}

static void restartPickCountdown() {
  s_pick_start_ms = millis();
  s_pick_stall    = httpStallTotalMs();
}

static unsigned long pickRemainingMs() {
  unsigned long elapsed = millis() - s_pick_start_ms;
  const uint32_t stalled = httpStallTotalMs() - s_pick_stall;
  elapsed = (stalled >= elapsed) ? 0 : (elapsed - stalled);
  if (elapsed >= PICK_COUNTDOWN_MS) return 0;
  return PICK_COUNTDOWN_MS - elapsed;
}

// Inside the leave outline, behind the label, not clickable.
#define AMSV_FILL_W  (AMSV_FOOT_BTN_W - 2 * UI_LEAVE_BORDER_W)
#define AMSV_FILL_H  (AMSV_FOOT_BTN_H - 2 * UI_LEAVE_BORDER_W)

// Cancel looks like every other way out (styleLeaveButton); the countdown
// fill is sized to sit inside its outline.
static lv_obj_t* leaveCancel(lv_obj_t* btn) {
  styleLeaveButton(btn);
  return btn;
}

// The countdown drains over the cancel button in the neutral countdown tone:
// a red fill would say danger, and cancelling is the harmless answer.
static void addCancelFill(lv_obj_t* btn) {
  if (!btn) return;
  lv_obj_set_style_pad_all(btn, 0, 0);
  s_cancel_fill = lv_obj_create(btn);
  if (!s_cancel_fill) return;
  lv_obj_remove_style_all(s_cancel_fill);
  lv_obj_set_size(s_cancel_fill, AMSV_FILL_W, AMSV_FILL_H);
  lv_obj_set_pos(s_cancel_fill, 0, 0);
  lv_obj_set_style_bg_color(s_cancel_fill, lv_color_hex(UI_COL_COUNTDOWN_FILL), 0);
  lv_obj_set_style_bg_opa(s_cancel_fill, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(s_cancel_fill, UI_RADIUS_BTN, 0);
  lv_obj_clear_flag(s_cancel_fill, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_move_to_index(s_cancel_fill, 0);
  s_cancel_fill_w = AMSV_FILL_W;
  restartPickCountdown();
}

// From the loop, every pass the page stands. Returns true when the question
// ran out and the page was asked to close.
static bool tickPickCountdown() {
  if (!s_cancel_fill || !s_scr || s_close_pending || s_pick_pending) return false;
  if (lv_obj_has_flag(s_scr, LV_OBJ_FLAG_HIDDEN) || isAmsDetailPopupOpen()) {
    restartPickCountdown();
  }
  const unsigned long rem = pickRemainingMs();
  uiCountdownFillSet(s_cancel_fill, AMSV_FILL_W, &s_cancel_fill_w, rem, PICK_COUNTDOWN_MS);
  if (rem > 0) return false;
  logSDf("AMSV: no bay chosen in %lus, closed as Cancel",
         (unsigned long)(PICK_COUNTDOWN_MS / 1000));
  s_close_pending = true;
  return true;
}

static void footInfoCb(lv_event_t* e) {
  restartPickCountdown();
  s_info_mode = !s_info_mode;
  // Safe inside the callback: nothing is created or freed here, only styles
  // and one label's text.
  applyInfoMode();
}

static void reloadCb(lv_event_t* e) {
  s_fetch_pending = true;
}

// Steps to the next printer. Only reachable when there is more than one, so
// there is no wrap-around to explain on a single printer setup.
static void nextPrinterCb(lv_event_t* e) {
  if (s_printers.count < 2 || s_fetch_pending) return;
  s_printer_idx = (uint8_t)((s_printer_idx + 1) % s_printers.count);
  s_printer_id  = s_printers.p[s_printer_idx].id;
  prefsPutInt(AMSV_NVS_PRINTER, s_printer_id);
  logSDf("AMSVIEW: switched to printer %d \"%s\"", s_printer_id,
         s_printers.p[s_printer_idx].name);
  s_fetch_pending = true;
}

static void buildScreen() {
  closeAmsView();
  if (!s_state) s_state = psramNew<AmsSlotState>();
  if (!s_state) {
    logSD("AMSVIEW: no memory for the printer state, page not built");
    return;
  }
  s_scr = buildOverlayScreen();
  if (!s_scr) return;

  char title[32];
  copyT(title, sizeof(title), STR_AMSV_TITLE);
  buildSubHeader(s_scr, title, backCb);

  // The reload chip, in the header between the title and the close button,
  // centred in the gap. The title's width is measured rather than assumed: it
  // differs per language, and a chip that is symmetric in one and off by
  // twenty pixels in the other would read as a mistake in the second.
  {
    lv_obj_t* rl = lv_btn_create(s_scr);
    if (rl) {
      char rlab[20];
      copyT(rlab, sizeof(rlab), STR_AMSV_RELOAD);
      const lv_coord_t tw = lv_txt_get_width(title, (uint32_t)strlen(title),
                                             UI_FONT_TITLE, 0, LV_TEXT_FLAG_NONE);
      const int title_right = 240 + tw / 2;
      const int close_left  = 480 - AMSV_HDR_BTN_IN - AMSV_HDR_BTN_W;
      const int x = (title_right + close_left) / 2 - AMSV_RELOAD_W / 2;
      lv_obj_set_size(rl, AMSV_RELOAD_W, AMSV_CHIP_H);
      lv_obj_set_pos(rl, x, AMSV_HDR_MID - AMSV_CHIP_H / 2);
      lv_obj_set_style_bg_color(rl, lv_color_hex(UI_COL_ACCENT_CHIP), 0);
      lv_obj_set_style_radius(rl, 6, 0);
      lv_obj_set_style_shadow_width(rl, 0, 0);
      lv_obj_add_event_cb(rl, reloadCb, LV_EVENT_CLICKED, nullptr);
      lv_obj_t* rt = lv_label_create(rl);
      if (rt) {
        lv_label_set_text(rt, rlab);
        lv_obj_set_style_text_color(rt, lv_color_hex(AMSV_COL_ACCENT), 0);
        lv_obj_set_style_text_font(rt, UI_FONT_SMALL, 0);
        lv_obj_align(rt, LV_ALIGN_CENTER, 0, 0);
      }
    }
  }

  int top = AMSV_BODY_TOP;

  // The spool being placed, so the comparison with a bay is on one screen.
  // Only in PICK: in BROWSE there is no spool in hand and the line would
  // take a row of tiles worth of space to say nothing.
  if (modeAsks() && s_headline[0]) {
    lv_obj_t* h = lv_label_create(s_scr);
    if (h) {
      lv_label_set_text(h, s_headline);
      lv_obj_set_style_text_color(h, lv_color_hex(AMSV_COL_ACCENT), 0);
      lv_obj_set_style_text_font(h, &lv_font_montserrat_ext_12, 0);
      lv_obj_set_pos(h, AMSV_MARGIN, top + 4);
      // Kept so the info switch can rewrite it. Cleared in closeAmsView()
      // along with the rest, because the page is rebuilt on every opening.
      s_headline_lbl = h;
    }
    top += AMSV_HEADLINE_H;
  }

  // The status row: the printer chip first, hidden until the printers are
  // known and there are two of them, and the status label after it - or from
  // the margin, when the chip is away. Sized to its text when it is shown.
  s_row_top = top;
  const int chip_y = top + (AMSV_STATUS_ROW_H - AMSV_CHIP_H) / 2;
  const lv_coord_t lh = lv_font_get_line_height(UI_FONT_BODY);
  s_printer_btn = lv_btn_create(s_scr);
  if (s_printer_btn) {
    lv_obj_set_size(s_printer_btn, AMSV_RELOAD_W, AMSV_CHIP_H);
    lv_obj_set_pos(s_printer_btn, AMSV_MARGIN, chip_y);
    lv_obj_set_style_bg_color(s_printer_btn, lv_color_hex(UI_COL_ACCENT_CHIP), 0);
    lv_obj_set_style_radius(s_printer_btn, 6, 0);
    lv_obj_set_style_shadow_width(s_printer_btn, 0, 0);
    lv_obj_set_style_pad_all(s_printer_btn, 0, 0);
    lv_obj_set_ext_click_area(s_printer_btn, AMSV_STATUS_EXT_CLICK);
    lv_obj_add_flag(s_printer_btn, LV_OBJ_FLAG_HIDDEN);
    // Attached once, here, and not where the text is written: a redraw runs
    // that path again, and a second callback on the same object would step
    // two printers per tap.
    lv_obj_add_event_cb(s_printer_btn, nextPrinterCb, LV_EVENT_CLICKED, nullptr);
    s_printer_lbl = lv_label_create(s_printer_btn);
    if (s_printer_lbl) {
      lv_label_set_text(s_printer_lbl, "");
      lv_obj_set_style_text_color(s_printer_lbl, lv_color_hex(AMSV_COL_ACCENT), 0);
      lv_obj_set_style_text_font(s_printer_lbl, UI_FONT_BODY, 0);
      lv_obj_set_style_text_align(s_printer_lbl, LV_TEXT_ALIGN_CENTER, 0);
      lv_label_set_long_mode(s_printer_lbl, LV_LABEL_LONG_DOT);
      lv_obj_align(s_printer_lbl, LV_ALIGN_CENTER, 0, 0);
    }
  }

  s_status = lv_label_create(s_scr);
  if (s_status) {
    lv_label_set_text(s_status, "");
    lv_obj_set_style_text_color(s_status, lv_color_hex(UI_COL_INK_2), 0);
    lv_obj_set_style_text_font(s_status, UI_FONT_BODY, 0);
    // One line with a real height, so a long printer name is cut with dots
    // rather than wrapped into the grid below.
    lv_obj_set_size(s_status, AMSV_STATUS_W, lh);
    lv_label_set_long_mode(s_status, LV_LABEL_LONG_DOT);
    lv_obj_set_pos(s_status, AMSV_MARGIN, chip_y + (AMSV_CHIP_H - lh) / 2);
  }
  top += AMSV_STATUS_ROW_H;

  // A question leaves room for its footer; a look at the bays does not.
  const int foot = modeAsks() ? AMSV_FOOT_H : 0;

  s_body_top = top;
  s_body_h   = 320 - top - foot;
  s_body = lv_obj_create(s_scr);
  if (s_body) {
    lv_obj_set_pos(s_body, 0, top);
    lv_obj_set_size(s_body, 480, 320 - top - foot);
    lv_obj_set_style_bg_color(s_body, lv_color_hex(AMSV_COL_BG), 0);
    lv_obj_set_style_bg_opa(s_body, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_body, 0, 0);
    lv_obj_set_style_pad_all(s_body, 0, 0);
    lv_obj_set_style_radius(s_body, 0, 0);
    lv_obj_set_scroll_dir(s_body, LV_DIR_VER);
  }

  // The footer. PICK: a way out in words, the X alone was easy to miss, and
  // the info switch beside it - the one place a tap already means something,
  // so the only place the two have to be told apart.
  // WINDOW: the one action this mode exists for, and the way out beside it.
  if (s_mode == AMS_VIEW_PICK) {
    s_info_btn = footButton(240 - AMSV_FOOT_GAP / 2 - AMSV_FOOT_BTN_W,
                            STR_AMSV_INFO, false, footInfoCb);
    addCancelFill(leaveCancel(footButton(240 + AMSV_FOOT_GAP / 2, STR_CANCEL, false, footCancelCb)));
    applyInfoMode();
  } else if (s_mode == AMS_VIEW_WINDOW) {
    footButton(240 - AMSV_FOOT_GAP / 2 - AMSV_FOOT_BTN_W, STR_AMSV_BTN_WINDOW, true, footOpenCb);
    leaveCancel(footButton(240 + AMSV_FOOT_GAP / 2, STR_CANCEL, false, footCancelCb));
  }
}

static bool printerIsPrinting(const char* st) {
  return printerActivity(st) == PRINTER_PRINTING;
}

// What the printer is doing, without its name: offline, a job, a state, or
// nothing at all.
static void statusWhat(char* what, size_t n) {
  what[0] = '\0';
  const PrinterActivity act = printerActivity(s_state->state);
  if (!s_state->connected) {
    // An offline printer still has a last known state worth showing, so
    // this is a note next to the grid rather than a refusal to draw it.
    // A backend that never said either way gets its own wording: blaming
    // the printer for a driver that has not reported sends the user to
    // the wrong machine.
    copyT(what, n, s_state->conn_known ? STR_AMSV_OFFLINE : STR_AMSV_UNKNOWN);
  } else if (s_state->job_percent >= 0 && amsJobRuns(act)) {
    // The percentage only while it means something. Bambu reports the
    // finished job and its 100 % until the next print starts, and FilaMan
    // passes that through, so a printer that finished two days ago read
    // "printing 100%" the whole time.
    char fmt[24];
    copyT(fmt, sizeof(fmt), act == PRINTER_PAUSED ? STR_AMSV_JOB_PAUSED : STR_AMSV_JOB);
    snprintf(what, n, fmt, (int)s_state->job_percent);
  } else if (act == PRINTER_FINISHED) {
    copyT(what, n, STR_AMSV_STATE_FINISH);
  } else if (act == PRINTER_FAILED) {
    copyT(what, n, STR_AMSV_STATE_FAILED);
  } else if (act == PRINTER_IDLE) {
    copyT(what, n, STR_AMSV_STATE_IDLE);
  } else if (act == PRINTER_PREPARING) {
    copyT(what, n, STR_AMSV_STATE_PREPARE);
  } else if (s_state->state[0]) {
    // A state this list does not know is shown as the server wrote it,
    // rather than hidden.
    snprintf(what, n, "%s", s_state->state);
  }
  // The time left and the end time of a running job (ams_job_row.h).
  amsJobAppendTimes(what, n, *s_state);
}

// With two or more printers the name is the switch, and looks like one: the
// same chip as "reload", holding "2/3  P1S" so it also says where in the list
// the next tap goes. The status stands beside it in plain text.
static void drawPrinterChip(const char* what) {
  char fmt[12], n[12], name[48];
  copyT(fmt, sizeof(fmt), STR_AMSV_PRN_OF);
  snprintf(n, sizeof(n), fmt, (int)s_printer_idx + 1, (int)s_printers.count);
  snprintf(name, sizeof(name), "%s  %s", n, s_state->printer);
  lv_label_set_text(s_printer_lbl, name);
  // Sized to the name. A name of the user's choosing can be long; the chip
  // stops where the status would have no room left, and the label inside
  // cuts with dots.
  lv_coord_t w = lv_txt_get_width(name, (uint32_t)strlen(name), UI_FONT_BODY,
                                  0, LV_TEXT_FLAG_NONE) + 2 * AMSV_CHIP_PAD_X;
  const lv_coord_t w_max = AMSV_STATUS_W - AMSV_CHIP_GAP - AMSV_STATUS_MIN_W;
  if (w > w_max) w = w_max;
  lv_obj_set_width(s_printer_btn, w);
  lv_obj_set_size(s_printer_lbl, w - 2 * AMSV_CHIP_PAD_X + AMSV_CHIP_TXT_SLACK,
                  lv_font_get_line_height(UI_FONT_BODY));
  lv_obj_clear_flag(s_printer_btn, LV_OBJ_FLAG_HIDDEN);

  const int x = AMSV_MARGIN + w + AMSV_CHIP_GAP;
  lv_obj_set_x(s_status, x);
  lv_obj_set_width(s_status, 480 - AMSV_MARGIN_R - x);
  lv_label_set_text(s_status, what);
  lv_obj_clear_flag(s_status, LV_OBJ_FLAG_HIDDEN);
}

// The status line carries the printer and what it is doing, the job row
// below it the layers. The line is the only place the printer is named, and
// with several of them configured that is the difference between a board and
// somebody else's board. On one printer there is nothing to step through, so
// the line is text only - a chip that does nothing would be a promise the
// page cannot keep.
static void drawStatusRow() {
  char what[96];
  statusWhat(what, sizeof(what));
  amsJobRowUpdate(s_scr, *s_state, jobRowArea());
  if (s_printers.count > 1 && s_printer_btn && s_printer_lbl && s_status) {
    applyRowDrop();
    drawPrinterChip(what);
    return;
  }
  char line[128];
  if (what[0]) snprintf(line, sizeof(line), "%s - %s", s_state->printer, what);
  else         snprintf(line, sizeof(line), "%s", s_state->printer);
  setStatus(line, true);
}

static bool startWeights();   // defined behind applyWeights()

// Fills the page. Blocks for the length of the request, so the screen is
// drawn first and pumped, and the screen is checked again afterwards: the
// user can have tapped back during those milliseconds.
static void fetchAndDraw() {
  // Every switch and every reload comes through here, so a start owed for the
  // page as it was is void whatever way the printer was chosen.
  s_weights_owed = false;
  if (!s_scr) return;
  // The quiet refresh counts from here: a reload by hand is a fresh answer.
  s_fetched_ms    = millis();
  s_refresh_fails = 0;
  setStatus(T(STR_AMSV_LOADING), true);

  for (int i = 0; i < AMSV_PUMP_PASSES; i++) {
    lv_timer_handler();
    delay(AMSV_PUMP_MS);
  }
  if (!s_scr) return;

  if (!wifi_ok) {
    setStatus(T(STR_AMSV_ERR_NET));
    return;
  }

  if (s_printers.count == 0) {
    int code = amsReachNote(backendListPrinters(s_printers, 8000), true);
    if (!s_scr) return;
    if (code != 200) {
      setStatusFmt(STR_AMSV_ERR_HTTP, code);
      return;
    }
    if (s_printers.count == 0) {
      setStatus(T(STR_AMSV_NO_PRINTER));
      return;
    }

    // The one chosen last time, if it is still there. A printer that has been
    // removed silently falls back to the first rather than showing an error
    // about a machine the user has already forgotten about.
    const int stored = prefsGetInt(AMSV_NVS_PRINTER, 0);
    s_printer_idx = 0;
    for (uint8_t i = 0; i < s_printers.count; i++) {
      if (s_printers.p[i].id == stored) { s_printer_idx = i; break; }
    }
    s_printer_id = s_printers.p[s_printer_idx].id;
  }

  int code = amsReachNote(backendGetAmsState(s_printer_id, *s_state, 8000), true);
  if (!s_scr) return;
  if (code != 200) {
    setStatusFmt(STR_AMSV_ERR_HTTP, code);
    return;
  }

  // Redraw from scratch: a reload after a spool moved has to lose the old
  // tiles, and clean() is the only way that also frees them.
  if (s_body) lv_obj_clean(s_body);
  memset(s_unit_right, 0, sizeof(s_unit_right));   // freed with the tiles

  if (s_state->unit_count == 0) {
    setStatus(T(STR_AMSV_NO_AMS));
    return;
  }

  drawStatusRow();
  layoutGrid(*s_state);

  // The grams the grid could not show. BamBuddy's answer carries the
  // printer's percentage, the weighed figure sits in the inventory, and
  // fetching it here would hold the first frame for a request per bay. So it
  // is asked for in the background and laid over the tiles when it arrives.
  startWeights();
}

// Takes what the weight fetch found into the state the grid draws from, and
// says whether anything changed.
static bool applyWeights(const AmsWeightsResult& r) {
  if (r.printer_id != s_printer_id) return false;   // the user switched printers
  bool changed = false;
  for (uint8_t i = 0; i < r.count; i++) {
    if (r.item[i].grams < 0) continue;
    for (uint8_t u = 0; u < s_state->unit_count; u++) {
      AmsSlotUnit& unit = s_state->unit[u];
      if (unit.ams_id != r.item[i].ams_id) continue;
      for (uint8_t t = 0; t < unit.tray_count; t++) {
        AmsSlotTray& tray = unit.tray[t];
        if (tray.tray_id != r.item[i].tray_id || !tray.exists) continue;
        if (tray.remain_g == r.item[i].grams) continue;
        tray.remain_g = r.item[i].grams;
        changed = true;
      }
    }
  }
  return changed;
}

// Takes a finished weights result: into the grid when it is the shown
// printer's (applyWeights() ignores another's), and gives the slot back.
static void collectWeights() {
  if (amsWeightsState() != AWS_DONE) return;
  if (s_scr && applyWeights(amsWeightsResult())) s_weights_redraw = true;
  amsWeightsTake();
}

// Starts the weights for the state on screen. True when the task was started.
// A quick printer switch ran fetchAndDraw() while the task of the printer
// before was still running or its result uncollected (the loop collects after
// the fetch branch, which returns first). amsWeightsStart() refused, nothing
// asked again, and the new printer never got its grams. So a finished result is
// collected first (dropped when it is another printer's), and a start refused
// because the task is busy is owed: the loop makes it up once the task is idle
// (handleAmsViewDeferredActions()). The other refusals (heap floor, nothing to
// weigh, backend, drying batch) are not retried: they have their own reasons
// and one log line, and a retry every pass would hold the loop. Only "busy" is
// told apart, by asking before the call, so the signature of amsWeightsStart()
// stays. test/test_ams_weights_owed.py holds this.
static bool startWeights() {
  collectWeights();
  const bool busy = amsWeightsBusy();
  if (amsWeightsStart(s_printer_id, *s_state)) {
    s_weights_owed = false;
    return true;
  }
  s_weights_owed = busy;
  return false;
}

// The unit's name, the way the unit header writes it: a name the user gave
// the unit where there is one, otherwise "AMS 2" or "AMS HT 1" built from the
// number.
static void unitName(const AmsSlotUnit& unit, char* out, size_t n) {
  if (unit.label[0]) {
    snprintf(out, n, "%s", unit.label);
  } else if (unit.is_ext) {
    copyT(out, n, STR_AMSV_UNIT_EXT);
  } else if (unit.model == AMS_MODEL_AMS_3H) {
    copyT(out, n, STR_AMSV_UNIT_3H);
  } else {
    char fmt[24];
    copyT(fmt, sizeof(fmt), unit.is_ht ? STR_AMSV_UNIT_HT : STR_AMSV_UNIT);
    const int shown = unit.is_ht ? (unit.ams_id - 127) : (unit.ams_id + 1);
    snprintf(out, n, fmt, shown > 0 ? shown : 1);
  }
}

// The bay's own name: the unit's, and the bay counted from one.
static void bayName(const AmsSlotUnit& unit, const AmsSlotTray& tray,
                    char* out, size_t n) {
  char unit_name[SD_UNIT_NAME_MAX];
  unitName(unit, unit_name, sizeof(unit_name));

  char fmt[24];
  copyT(fmt, sizeof(fmt), STR_AMSD_BAY);
  snprintf(out, n, fmt, unit_name, (int)tray.tray_id + 1);
}

// Everything the AMS answer already knows about a bay, before anything is
// asked of the database. What the database then has lays over this; what it
// has not stays as the printer reported it.
static void detailFromTray(const AmsSlotUnit& unit, const AmsSlotTray& tray,
                           AmsSpoolDetail& out) {
  out = AmsSpoolDetail{};
  out.remaining_g = SD_WEIGHT_NA;
  out.total_g     = SD_WEIGHT_NA;

  bayName(unit, tray, out.bay, sizeof(out.bay));
  out.color      = tray.color;
  out.spool_id   = tray.spool_id;
  out.ams_id     = unit.ams_id;
  out.tray_id    = tray.tray_id;
  out.remain_pct = tray.remain;
  out.nozzle_min = tray.nozzle_min;
  out.nozzle_max = tray.nozzle_max;
  snprintf(out.material, sizeof(out.material), "%s", tray.name);
  snprintf(out.printer_type, sizeof(out.printer_type), "%s", tray.type);
  snprintf(out.backup_of, sizeof(out.backup_of), "%s", tray.backup_of);
  snprintf(out.color_name, sizeof(out.color_name), "%s", tray.color_name);
  out.hotend   = tray.hotend;
  out.feeding  = tray.active;
  out.printing = printerIsPrinting(s_state->state);

  // The grams the printer reports are a fill level, not a weighing, so they
  // stand in only until the database says otherwise.
  if (tray.remain_g > 0) out.remaining_g = (float)tray.remain_g;
}

// Reads one bay and shows it. Blocking, so it runs from the loop and never
// from the tap that asked for it.
static void openDetail(int ams_id, int tray_id) {
  const AmsSlotUnit* unit = nullptr;
  const AmsSlotTray* tray = findTray(ams_id, tray_id, &unit);
  if (!tray || !unit) {
    logSDf("AMSVIEW: detail for bay %d/%d, no such bay", ams_id, tray_id);
    return;
  }

  static AmsSpoolDetail det;   // BSS: 200 bytes the loop task's stack is spared
  detailFromTray(*unit, *tray, det);
  static AmsUnitSpools us;     // BSS as well
  us = AmsUnitSpools{};

  loadingOverlayShow(T(STR_AMSD_LOADING));

  // FilaMan names the spool per bay in the same answer the grid was drawn
  // from, so there is nothing to look up. BamBuddy does not, and its
  // assignment list is the only place the pair is resolved.
  int spool_id = det.spool_id;
  if (amsUnitOffersDriedAll(*unit) && backendCanPatchLastDried()) {
    // An AMS 2 Pro: the card may offer to record a drying for the whole
    // unit, so it needs every bay's spool rather than this one's. The
    // assignment list holds them all, and asking it once for the unit takes
    // the place of asking it for the bay - one request either way.
    int by_tray[AMS_MAX_TRAYS] = {0};
    bool need = (spool_id <= 0);
    for (uint8_t t = 0; t < unit->tray_count; t++) {
      if (unit->tray[t].exists && unit->tray[t].spool_id <= 0) need = true;
    }
    if (need && s_printer_id > 0) {
      backendFindUnitSpools(s_printer_id, ams_id, by_tray, AMS_MAX_TRAYS);
    }
    for (uint8_t t = 0; t < unit->tray_count; t++) {
      const AmsSlotTray& bay = unit->tray[t];
      int id = bay.spool_id;
      if (id <= 0 && bay.tray_id < AMS_MAX_TRAYS) id = by_tray[bay.tray_id];
      if (bay.tray_id == (uint8_t)tray_id && spool_id <= 0 && id > 0) {
        spool_id = id;
        det.spool_id = id;
      }
      // Only bays with filament in them: an assignment can outlive the spool
      // that was taken out, and that spool was not in the dryer.
      if (!bay.exists || id <= 0) continue;
      bool seen = false;
      for (uint8_t k = 0; k < us.count; k++) {
        if (us.spool_id[k] == id) seen = true;
      }
      if (!seen && us.count < AMS_MAX_TRAYS) us.spool_id[us.count++] = id;
    }
    unitName(*unit, us.name, sizeof(us.name));
    us.printer_id = s_printer_id;
    us.ams_id     = (uint8_t)ams_id;
  } else if (spool_id <= 0 && s_printer_id > 0) {
    int found = backendFindBaySpool(s_printer_id, ams_id, tray_id);
    if (found > 0) {
      spool_id = found;
      det.spool_id = found;
    }
  }

  if (spool_id > 0) {
    // Code, time and heap of the one request behind the card, so a "details
    // unavailable" in the field says whether the server, the network or the
    // memory was the cause.
    const uint32_t started_ms = millis();
    const int code = backendGetSpoolDetail(spool_id, det);
    logSDf("AMSVIEW: detail of spool %d, HTTP %d in %lu ms, found=%d heap=%u",
           spool_id, code, (unsigned long)(millis() - started_ms), (int)det.found,
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  }

  // The printer's word against the database's. The grid above is drawn from
  // the printer and the card from the spool the backend has assigned to the
  // bay, and nothing on the BamBuddy side keeps the two in step once Spoolman
  // owns the assignments: a user swapped PLA for PETG and the card went on
  // showing the PLA spool under a tile that said PETG.
  det.type_conflict = det.found &&
                      sdMaterialContradicts(det.printer_type, det.material);
  if (det.type_conflict) {
    logSDf("AMSVIEW: bay %d/%d reports %s, spool %d on file is %s - assignment stale?",
           ams_id, tray_id, det.printer_type, det.spool_id, det.material);
    // A spool that is most likely not in the bay was not in the dryer either.
    // Out of the unit's list, the card stops offering "all spools in this
    // unit" and asks about this one spool alone - under the warning it shows.
    uint8_t kept = 0;
    for (uint8_t k = 0; k < us.count; k++) {
      if (us.spool_id[k] != det.spool_id) us.spool_id[kept++] = us.spool_id[k];
    }
    us.count = kept;
  }

  loadingOverlayHide();

  // The page can have gone while the request ran - a tap on back is seen by
  // the loading overlay's own refresh.
  if (!s_scr) return;
  // Always set, so a unit from an earlier card cannot survive into this one.
  amsDetailSetUnit(us.count > 0 ? &us : nullptr);
  showAmsDetailPopup(det);
}

// ---- the quiet refresh ----------------------------------------------------
//
// An open page asks the printer again on its own (ams_refresh.h): every 30
// seconds while a job runs, every five minutes otherwise. Quietly: no
// "Loading", no popup or tone when it fails - the page keeps what it shows
// and the next try waits longer. Still on the loop task and blocking for the
// request (a 6 to 7 kB answer, about 35 ms from a Mac on the same LAN), so
// only when nobody has touched the screen for a few seconds, only on a plain
// look at the bays, and not while the detail card stands over it.

// The climate line of every unit, rewritten in place. False when a unit
// gained or lost the line, which only the grid can lay out.
static bool updateUnitHeaders(const AmsSlotState& st) {
  for (uint8_t u = 0; u < st.unit_count && u < AMS_UNITS_TOTAL; u++) {
    if (!unitHasShownBay(st.unit[u])) continue;
    char line[96];
    const bool dry_here = unitHeaderRight(st.unit[u], line, sizeof(line));
    lv_obj_t* r = s_unit_right[u];
    if (!r != !line[0]) return false;
    if (!r) continue;
    setHeaderText(r, line);
    lv_obj_set_style_text_color(r, lv_color_hex(dry_here ? AMSV_COL_WARM : AMSV_COL_MUTED), 0);
  }
  return true;
}

// Whether the page shows a grid a quiet refresh can update. Otherwise it
// shows a message - a failed reload, no printer, no AMS - and the refresh
// becomes a full fetch by hand, "Loading" included, so the page recovers
// without a tap once the server answers again.
static bool pageShowsGrid() {
  return s_state->valid && s_state->unit_count > 0 && s_printer_id > 0 &&
         s_state->printer_id == s_printer_id;
}

static bool refreshMayRun() {
  if (!s_scr || !s_body || !s_state || s_mode != AMS_VIEW_BROWSE) return false;
  if (s_build_pending || s_fetch_pending) return false;
  if (lv_obj_has_flag(s_scr, LV_OBJ_FLAG_HIDDEN) || isAmsDetailPopupOpen()) return false;
  if (!wifi_ok || displayIsOff() || amsWeightsBusy() || s_weights_redraw) return false;
  if (lv_disp_get_inactive_time(nullptr) < AMS_REFRESH_QUIET_MS) return false;
  const bool runs = s_state->connected && amsJobRuns(printerActivity(s_state->state));
  return millis() - s_fetched_ms >= amsRefreshIntervalMs(runs, s_refresh_fails);
}

// Takes the fresh answer over and redraws only what it changed.
static void applyFresh() {
  const bool moved = amsRemainMoved(*s_state, *s_fresh);
  amsCarryGrams(*s_state, *s_fresh);
  const AmsDiff diff = amsStateDiff(*s_state, *s_fresh);
  *s_state = *s_fresh;
  drawStatusRow();
  if (diff == AMS_DIFF_GRID) {
    redrawGrid();
    if (moved || amsGramsMissing(*s_state)) startWeights();
  } else if (diff == AMS_DIFF_HEADERS && !updateUnitHeaders(*s_state)) {
    redrawGrid();
  }
  // A grid cut short keeps saying so (layoutGrid() wrote it before the
  // status row was drawn over it).
  if (s_grid_cut) setStatus(T(STR_AMSV_ERR_FULL));
  if (logLevel() >= LOG_LVL_VERBOSE) {
    logSDf("AMSVIEW: refreshed printer %d, diff %d", s_printer_id, (int)diff);
  }
}

static void quietRefreshTick() {
  if (!refreshMayRun()) return;
  if (!pageShowsGrid()) {
    s_fetch_pending = true;   // fetchAndDraw() sets s_fetched_ms
    return;
  }
  s_fetched_ms = millis();
  if (!s_fresh) s_fresh = psramNew<AmsSlotState>();
  if (!s_fresh) return;
  const int printer = s_printer_id;
  const unsigned long started = millis();
  const int code = backendGetAmsState(printer, *s_fresh, AMSV_REFRESH_TIMEOUT_MS);
  if (logLevel() >= LOG_LVL_VERBOSE) {
    logSDf("AMSVIEW: quiet refresh HTTP %d in %lu ms", code, millis() - started);
  }
  // Nothing on screen can have changed during the call - it holds the loop -
  // but the checks cost nothing and keep this honest once it moves to a task.
  if (!s_scr || printer != s_printer_id) return;
  // An answer without units is not drawn quietly: the full fetch says why.
  if (code == 200 && s_fresh->valid && s_fresh->unit_count == 0) {
    s_fetch_pending = true;
    return;
  }
  if (code == 200 && s_fresh->valid) {
    if (s_refresh_fails > 0) {
      logSDf("AMSVIEW: quiet refresh answers again after %u failure(s)", (unsigned)s_refresh_fails);
    }
    s_refresh_fails = 0;
    applyFresh();
    return;
  }
  if (s_refresh_fails == 0) {
    logSDf("AMSVIEW: quiet refresh of printer %d failed, HTTP %d, units %d; the page "
           "keeps what it shows", printer, code, (int)s_fresh->unit_count);
  }
  if (s_refresh_fails < UINT8_MAX) s_refresh_fails++;
  // The grid stays, but a running job's line would go on counting towards an
  // end time nobody vouches for any more: the status row says the page is old.
  if (s_refresh_fails == AMSV_REFRESH_FAILS_SHOWN) setStatusFmt(STR_AMSV_ERR_HTTP, code);
}

void handleAmsViewDeferredActions() {
  if (show_ams_view_pending) {
    show_ams_view_pending = false;
    requestAmsView(AMS_VIEW_BROWSE);
  }
  if (show_ams_view_scale_pending) {
    show_ams_view_scale_pending = false;
    requestAmsViewFromScaleMenu();
  }

  // Closing comes first, so a pick that asked to close does not run its
  // request with the page still up. releaseScreen() frees asynchronously and
  // appLoop() has already been through lv_timer_handler(), so by the next
  // pass the page is really gone and a blocking request freezes nothing.
  if (s_close_pending) {
    s_close_pending = false;
    s_fetch_pending = false;
    // Back without a tap on a PICK page is an answer too: "not now".
    signalDismissIfUnanswered();
    closeAmsView();
    if (s_return_to_scale_menu && scr_scale_sub) {
      // The menu is still there, hidden by the build: showing it again puts
      // the user back on the row they came from, scroll position included.
      s_return_to_scale_menu = false;
      lv_obj_clear_flag(scr_scale_sub, LV_OBJ_FLAG_HIDDEN);
    } else {
      showMainScreen();   // calls destroyAmsView(), which leaves the pick alone
    }
    return;
  }

  // Last, and a pass after the close: this is the one that talks to the
  // server. The callback sees (-1, -1) when the page was closed without an
  // answer, and it is the callback that knows what that means for its note.
  if (s_pick_pending) {
    s_pick_pending = false;
    const int ams = s_pick_ams, tray = s_pick_tray;
    s_pick_ams  = -1;
    s_pick_tray = -1;
    if (s_cb) s_cb(ams, tray);
    return;
  }

  // The detail card. Also a request, and also run with the page standing -
  // unlike a pick, because the card lies over that page and goes away again
  // on its own. The loading overlay covers the seconds in between and eats
  // the taps that would otherwise queue up behind it.
  if (s_detail_pending) {
    s_detail_pending = false;
    // Latched before the blocking call, like the pick above: a tap that lands
    // while the fetch runs must not find the pair already cleared.
    const int ams  = s_detail_ams;
    const int tray = s_detail_tray;
    s_detail_ams  = -1;
    s_detail_tray = -1;
    openDetail(ams, tray);
    return;
  }

  if (s_build_pending) {
    s_build_pending = false;
    s_weights_redraw = false;
    s_printer_id = 0;
    // Built first, then everything else hidden, then shown: the same order
    // every other overlay uses, and the reason buildOverlayScreen() hands
    // back a hidden object in the first place.
    buildScreen();
    hideAllOverlays();
    if (s_scr) lv_obj_clear_flag(s_scr, LV_OBJ_FLAG_HIDDEN);
    s_fetch_pending = true;
    return;      // one pass to draw, the next one to fetch
  }

  if (s_fetch_pending) {
    s_fetch_pending = false;
    fetchAndDraw();
    // A reload or a printer switch is a tap on the page, and the list only
    // stands to be chosen from once it is drawn.
    restartPickCountdown();
    return;
  }

  if (tickPickCountdown()) return;

  // The weights that came in behind the first frame. Redrawn only with the
  // page really in front: rebuilding the tiles under an open detail card
  // would hold two sets of them in the pool at once for nothing.
  collectWeights();
  // The start a switch could not make because the task was busy (startWeights()),
  // made up behind the fetch branch, so for a printer that is drawn. The flag is
  // void on every fetch and when the page closes; the checks guard the same.
  if (s_weights_owed && s_scr && s_state->valid && s_state->printer_id == s_printer_id &&
      amsWeightsState() == AWS_IDLE) {
    if (startWeights()) {
      logSDf("AMSWEIGHTS: start for printer %d made up after a busy task", s_printer_id);
    }
  }
  if (s_weights_redraw && !isAmsDetailPopupOpen()) {
    s_weights_redraw = false;
    if (s_scr) redrawGrid();
  }
  quietRefreshTick();
}
