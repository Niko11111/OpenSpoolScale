#include "wifi_menu_screen.h"
#include "navigation.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"

#include <Arduino.h>
#include <lvgl.h>

#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/wifi_manager.h"
#include "ui_common.h"
#include "wifi_info.h"
#include "wifi_setup_screen.h"
#include "wifi_saved_screen.h"
#include "services/ble_service.h"
#include "services/wifi_known.h"

// Four rows without scrolling: the option list has 251 px inside its padding,
// 4 x 58 and three gaps of 6 take 250. A row of makeListBtn() has 64.
#define WIFI_MENU_ROW_H 58

// The address is read when the row is built. The menu is rebuilt on every
// entry and the status screen behind it refreshes itself, so no timer here;
// the Connection tile used to carry one for exactly this text.
static void wifiIpText(char *buf, size_t n) {
  if (wifi_ok && wifiManagerIsConnected()) {
    IPAddress ip = wifiManagerLocalIP();
    if (ip != IPAddress(0, 0, 0, 0)) {
      snprintf(buf, n, "%s  \xE2\x80\xA2  %d dBm", ip.toString().c_str(), (int)wifiManagerRSSI());
      return;
    }
  }
  snprintf(buf, n, "%s", T(STR_BTN_WIFI_STATUS_SUB));
}

// The count the "Saved networks" row shows. A network joined on the setup
// screen is remembered only once the watchdog runs again, which it does not
// while the connecting screen is up, so the menu is often built a moment
// before the list grows.
static int s_shown_known = -1;

void closeWifiMenuScreen() {
  if (scr_wifi_menu) { lv_obj_del(scr_wifi_menu); scr_wifi_menu = nullptr; }
}

void buildWifiMenuScreen() {
  logSD("BUILD: WifiMenuScreen");
  releaseScreen(&scr_wifi_menu);
  scr_wifi_menu = buildOverlayScreen();
  buildSubHeader(scr_wifi_menu, T(STR_BTN_WIFI_SETTINGS),
    [](lv_event_t *e){
      logSD("BTN: Back -> Connection");
      // Deferred: the Connection screen is rebuilt, and not from inside the
      // callback of the screen it replaces.
      show_connection_from_spoolman_pending = true;
    });

  lv_obj_t *list = buildOptionList(scr_wifi_menu);

  { char buf_t[40]; copyT(buf_t, sizeof(buf_t), STR_WIFI_TITLE);
    char buf_s[40];
    if (cfg_wifi_ssid[0]) snprintf(buf_s, sizeof(buf_s), "%s", cfg_wifi_ssid);
    else copyT(buf_s, sizeof(buf_s), STR_BTN_WIFI_NONE);
    lv_obj_t *btn = makeListBtn(list, LV_SYMBOL_WIFI, buf_t, buf_s);
    // The same direct call the Connection tile made before: the setup screen
    // hides the overlays and releases its own instance, nothing blocks.
    lv_obj_add_event_cb(btn, [](lv_event_t *e){
      logSD("BTN: WifiMenu -> WifiSetup");
      showWifiSetupScreen();
    }, LV_EVENT_CLICKED, NULL); }

  { char buf_t[40]; copyT(buf_t, sizeof(buf_t), STR_BTN_WIFI_STATUS);
    char buf_s[40]; wifiIpText(buf_s, sizeof(buf_s));
    lv_obj_t *btn = makeListBtn(list, LV_SYMBOL_GPS, buf_t, buf_s);
    lv_obj_add_event_cb(btn, [](lv_event_t *e){
      logSD("BTN: WifiMenu -> WiFi Status");
      showWifiStatusScreen();
    }, LV_EVENT_CLICKED, NULL); }

  { char buf_s[40];
    s_shown_known = wifiKnownList().n;
    snprintf(buf_s, sizeof(buf_s), T(STR_WIFI_SAVED_COUNT), s_shown_known);
    lv_obj_t *btn = makeListBtn(list, LV_SYMBOL_LIST, T(STR_WIFI_SAVED_TITLE), buf_s);
    lv_obj_add_event_cb(btn, [](lv_event_t *e){
      logSD("BTN: WifiMenu -> Saved networks");
      showWifiSavedScreen();
    }, LV_EVENT_CLICKED, NULL); }

  { lv_obj_t *btn = makeListBtn(list, LV_SYMBOL_BLUETOOTH, T(STR_BT_TITLE),
                                T(STR_BT_SWITCH_SUB), bleEnabled());
    setListBtnState(btn, bleEnabled());
    lv_obj_add_event_cb(btn, [](lv_event_t *e){
      logSD("BTN: WifiMenu -> Bluetooth");
      show_bluetooth_pending = true;
    }, LV_EVENT_CLICKED, NULL); }

  for (uint32_t i = 0; i < lv_obj_get_child_cnt(list); i++)
    lv_obj_set_height(lv_obj_get_child(list, i), WIFI_MENU_ROW_H);
}

void wifiMenuScreenTick() {
  if (!scr_wifi_menu || lv_obj_has_flag(scr_wifi_menu, LV_OBJ_FLAG_HIDDEN)) return;
  if (wifiKnownList().n == s_shown_known) return;
  // Built again on the loop, which also brings the address row up to date.
  show_wifi_menu_pending = true;
}
