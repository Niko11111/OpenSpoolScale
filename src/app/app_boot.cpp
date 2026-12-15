#include "app_boot.h"

#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include <cstring>

#include "app_config.h"
#include "app/app_state.h"
#include "app/screenshot.h"
#include "app/setup_flow.h"
#include "hardware/display.h"
#include "hardware/display_power.h"
#include "hardware/climate_sensor.h"
#include "services/climate_store.h"
#include "hardware/fuel_gauge.h"
#include "hardware/i2c_scan.h"
#include "hardware/nfc.h"
#include "hardware/pins.h"
#include "services/user_options.h"
#include "services/nfc_reset.h"
#include "services/nfc_wake_test.h"
#include "services/sleep_cuts.h"
#include "hardware/scale.h"
#include "hardware/sd_logger.h"
#include "hardware/sound.h"
#include "services/ams_source.h"
#include "services/app_settings.h"
#include "services/app_store.h"
#include "services/backend.h"
#include "services/backend_api.h"
#include "services/breadcrumb.h"
#include "services/device_name.h"
#include "services/mdns_service.h"
#include "services/time_service.h"
#include "services/update_check.h"
#include "services/wifi_manager.h"
#include "services/wifi_known.h"
#include "ui/header_status.h"
#include "ui/main_screen.h"
#include "ui/setup_welcome_screen.h"
#include "ui/wifi_setup_screen.h"
#include "lang.h"
#include "ui/theme.h"

// ============================================================
//  WIFI CONNECTED
// ============================================================
// Everything a working connection starts. Boot calls it when the network
// answers within its ten seconds. The reconnect watchdog in appLoop() calls it
// when the network only answered later - a router still starting after a power
// cut - which used to leave the radio connected and all of this off, web
// interface and backend included, until the next restart.
void wifiOnConnected() {
  wifi_ok = true;
  Serial.printf("WiFi OK! IP: %s\n", wifiManagerLocalIP().toString().c_str());
  // Once here so the boot log names the address the user will type. The
  // loop keeps it in step from then on.
  mdnsSyncState();
  deviceNameTick();
  updateHeaderStatus();
  syncNTP();
  // The boot block and the connection line belong in the session log
  // as well, so only the housekeeping stays behind the card check.
  if (sd_available) cleanOldLogs();   // requires synced time
  writeBootBlock("Boot");
  logSDf("WiFi connected: %s | RSSI: %d dBm",
    cfg_wifi_ssid, wifiManagerRSSI());
  // Fix 2: immediate health check after WiFi connect, against whichever
  // backend is active. The URL comes from backendBaseUrl() and the label
  // from backendName(), so a log never claims the wrong product. The gate
  // is deliberately not backendIsConfigured(): FilaMan serves /health
  // without credentials, and a device missing its tokens is exactly the
  // one where this line is worth having.
  const char* backend_name = backendName();
  if (strlen(backendBaseUrl()) > 7) {   // longer than "http://"
    int code = backendGetHealthCode(backendBaseUrl(), 3000);
    sm_reachable = (code == 200);
    logSDf("%s health check: HTTP %d -> %s",
      backend_name, code, sm_reachable ? "OK" : "FAIL");
    Serial.printf("%s health: HTTP %d -> %s\n",
      backend_name, code, sm_reachable ? "OK" : "FAIL");
    // Server version, from /api/v1/info on Spoolman and /openapi.json on FilaMan
    if (sm_reachable) {
      backendAfterConnect();
      char ver[32] = "?";
      if (backendGetVersion(backendBaseUrl(), ver, sizeof(ver), 3000)) {
        logSDf("%s version: %s", backend_name, ver);
        Serial.printf("%s version: %s\n", backend_name, ver);
      }
    }
  } else {
    sm_reachable = false;
    logSDf("%s health check skipped: no host configured", backend_name);
    Serial.printf("%s health check skipped: no host configured\n", backend_name);
  }
  updateHeaderStatus();
  lv_label_set_text(lbl_spoolman_weight, T(STR_WAIT_SCAN_SM));
  lv_label_set_text(lbl_status, T(STR_WAIT_SCAN));
  lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_COL_WARN), 0);
  lv_timer_handler();

  // A spool put on the pad before the network came up was read but never
  // looked up: the NTAG branch marks a tag handled whether or not its query
  // ran, and the Bambu branch marks it queried although querySpoolman()
  // returns at once without WiFi. Forgetting both is what lifting the spool
  // off and back on does, so the next poll runs the whole lookup. At boot the
  // pad is still unread; this is for the reconnect watchdog, which on
  // 21.09.2026 brought the network at 14 s to a tag placed at 13 s - and the
  // link that followed ended in "no tag UID".
  if (tag_present) {
    logSD("WiFi: a tag is already on the pad, looking it up now");
    tagLookupForget();
  }
}

