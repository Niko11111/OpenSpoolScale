#include "app_settings.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <cmath>
#include <cstring>

#include "ams_assign.h"
#include "app_config.h"
#include "backend.h"
#include "cal_factor_rules.h"
#include "auto_weight_state.h"
#include "drying_config.h"
#include "lang.h"
#include "list_limits.h"
#include "device_name.h"
#include "ota_state.h"
#include "prefs_store.h"
#include "settings_registry.h"
#include "tag_field.h"
#include "tag_read_mode.h"
#include "tag_write.h"
#include "time_service.h"
#include "user_options.h"
#include "wifi_known.h"
#include "wifi_manager.h"
#include "web/web_access.h"
#include "hardware/display.h"
#include "hardware/sd_logger.h"
#include "hardware/sound.h"


void loadPrefs() {
  String ssid = prefsGetString("wifi_ssid", cfg_wifi_ssid);
  String pass = prefsGetString("wifi_pass", cfg_wifi_password);
  String ip   = prefsGetString("spoolman_ip", cfg_spoolman_ip);
  strncpy(cfg_wifi_ssid, ssid.c_str(), sizeof(cfg_wifi_ssid) - 1);
  cfg_wifi_ssid[sizeof(cfg_wifi_ssid)-1] = '\0';
  strncpy(cfg_wifi_password, pass.c_str(), sizeof(cfg_wifi_password) - 1);
  cfg_wifi_password[sizeof(cfg_wifi_password)-1] = '\0';
  strncpy(cfg_spoolman_ip, ip.c_str(), sizeof(cfg_spoolman_ip) - 1);
  cfg_spoolman_ip[sizeof(cfg_spoolman_ip)-1] = '\0';
  backendComposeBase(cfg_spoolman_base, sizeof(cfg_spoolman_base), cfg_spoolman_ip);

  cal_factor = prefsGetFloat("cal_factor", CAL_FACTOR_DEFAULT);
  // Only the impossible is repaired, not the merely unusual. A factor of zero
  // divides every weight into infinity and a device carrying one cannot be
  // used at all - it is what a calibration on an absent ADC leaves behind,
  // where tare and reading are both -1. Anything above that band is the user's
  // and stays untouched; Settings > Scale can reset it deliberately.
  if (!isfinite(cal_factor) || fabsf(cal_factor) < CAL_FACTOR_BROKEN) {
    Serial.printf("cal_factor %.6f is unusable, back to %.4f\n",
                  cal_factor, CAL_FACTOR_DEFAULT);
    cal_factor = CAL_FACTOR_DEFAULT;
    prefsPutFloat("cal_factor", cal_factor);
  }
  const float migrated_factor = calFactorFromStored(cal_factor);
  if (migrated_factor != cal_factor) {
    Serial.printf("cal_factor %.4f is the old factory value, now %.4f\n", cal_factor, migrated_factor);
    cal_factor = migrated_factor;
    prefsPutFloat("cal_factor", cal_factor);
  }
  zero_offset = prefsGetInt("zero_offset", 0);
  // No bag until one is entered. Only a value saved on the bag screen
  // survives this default: an installation that never opened that screen ran
  // on the old 50 g default and starts without a bag from 0.8.3 on, which
  // the release notes say.
  bag_weight_g = prefsGetFloat("bag_weight", 0.0f);
  // The empty threshold is not a scale reading, so it loads here rather than
  // beside the bag. A value outside the window is repaired like the other
  // persisted numbers: a corrupt cell must not turn every move into a nag.
  g_empty_threshold_g = prefsGetFloat("empty_thresh", EMPTY_THRESHOLD_DEFAULT_G);
  if (!isfinite(g_empty_threshold_g) ||
      g_empty_threshold_g < 0.0f || g_empty_threshold_g > EMPTY_THRESHOLD_MAX_G)
    g_empty_threshold_g = EMPTY_THRESHOLD_DEFAULT_G;

  spool_list_limit = (int)prefsGetUChar("list_limit", SPOOL_LIST_LIMIT_DEFAULT);
  if (spool_list_limit < 5) spool_list_limit = 5;
  if (spool_list_limit > 100) spool_list_limit = 100;
  location_list_limit = (int)prefsGetUChar("loc_limit", 30);
  if (location_list_limit < 5) location_list_limit = 5;
  if (location_list_limit > 100) location_list_limit = 100;

  bright_normal = prefsGetUChar("bright", BRIGHT_NORMAL_DEFAULT);

  webAccessLoad();
  deviceNameLoad();
  // Safe this early: displaySetUiGain() only builds its lookup tables and
  // skips the LVGL repaint until a display exists.
  displaySetUiGain((uint16_t)prefsGetUInt("ui_gain", 100));
  int dim_min = prefsGetUInt("dim_min", DIM_TIMEOUT_DEFAULT / 60000);
  int off_min = prefsGetUInt("off_min", OFF_TIMEOUT_DEFAULT / 60000);
  int sleep_min = prefsGetUInt("sleep_min", SLEEP_TIMEOUT_DEFAULT / 60000);
  dim_timeout_ms = dim_min * 60000;
  off_timeout_ms = off_min * 60000;
  sleep_timeout_ms = sleep_min * 60000;

  // Range checked, unlike the bare cast this replaces. A stored byte outside
  // the enum - a corrupt cell, or a language a newer build wrote - would index
  // a column that does not exist and read whatever follows the row.
  { const uint8_t v = prefsGetUChar("lang", LANG_EN);
    g_lang = (v < LANG_COUNT) ? (Lang)v : LANG_EN; }
  g_date_fmt = prefsGetUChar("date_fmt", 0);
  // Before anything formats a time. The zone falls back to the language read
  // one line above, so this has to come after it.
  timeZoneApply();
  cfg_lang_set = prefsGetBool("lang_set", false);
  cfg_first_boot = prefsGetBool("first_boot", true);
  cfg_setup_resume = prefsGetBool("setup_resume", false);
  last_used_mode = prefsGetUChar("lu_mode", 0);
  g_wake_on_load = prefsGetBool("wake_load", true);
  g_bat_percent = prefsGetBool("bat_pct", true);
  // Creality and Snapmaker: automatic, on or off, see tag_read_mode.h.
  tagReadModeLoad();
  g_ble_enabled = prefsGetBool("ble_on", false);
  g_ip_bar_mode = prefsGetUChar("ip_bar_mode", IP_BAR_OFF);
  // 0xFF as the default rather than TAG_FIELD_TAG, so "never chosen" can be
  // told apart from "chose extra.tag". The two behave the same until a server
  // with native tags turns up, and then only the first one is moved.
  { uint8_t v = prefsGetUChar("tag_field", 0xFF);
    g_tag_field_chosen = (v != 0xFF);
    g_tag_field = g_tag_field_chosen ? v : TAG_FIELD_TAG;
    if (g_tag_field >= TAG_FIELD_COUNT) { g_tag_field = TAG_FIELD_TAG; g_tag_field_chosen = false; } }
  // Every backend option at once, key, type and default read off the one
  // table. This used to be a run of prefsGetX(key, default) lines where those
  // three had to agree by hand - and once did not: page_config.cpp:360 still
  // describes a limit that was written under a different key with a different
  // type and was gone after the next boot.
  //
  // The four below stay written out: they belong to the sub screens, which
  // carry logic no table holds - a create assistant, a numeric window - and
  // are not in the registry yet. The switches of Spools & scale load here
  // too (whole_gram, scale_fitted, auto_weight, auto_loc_popup, auto_tare),
  // with the defaults they always had: whole grams on and a scale fitted
  // unless someone said otherwise, auto-tare per AUTO_TARE_DEFAULT.
  settingsLoadAll();

  // The card_uids switch only means anything on a list field. Clamping here
  // rather than at every use site keeps the rest of the firmware from having
  // to ask twice, and a stale "on" from before the field was switched cannot
  // leak into a write. After settingsLoadAll(), which is what loads it.
  if (!tagFieldIsList()) g_card_uids_write = false;
  // The old extra.tag switch, once. Also after settingsLoadAll(), which would
  // otherwise read the absent new key as "off" and keep it that way.
  tagCompanionMigrate();

  g_flm_bambu_tags = prefsGetBool("flm_btags", false);
  g_flm_ext_id     = prefsGetBool("flm_extid", true);
  g_ams_timer_yes = prefsGetBool("ams_tmr_yes", true);
  g_ams_window_s  = (int)prefsGetInt("ams_window", AMS_WINDOW_DEFAULT_S);
  soundLoadPrefs();
  // Three states now, where this used to be a yes/no switch. Nobody loses their
  // setting: an installation that had the question turned on comes back as
  // "ask", one that had it off as "off", and the old key is left in NVS rather
  // than deleted - a downgrade should still find it.
  g_tagwrite_mode  = prefsGetUChar("tagwr_mode",
                       prefsGetBool("tagwrite_ask", false) ? TAGWRITE_ASK
                                                           : TAGWRITE_OFF);
  if (g_tagwrite_mode > TAGWRITE_ALWAYS) g_tagwrite_mode = TAGWRITE_ASK;
  // Short key: NVS takes 15 characters and "tagmismatch_ask" is exactly at the
  // limit, which is no place to be.
  g_tagmismatch_ask = prefsGetBool("tagmism_ask", false);
  g_opt_write_weight = prefsGetBool("opt_wr_weight", false);
  g_tiger_write_weight = prefsGetUChar("tt_wr_weight", TIGER_WEIGHT_OWN);
  if (g_tiger_write_weight > TIGER_WEIGHT_ALL) g_tiger_write_weight = TIGER_WEIGHT_OWN;
  // Clamped rather than trusted: the value is persisted, and a firmware that
  // once knew a fourth format would otherwise leave one behind that this build
  // cannot write. TAG_FMT_ERASE is deliberately not offered here - erasing is
  // an answer to an unlink, not to a link.
  g_tagwrite_fmt   = prefsGetUChar("tagwrite_fmt", TAG_FMT_OPENSPOOL);
  if (g_tagwrite_fmt != TAG_FMT_ACE && g_tagwrite_fmt != TAG_FMT_TIGERTAG &&
      !TAG_FMT_IS_NDEF(g_tagwrite_fmt))
    g_tagwrite_fmt = TAG_FMT_OPENSPOOL;
  gh_prerelease = prefsGetBool("gh_prerelease", false);
  g_upd_autocheck = prefsGetBool("upd_check", true);
  g_upd_last_epoch = prefsGetUInt("upd_last", 0);

  g_dry_mode = prefsGetUChar("dry_mode", 0);
  g_dry_man_yellow = (int)prefsGetInt("dry_man_y", 30);
  g_dry_man_red = (int)prefsGetInt("dry_man_r", 90);
  g_dry_mult_sealed = prefsGetFloat("dry_mult_s", 2.0f);
  g_dry_climate = prefsGetBool(DRY_CLIMATE_KEY, false);
  char key[16];
  for (int i = 0; i < DRY_MAT_COUNT; i++) {
    snprintf(key, sizeof(key), "dry_y_%s", DRY_MAT_NAMES[i]);
    g_dry_mat_yellow[i] = (int)prefsGetInt(key, DRY_MAT_DEF_YELLOW[i]);
    snprintf(key, sizeof(key), "dry_r_%s", DRY_MAT_NAMES[i]);
    g_dry_mat_red[i] = (int)prefsGetInt(key, DRY_MAT_DEF_RED[i]);
    snprintf(key, sizeof(key), "dry_s_%s", DRY_MAT_NAMES[i]);
    g_dry_mat_sealed[i] = prefsGetBool(key, false);
  }

  Serial.printf("Prefs: SSID=%s Spoolman=%s\n", cfg_wifi_ssid, cfg_spoolman_base);
  Serial.printf("Scale: cal_factor=%.4f  zero_offset=%d  bag_weight=%.1fg\n",
    cal_factor, zero_offset, bag_weight_g);
  Serial.printf("Display: bright=%d dim=%dmin off=%dmin sleep=%dmin\n",
    bright_normal, dim_min, off_min, sleep_min);
}

