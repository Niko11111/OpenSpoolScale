#include "connection_screen.h"
#include "navigation.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"

#include <Arduino.h>
#include <lvgl.h>

#include "hardware/sd_logger.h"
#include "services/backend.h"
#include "services/ble_service.h"
#include "lang.h"
#include "theme.h"
#include "header_status.h"
#include "services/label_printer.h"
#include "ui_common.h"

#define HALF_TILE_W      222
#define HALF_TILE_H      80
#define HALF_TILE_SUB_W  (HALF_TILE_W - 16)   // the subtitle's room
#define RADIO_SYMBOL_X   20                   // either side of the middle
#define RADIO_SUB_GAP    8


void closeConnectionScreen() {
  if (scr_connection) { lv_obj_del(scr_connection); scr_connection = nullptr; }
}

// A half tile of the first row: frame and title; symbol and subtitle differ.
static lv_obj_t* halfTile(lv_obj_t* parent, int x, int y, StringID title) {
  lv_obj_t* btn = lv_btn_create(parent);
  lv_obj_set_size(btn, HALF_TILE_W, HALF_TILE_H);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_ROW), 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_ROW_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn, UI_RADIUS_ROW, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(UI_COL_ROW_PRESSED), 0);
  lv_obj_t* lbl = lv_label_create(btn);
  lv_label_set_text(lbl, T(title));
  lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_INK), 0);
  lv_obj_set_style_text_font(lbl, UI_FONT_TITLE, 0);
  lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 4);
  return btn;
}

static void tileSymbol(lv_obj_t* tile, const char* symbol, int x, lv_color_t colour,
                       const lv_font_t* font = UI_FONT_ICON) {
  lv_obj_t* ico = lv_label_create(tile);
  lv_label_set_text(ico, symbol);
  lv_obj_set_style_text_color(ico, colour, 0);
  lv_obj_set_style_text_font(ico, font, 0);
  lv_obj_align(ico, LV_ALIGN_CENTER, x, -24);
}

// One line of the subtitle, x from the tile's middle. width 0 for a text that
// fits, else it is cut with dots there.
static void tileSub(lv_obj_t* tile, const char* text, int x, int width) {
  lv_obj_t* sub = lv_label_create(tile);
  lv_label_set_text(sub, text);
  lv_obj_set_style_text_color(sub, lv_color_hex(UI_COL_CAPTION), 0);
  lv_obj_set_style_text_font(sub, UI_FONT_SMALL, 0);
  lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);
  if (width > 0) {
    lv_label_set_long_mode(sub, LV_LABEL_LONG_DOT);
    // One line high, or a long text wraps instead of being cut.
    lv_obj_set_size(sub, width, lv_font_get_line_height(UI_FONT_SMALL));
  }
  lv_obj_align(sub, LV_ALIGN_CENTER, x, 26);
}

static int smallTextWidth(const char* text) {
  return lv_txt_get_width(text, strlen(text), UI_FONT_SMALL, 0, LV_TEXT_FLAG_NONE);
}