// ============================================================
//  CONNECT WIFI
// ============================================================
void wifiConnect() {
  Serial.printf("WiFi: %s\n", cfg_wifi_ssid);
  // Update status bar; may already be set from setup(), but ensure it's shown.
  if (lbl_status) {
    char wifi_buf[32];
    copyT(wifi_buf, sizeof(wifi_buf), STR_WIFI_CONNECTING_BOOT);
    lv_label_set_text(lbl_status, wifi_buf);
    lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_COL_STATUS_BLUE), 0);
    lv_timer_handler();
  }
  if (wifiManagerConnect(cfg_wifi_ssid, cfg_wifi_password, 20, 500)) {
    wifiOnConnected();
    return;
  }
  Serial.println("WiFi FAILED - continuing without Spoolman");
  logSD("WiFi connection FAILED");
  updateHeaderStatus();
  lv_label_set_text(lbl_spoolman_weight, T(STR_NO_WIFI));
  lv_label_set_text(lbl_status, T(STR_WAIT_SCAN));
  lv_obj_set_style_text_color(lbl_status, lv_color_hex(UI_COL_WARN), 0);
  lv_timer_handler();
}

// Spoolman lookup/display logic lives in ui/spoolman_lookup.cpp.

// ============================================================
//  SETUP
// ============================================================
// The PN7160 test reader (Notes, PN7160). Lines of its own, so a log says
// which chip it came from; the PN532 lines in appSetup() stay as they were.
// The boot scan ran before VEN was up and cannot have seen the chip, so the
// bus is scanned once more for the log and the status page.
static bool beginPn7160Reader() {
  i2cScanRefresh(I2C_EXT);
  logSDf("I2C_EXT scan with VEN on: %s", i2cScanLast());
  Serial.print("Looking for PN7160... ");
  uint32_t ver = 0;
  if (!nfcHardwareBegin(&I2C_EXT, hw_pins::NFC_VEN, hw_pins::NFC_IRQ, &ver)) {
    Serial.printf("ERROR! (bus: %s)\n", i2cScanLast());
    logSDf("NFC init FAILED (PN7160, bus: %s)", i2cScanLast());
    return false;
  }
  const unsigned fw_major = (ver >> 16) & 0xFF;
  const unsigned fw_minor = (ver >> 8) & 0xFF;
  Serial.printf("OK (FW %02X.%02X)\n", fw_major, fw_minor);
  logSDf("NFC ready (PN7160 FW %02X.%02X)", fw_major, fw_minor);
  return true;
}

static bool beginPn532Reader() {
  Serial.print("Looking for PN532... ");
  uint32_t ver = 0;
  if (!nfcHardwareBegin(&I2C_EXT, nfcResetPinForBoot(), hw_pins::NFC_IRQ, &ver)) {
    Serial.printf("ERROR! (bus: %s)\n", i2cScanLast());
    logSDf("NFC init FAILED (bus: %s)", i2cScanLast());
    return false;
  }
  Serial.printf("OK (FW %d.%d)\n", (ver >> 16) & 0xFF, (ver >> 8) & 0xFF);
  logSDf("NFC ready (PN532 FW %d.%d)", (ver >> 16) & 0xFF, (ver >> 8) & 0xFF);
  return true;
}