void saveWifiCredentials(const char* ssid, const char* pass) {
  strncpy(cfg_wifi_ssid, ssid, sizeof(cfg_wifi_ssid) - 1);
  cfg_wifi_ssid[sizeof(cfg_wifi_ssid)-1] = '\0';
  strncpy(cfg_wifi_password, pass, sizeof(cfg_wifi_password) - 1);
  cfg_wifi_password[sizeof(cfg_wifi_password)-1] = '\0';
  prefsPutString("wifi_ssid", ssid);
  prefsPutString("wifi_pass", pass);
  wifiKnownSetPreferred(ssid, pass);
  Serial.printf("WiFi saved: SSID=%s\n", ssid);
}

bool preferConnectedNetwork(const char* ssid) {
  char on[WIFI_KNOWN_SSID_BYTES];
  wifiManagerCurrentSsid(on, sizeof(on));
  const WifiKnownList& l = wifiKnownList();
  if (!wifiCanPrefer(l, ssid, on, wifiPreferredSsid())) return false;
  const WifiKnownEntry& e = l.e[wifiKnownFind(l, ssid)];
  saveWifiCredentials(e.ssid, e.pass);
  logSDf("WiFi: %s is now the preferred network, the link stays as it is", e.ssid);
  return true;
}

void saveSpoolmanIP(const char* ip) {
  strncpy(cfg_spoolman_ip, ip, sizeof(cfg_spoolman_ip) - 1);
  cfg_spoolman_ip[sizeof(cfg_spoolman_ip)-1] = '\0';
  backendComposeBase(cfg_spoolman_base, sizeof(cfg_spoolman_base), ip);
  prefsPutString("spoolman_ip", ip);
}

void saveEmptyThreshold(float grams) {
  g_empty_threshold_g = grams;
  prefsPutFloat("empty_thresh", grams);
  Serial.printf("empty_thresh saved: %.1fg\n", grams);
}