// Both radios on one tile: the WiFi symbol by reception like the header's,
// the Bluetooth symbol green or grey, and below the network's name and the
// Bluetooth switch. A network name has up to 32 characters, so it is the one
// that gives way; the switch always reads in full.
static void radioTile(lv_obj_t* parent, int x, int y) {
  lv_obj_t* tile = halfTile(parent, x, y, STR_BTN_WIFI_SETTINGS);
  tileSymbol(tile, LV_SYMBOL_WIFI, -RADIO_SYMBOL_X, headerWifiColor());
  tileSymbol(tile, LV_SYMBOL_BLUETOOTH, RADIO_SYMBOL_X,
             lv_color_hex(bleEnabled() ? UI_COL_ACCENT : UI_COL_CAPTION));
  char bt[24];
  snprintf(bt, sizeof(bt), "|  BT %s", T(bleEnabled() ? STR_ON : STR_OFF));
  const char* name = cfg_wifi_ssid[0] ? cfg_wifi_ssid : T(STR_BTN_WIFI_NONE);
  const int bt_w = smallTextWidth(bt);
  const int room = HALF_TILE_SUB_W - bt_w - RADIO_SUB_GAP;
  const bool cut = smallTextWidth(name) > room;
  const int name_w = cut ? room : smallTextWidth(name);
  const int left = -(name_w + RADIO_SUB_GAP + bt_w) / 2;
  tileSub(tile, name, left + name_w / 2, cut ? room : 0);
  tileSub(tile, bt, left + name_w + RADIO_SUB_GAP + bt_w / 2, 0);
  lv_obj_add_event_cb(tile, [](lv_event_t* e) {
    logSD("BTN: Conn -> WiFi/Bluetooth menu");
    show_wifi_menu_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

static void printerTile(lv_obj_t* parent, int x, int y) {
  lv_obj_t* tile = halfTile(parent, x, y, STR_PRN_LABEL_PRINTER);
  tileSymbol(tile, UI_SYMBOL_PRINTER, 0, lv_color_hex(UI_COL_ACCENT), UI_FONT_ICON_OWN);
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  tileSub(tile, labelPrinterConfigured(c) ? labelPrinterProfile(c.model).name : T(STR_PRN_NONE),
          0, HALF_TILE_SUB_W);
  lv_obj_add_event_cb(tile, [](lv_event_t* e) {
    logSD("BTN: Conn -> Label printer");
    show_printer_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

void buildConnectionScreen() {
  logSD("BUILD: ConnectionScreen");
  if (sd_verbose) logSD("[verbose] buildConnectionScreen: start");
  releaseScreen(&scr_connection);
  scr_connection = buildOverlayScreen();
  buildSubHeader(scr_connection, T(STR_TILE_CONNECTION),
    [](lv_event_t *e){ logSD("BTN: Back -> Settings"); showSettingsScreen(); });

  // Three rows of 80 px tiles. The radios and the label printer share the
  // first row, which is what makes room for the fourth: the way straight into
  // the current filament manager's options, one tap shorter than through its
  // screen.
  const int BTN_W = 456, BTN_H = 80, BTN_X = 12;
  const int BTN_Y[] = { 54, 142, 230 };
  radioTile(scr_connection, BTN_X, BTN_Y[0]);
  printerTile(scr_connection, BTN_X + HALF_TILE_W + 12, BTN_Y[0]);   // 222 + 12 + 222 = 456

  lv_obj_t *btn_sp = lv_btn_create(scr_connection);
  lv_obj_set_size(btn_sp, BTN_W, BTN_H);
  lv_obj_set_pos(btn_sp, BTN_X, BTN_Y[1]);
  lv_obj_set_style_bg_color(btn_sp, lv_color_hex(UI_COL_ROW), 0);
  lv_obj_set_style_bg_color(btn_sp, lv_color_hex(UI_COL_ROW_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_sp, 10, 0);
  lv_obj_set_style_shadow_width(btn_sp, 0, 0);
  lv_obj_set_style_border_width(btn_sp, 1, 0);
  lv_obj_set_style_border_color(btn_sp, lv_color_hex(UI_COL_ROW_PRESSED), 0);
  { lv_obj_t *ico = lv_label_create(btn_sp);
    lv_label_set_text(ico, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_color(ico, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(ico, &lv_font_montserrat_ext_24, 0);
    lv_obj_align(ico, LV_ALIGN_CENTER, 0, -24);
    char buf_backend[32];
    copyT(buf_backend, sizeof(buf_backend), STR_BACKEND_TITLE);
    lv_obj_t *lbl = lv_label_create(btn_sp);
    lv_label_set_text(lbl, buf_backend);
    lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_INK), 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_ext_18, 0);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 4);
    // Shows which backend is active and where it lives, so the user does
    // not have to open the screen to find out.
    char buf_sub[80];
    const char *host = backendHost();
    snprintf(buf_sub, sizeof(buf_sub), "%s  %s",
      backendName(),
      (host && host[0]) ? host : T(STR_BTN_WIFI_NONE));
    lv_obj_t *sub = lv_label_create(btn_sp);
    lv_label_set_text(sub, buf_sub);
    lv_obj_set_style_text_color(sub, lv_color_hex(UI_COL_CAPTION), 0);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_ext_14, 0);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 26); }
  lv_obj_add_event_cb(btn_sp, [](lv_event_t *e){
    logSD("BTN: Conn -> Backend");
    show_backend_pending = true;
  }, LV_EVENT_CLICKED, NULL);

  // Straight into the active filament manager's options. The same screen the
  // "More options" button on the backend screen opens, one tap earlier; the
  // tile says which backend's options those are.
  lv_obj_t *btn_opts = lv_btn_create(scr_connection);
  lv_obj_set_size(btn_opts, BTN_W, BTN_H);
  lv_obj_set_pos(btn_opts, BTN_X, BTN_Y[2]);
  lv_obj_set_style_bg_color(btn_opts, lv_color_hex(UI_COL_ROW), 0);
  lv_obj_set_style_bg_color(btn_opts, lv_color_hex(UI_COL_ROW_PRESS_FILL), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn_opts, UI_RADIUS_ROW, 0);
  lv_obj_set_style_shadow_width(btn_opts, 0, 0);
  lv_obj_set_style_border_width(btn_opts, 1, 0);
  lv_obj_set_style_border_color(btn_opts, lv_color_hex(UI_COL_ROW_PRESSED), 0);
  { lv_obj_t *ico = lv_label_create(btn_opts);
    lv_label_set_text(ico, LV_SYMBOL_LIST);
    lv_obj_set_style_text_color(ico, lv_color_hex(UI_COL_ACCENT), 0);
    lv_obj_set_style_text_font(ico, UI_FONT_ICON, 0);
    lv_obj_align(ico, LV_ALIGN_CENTER, 0, -24);
    char buf_opts[40];
    copyT(buf_opts, sizeof(buf_opts), STR_BTN_MORE_OPTIONS);
    lv_obj_t *lbl = lv_label_create(btn_opts);
    lv_label_set_text(lbl, buf_opts);
    lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COL_INK), 0);
    lv_obj_set_style_text_font(lbl, UI_FONT_TITLE, 0);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 4);
    lv_obj_t *sub = lv_label_create(btn_opts);
    lv_label_set_text(sub, backendName());
    lv_obj_set_style_text_color(sub, lv_color_hex(UI_COL_CAPTION), 0);
    lv_obj_set_style_text_font(sub, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 26); }
  lv_obj_add_event_cb(btn_opts, [](lv_event_t *e){
    logSD("BTN: Conn -> Backend options");
    if (backendIsFilaMan())       show_filaman_options_pending  = true;
    else if (backendIsBamBuddy()) show_bambuddy_options_pending = true;
    else                          show_spoolman_options_pending = true;
  }, LV_EVENT_CLICKED, NULL);

  if (sd_verbose) logSD("[verbose] buildConnectionScreen: done");
}