void appSetup() {
  Serial.begin(115200);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  // With the cable in a computer that does not read the port, core 3 waits
  // up to 100 ms for every line that does not fit the USB buffer; core 2
  // dropped them. At some 20 lines a pass that held the loop for 2 s, 30
  // passes a minute instead of 7400 (24.09.2026). 0 drops them again, and a
  // monitor that reads still gets everything.
  Serial.setTxTimeoutMs(0);
#endif
  // Before the startup delay: the amplifier clock pins hiss from reset
  // until something drives them.
  soundParkClockPins();
  delay(500);
  // Before anything else can leave one of its own: this reads what the
  // previous boot was doing when it stopped. writeBootBlock() prints it.
  crumbBegin();
  Serial.println("=== SpoolmanScale " FW_VERSION " ===");
  Serial.println("KDF Master: 9a759cf2c4f7caff222cb9769b41bc96");
  Serial.println("Context:    RFID-B");

  loadPrefs();

  // SD card init (early so logs can capture boot sequence)
  // Note: cleanOldLogs() is deferred until after NTP sync (in wifiConnect)
  initSD();

  // Which backend is active, plus FilaMan credentials. Runs after initSD()
  // so the line lands in the log, and well before the first backend_api call
  // in wifiConnect(). Logs only whether tokens are present, never their values.
  backendLoadSettings();
  amsSourceLoadSettings();
  // The remembered networks, read beside the stored one; after initSD() as well.
  wifiKnownBoot();
  // The inventory the phone app pushed; mounted at boot so that the first
  // lookup after power-up does not pay for it.
  appStoreInit();

  displayHardwareBegin(resetActivityTimer);
  // The palette, before anything is drawn: every UI_COL_* is read when an
  // object is made, and LVGL's default theme hangs off the display driver.
  uiThemeBegin();
  // Apply the stored brightness and arm the idle timer from a real
  // millis() reading, not from 0.
  displayPowerInit();
  screenshotBegin();

  I2C_EXT.begin(hw_pins::I2C_EXT_SDA, hw_pins::I2C_EXT_SCL, 100000);
  // A reader the last deep sleep switched off comes back before the scan.
  sleepCutsAfterBoot(I2C_EXT);

  // Who is actually out there, before anything tries to talk to a chip. Both
  // drivers report "not found" the same way whether the module is broken,
  // unpowered or wired to the wrong pin, and a failed register read comes back
  // as all ones - so a chip that is not there can look like one that is. An
  // address probe cannot be fooled, and this one line has settled more than
  // one support case that started as "the ESP is defective".
  i2cScanRefresh(I2C_EXT);
  Serial.printf("I2C_EXT scan: %s\n", i2cScanLast());
  logSDf("I2C_EXT scan: %s", i2cScanLast());
  // Before the header is built, so the first paint already has the percent
  // when a gauge is on the bus.
  fuelGaugePoll(true);

  // Build UI immediately after display init so the user sees a screen right away.
  // lbl_status shows STR_BOOTING until wifiConnect() completes
  buildUI();
  lv_timer_handler();
  updateHeaderStatus();
  // After buildUI() so the screens get their memory first, as before; the
  // silent start runs in the sound task while the delay below waits.
  soundWarmUp();

  delay(500);

  nfcResetLoad();           // before the wake handling, which asks for the verdict
  nfcWakeTestAfterBoot();   // releases pin 7 if the wake test held it
  if (nfcDetectChip(&I2C_EXT) == NFC_CHIP_PN7160) {
    nfc_ok = beginPn7160Reader();
  } else {
    nfc_ok = beginPn532Reader();
  }
  climateStoreBegin();
  // After the reader: the PN7160 start scans the bus again, and an address
  // probe between the serial number command and its answer would lose it.
  // Sends that command; the loop collects the answer.
  climateSensorPoll(true);

  // A device built without a load cell is not a device with a broken one. The
  // probe is skipped entirely rather than allowed to fail: scaleHardwareBegin()
  // spends up to three seconds on a chip that answers and will not calibrate,
  // and there is nothing here to wait for. scl_ok and scale_ready stay false,
  // which is what every consumer already asks.
  if (!g_scale_fitted) {
    Serial.println("Scale switched off in the settings, no ADC probed");
    logSD("Scale switched off in the settings, no ADC probed");
  } else {
    Serial.print("Looking for NAU7802, then HX711... ");
    if (scaleHardwareBegin(&I2C_EXT, [](){
      Serial.print(".");
      delay(100);
      lv_timer_handler();  // tick runs off millis(), see LV_TICK_CUSTOM in lv_conf.h
    })) {
      scl_ok = true;
      scale_ready = true;
      Serial.printf("OK! %s cal_factor=%.4f  zero_offset=%d\n", scaleHardwareName(),
                    cal_factor, zero_offset);
      logSDf("Scale ready (%s, cal=%.4f zero=%d)", scaleHardwareName(), cal_factor, zero_offset);
    } else {
      // Two ways to land here: the chip did not answer on 0x2A at all, or it
      // answered but never finished calibrating. scaleHardwareBegin() prints
      // which one, so this must not claim a cause of its own.
      Serial.printf("ERROR! Scale unavailable (NAU7802 on 0x%02X, HX711 on pins 5/6, bus: %s)\n",
                    I2C_ADDR_NAU7802, i2cScanLast());
      logSDf("Scale init FAILED (bus: %s)", i2cScanLast());
    }
  }

  updateHeaderStatus();
  Serial.println("Ready. Hold spool near reader...");

  // Boot logic:
  // 1. lang_set=false: language selection (always first)
  // 2. lang_set=true, first_boot=true, SSID empty: first boot welcome screen
  //    Same with an SSID the web flasher supplied during the setup
  //    (setup_resume), connecting behind the screen.
  // 3. lang_set=true, first_boot=false, SSID empty: WiFi setup
  // 4. lang_set=true, SSID set: normal start
  if (!cfg_lang_set) {
    // The language screen is the first step of the setup, not something
    // outside it. Choosing German restarts the device and lands in branch 2,
    // choosing English continues without a restart, and that path used to
    // leave the flag unset for the whole rest of the chain.
    setSetupActive(true, "boot: no language yet");
    logSetupBootState("language");
    showWelcomeScreen();
  } else if (cfg_first_boot && strlen(cfg_wifi_ssid) == 0) {
    setSetupActive(true, "boot: first boot, no SSID");
    logSetupBootState("firstboot");
    showFirstBootScreen();
  } else if (cfg_first_boot && cfg_setup_resume) {
    // The browser set the WiFi while the language screen was up, and choosing
    // the language restarted the device. The rest of the setup still has to
    // run, so the SSID alone must not count as "set up".
    setSetupActive(true, "boot: first boot, WiFi from the web flasher");
    logSetupBootState("firstboot-resume");
    showFirstBootScreen();
    lv_timer_handler();
    wifiConnect();
  } else if (strlen(cfg_wifi_ssid) == 0) {
    setSetupActive(true, "boot: no SSID");
    logSetupBootState("wifisetup");
    showWifiSetupScreen();
  } else {
    logSetupBootState("normal");
    setupForgetFresh();
    wifiConnect();
  }

  // Arm the background update check. Scheduled for every boot path, including
  // the setup screens: the check itself waits for wifi_ok, so a device that
  // only gets on the network later still picks it up without a restart.
  // Before the first check is even scheduled: the badge should be there
  // immediately, not 90 seconds later, and not at all if the check skips
  // itself because the last one was less than a day ago.
  updateCheckRestoreBadge();
  updateCheckScheduleFirstRun();
}
