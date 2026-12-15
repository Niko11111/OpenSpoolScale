// The landing page. It used to be the firmware upload, which meant browsing
// the device address dropped the visitor straight into a file picker with no
// way to reach anything else.
#include "web/web_pages.h"

#include <Arduino.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "app_config.h"
#include "hardware/climate_sensor.h"
#include "hardware/i2c_scan.h"
#include "hardware/nfc.h"
#include "hardware/sd_logger.h"
#include "services/backend.h"
#include "services/device_name.h"
#include "services/diagnostics.h"
#include "services/mdns_service.h"
#include "services/partition_layout.h"
#include "hardware/flash_log.h"
#include "services/wifi_manager.h"
#include "services/user_options.h"
#include "ui/weight_format.h"
#include "web/web_access.h"
#include "web/web_battery.h"
#include "web/web_climate.h"
#include "web/web_drift.h"
#include "web/web_shell.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

static const char* label() { return T(STR_W_NAV_STATUS); }


static String uptimeStr() {
  uint32_t s = millis() / 1000UL;
  uint32_t d = s / 86400UL; s %= 86400UL;
  uint32_t h = s / 3600UL;  s %= 3600UL;
  uint32_t m = s / 60UL;
  char b[32];
  if (d)      snprintf(b, sizeof(b), "%lud %luh %lum", (unsigned long)d, (unsigned long)h, (unsigned long)m);
  else if (h) snprintf(b, sizeof(b), "%luh %lum", (unsigned long)h, (unsigned long)m);
  else        snprintf(b, sizeof(b), "%lum", (unsigned long)m);
  return String(b);
}

static const char* rssiWord(int r) {
  if (r >= SIGNAL_BARS_4_DBM) return "excellent";
  if (r >= SIGNAL_BARS_3_DBM) return "good";
  if (r >= SIGNAL_BARS_2_DBM) return "fair";
  return "weak";
}

// The climate sensor as it stands: null without one, otherwise its address,
// serial number and the latest reading with its age in seconds. Raw values
// with two decimals, for comparing against a reference hygrometer.
static String climateJson() {
  if (!climateSensorPresent()) return F("null");
  char b[160];
  ClimateReading r;
  if (climateSensorReading(&r)) {
    snprintf(b, sizeof(b),
             "{\"addr\":\"0x%02X\",\"serial\":\"%08lX\",\"t\":%.2f,\"rh\":%.2f,\"age\":%lu}",
             climateSensorAddress(), (unsigned long)climateSensorSerial(),
             r.temp_c, r.rh_pct, (unsigned long)((millis() - r.at_ms) / 1000UL));
  } else {
    snprintf(b, sizeof(b), "{\"addr\":\"0x%02X\",\"serial\":\"%08lX\"}",
             climateSensorAddress(), (unsigned long)climateSensorSerial());
  }
  return String(b);
}

static String statusJson() {
  String j = "{";
  j += "\"version\":\"" + jsonEsc(FW_VERSION) + "\"";
  j += ",\"uptime\":\"" + uptimeStr() + "\"";
  j += ",\"wifi\":" + String(wifi_ok ? "true" : "false");
  j += ",\"ssid\":\"" + jsonEsc(cfg_wifi_ssid) + "\"";
  if (wifi_ok) {
    const int r = wifiManagerRSSI();
    j += ",\"rssi\":" + String(r);
    j += ",\"rssiWord\":\"" + String(rssiWord(r)) + "\"";
    j += ",\"ip\":\"" + wifiManagerLocalIP().toString() + "\"";
    j += ",\"name\":\"" + jsonEsc(deviceFqdn()) + "\"";
    j += ",\"gw\":\"" + wifiManagerGatewayIP().toString() + "\"";
    j += ",\"dns\":\"" + wifiManagerDNSIP().toString() + "\"";
  }
  j += ",\"backend\":\"" + jsonEsc(backendName()) + "\"";
  j += ",\"backendUrl\":\"" + jsonEsc(backendBaseUrl()) + "\"";
  j += ",\"backendOk\":" + String(sm_reachable ? "true" : "false");
  // Whether one is fitted at all comes first: without it a false "scale"
  // reads as a fault on a device that was built without one on purpose.
  j += ",\"scaleFitted\":" + String(g_scale_fitted ? "true" : "false");
  j += ",\"scale\":" + String(scl_ok ? "true" : "false");
  j += ",\"scaleReady\":" + String(scale_ready ? "true" : "false");
  {
    // Read straight out of the loop task, which is also the task that
    // serves this request - handleOtaServerClient() runs from appLoop(),
    // so the value cannot be torn.
    char w[24];
    fmtG(w, sizeof(w), scale_weight_g);
    j += ",\"weight\":\"" + jsonEsc(w) + "\"";
  }
  j += ",\"nfc\":" + String(nfc_ok ? "true" : "false");
  j += ",\"nfc_chip\":\"" + String(nfcChipName()) + "\"";
  j += ",\"i2c\":\"" + jsonEsc(i2cScanLast()) + "\"";
  j += ",\"climate\":" + climateJson();
  j += ",\"battery\":" + webBatteryJson();
  {
    // Two forms on purpose. "diag" is the code, always English, for whoever is
    // reading a paste of this JSON in a support thread; "diagText" is what the
    // row on the page says, in the language the device is set to.
    const DiagCode dc = diagnosticsCurrent();
    j += ",\"diag\":\"" + jsonEsc(diagName(dc)) + "\"";
    j += ",\"diagText\":\"" +
         jsonEsc(dc == DIAG_NONE ? T(STR_W_S_DIAG_OK) : T(diagTitleString(dc))) + "\"";
  }
  j += ",\"sd\":" + String(sd_available ? "true" : "false");
  j += ",\"scans\":" + String(scan_count);
  j += ",\"config\":" + String(webConfigEnabled() ? "true" : "false");
  j += ",\"maint\":" + String(webMaintenanceEnabled() ? "true" : "false");
  j += ",\"creds\":" + String((backendIsFilaMan()||backendIsBamBuddy()) ? "true" : "false");
  j += ",\"filaman\":" + String(backendIsFilaMan() ? "true" : "false");
  j += ",\"fmKey\":" + String(filamanApiKey()[0] ? "true" : "false");
  j += ",\"fmToken\":" + String(filamanDeviceToken()[0] ? "true" : "false");
  j += "}";
  return j;
}

// A pill rather than the word on its own: state reads as a shape before it
// reads as text, which is what a status page is for.
static String pill(bool good, int good_id, int bad_id, bool warn_when_bad = false) {
  String s = F("<span class='pill ");
  s += good ? F("ok'>") : (warn_when_bad ? F("wr'>") : F("bd'>"));
  s += T(good ? good_id : bad_id);
  s += F("</span>");
  return s;
}

static String row(const String &k, const String &v, bool mono = false) {
  String s = F("<div class='row'><span class='k'>");
  s += k;
  s += mono ? F("</span><span class='v mono'>") : F("</span><span class='v'>");
  s += v;
  s += F("</span></div>");
  return s;
}

// The backend's name and a link to its own web interface, in a new tab. The
// page shows the address in the next row already, so the link adds nothing a
// visitor could not read here.
static String backendNameWithLink() {
  String s = htmlEsc(backendName());
  char url[160];
  if (!backendWebUiUrl(url, sizeof(url))) return s;
  s += F(" &middot; <a class='go' href='");
  s += htmlEsc(url);
  s += F("' target='_blank' rel='noopener'>");
  s += T(STR_W_OPEN);
  s += F(" &#8599;</a>");
  return s;
}

static String uptimeText() {
  uint32_t s = millis() / 1000UL;
  uint32_t d = s / 86400UL; s %= 86400UL;
  uint32_t h = s / 3600UL;  s %= 3600UL;
  uint32_t m = s / 60UL;
  char b[40];
  if (d)      snprintf(b, sizeof(b), "%lu d %lu h", (unsigned long)d, (unsigned long)h);
  else if (h) snprintf(b, sizeof(b), "%lu h %lu min", (unsigned long)h, (unsigned long)m);
  else        snprintf(b, sizeof(b), "%lu min", (unsigned long)m);
  return String(b);
}

// Four bars instead of a number nobody converts in their head. The number is
// still there, quietly, for whoever wants it.
static String signalBars() {
  const int r = wifiManagerRSSI();
  const int bars = (r >= SIGNAL_BARS_4_DBM) ? 4 : (r >= SIGNAL_BARS_3_DBM) ? 3
                 : (r >= SIGNAL_BARS_2_DBM) ? 2 : 1;
  String s = F("<span class='sig'>");
  for (int i = 1; i <= 4; i++) {
    s += F("<i style='background:");
    s += (i <= bars) ? (bars >= 3 ? F("var(--accent)") : F("var(--warn)")) : F("var(--ink-4)");
    s += F("'></i>");
  }
  s += F("</span><em>");
  s += String(r);
  s += F(" dBm</em>");
  return s;
}

static String body() {
  String h;
  h.reserve(7400);
  // Two columns at every width above a phone. Three made the cards 277 px
  // wide: the I2C row and the backend address broke over two lines, and the
  // hardware card stood twice as tall as its neighbours.
  h += F("<div class='grid'>");

  // ---- network ----------------------------------------------------------
  h += F("<div class='card'><h2>");
  h += T(STR_W_C_NETWORK);
  h += F("</h2><div class='rows'>");
  if (wifi_ok) {
    h += row(T(STR_W_R_WIFI), htmlEsc(cfg_wifi_ssid) + signalBars());
    h += row(T(STR_W_R_ADDRESS), wifiManagerLocalIP().toString(), true);
    // Both names when both apply: the DNS name is the one the network
    // serves, the mDNS name the one that works without it.
    if (deviceDomain()[0] || mdnsRunning()) h += row(T(STR_W_R_NAME), deviceFqdn(), true);
    if (deviceDomain()[0] && mdnsRunning()) {
      char m[DEVICE_FQDN_MAX + 1];
      deviceMdnsName(m, sizeof(m));
      h += row(T(STR_W_R_MDNS), m, true);
    }
    h += row(T(STR_W_R_GATEWAY), wifiManagerGatewayIP().toString(), true);
  } else {
    h += row(T(STR_W_R_WIFI), String(F("<span class='pill bd'>")) + T(STR_W_S_NOWIFI) + "</span>");
  }
  // With the network, not the hardware: it is how long this connection has
  // been standing, and it fills a card that had four rows beside eight.
  h += row(T(STR_W_R_UPTIME), uptimeText());
  h += F("</div></div>");

  // ---- hardware ---------------------------------------------------------
  h += F("<div class='card'><h2>");
  h += T(STR_W_C_HARDWARE);
  h += F("</h2><div class='rows'>");
  if (!g_scale_fitted) {
    // No pill. A pill is a verdict on something that should be working, and
    // there is nothing here to work - so this is quiet text on --ink-soft,
    // the same voice the page uses elsewhere for an aside. The weight row
    // goes with it: there is no number to keep current.
    String v = F("<em>");
    v += T(STR_W_S_SCALE_OFF);
    v += F("</em>");
    h += row(T(STR_W_R_SCALE), v);
  } else {
    h += row(T(STR_W_R_SCALE), pill(scl_ok, STR_W_S_READY, STR_W_S_MISSING));
    // Server rendered once so the page is right before any script runs,
    // then kept current by the poll below.
    char w[24];
    if (scale_ready) fmtG(w, sizeof(w), scale_weight_g);
    else             strncpy(w, "---", sizeof(w));
    h += F("<div class='row'><span class='k'>");
    h += T(STR_W_R_WEIGHT);
    h += F("</span><span class='v' id='wt'>");
    h += w;
    h += F("</span></div>");
  }
  // The room climate in one line; its curves live on the drying page.
  h += webClimateStatusRow();
  h += row(T(STR_W_R_NFC),   pill(nfc_ok, STR_W_S_READY, STR_W_S_MISSING));
  // What answers on the external bus, in the words the boot log uses. Both
  // rows above say "missing" for a chip that is broken, unpowered or wired to
  // the wrong pin; this one says whether anything is there at all.
  {
    h += F("<div class='row'><span class='k'>");
    h += T(STR_W_R_I2C);
    h += F("</span><span class='v mono' id='i2c'>");
    h += i2cScanLast();
    h += F("</span></div>");
  }
  // What the device would say to its owner if they were standing in front of
  // it. Support runs through this page as often as through the panel, and a
  // screenshot of it should carry the finding rather than only the symptoms
  // that led to it.
  {
    const DiagCode dc = diagnosticsCurrent();
    h += F("<div class='row'><span class='k'>");
    h += T(STR_W_R_DIAG);
    h += F("</span><span class='v' id='diag'>");
    h += (dc == DIAG_NONE) ? String(T(STR_W_S_DIAG_OK)) : String(T(diagTitleString(dc)));
    h += F("</span></div>");
  }
  // The rescan holds the I2C bus for a moment, so it sits behind the config
  // gate now; the button is only offered where the request would get through.
  if (webGateOpen(GATE_CONFIG)) {
    h += F("<button class='quiet' id='i2cbtn' data-ic='re'>");
    h += T(STR_W_RESCAN);
    h += F("</button>");
  }
  h += F("</div></div>");

  // ---- storage ----------------------------------------------------------
  // The SD card and the flash, in plain words: whether this device still runs
  // on the old partition table. A card of its own so the hardware card is no
  // longer twice as tall as the network card beside it.
  h += F("<div class='card'><h2>");
  h += T(STR_W_C_STORAGE);
  h += F("</h2><div class='rows'>");
  h += row(T(STR_W_R_SD),    pill(sd_available, STR_W_S_READY, STR_W_S_MISSING, true));
  {
    const PartitionLayout &pl = partitionLayout();
    char a[64], b[16], c[16];
    // The pill alone: the slot size stands in the firmware row right below.
    h += row(T(STR_W_R_LAYOUT), pill(pl.current, STR_W_S_LAYOUT_NEW, STR_W_S_LAYOUT_OLD, true));
    snprintf(b, sizeof(b), "%.1f", pl.app_used_bytes / 1048576.0);
    snprintf(c, sizeof(c), "%.1f", pl.app_slot_bytes / 1048576.0);
    snprintf(a, sizeof(a), T(STR_W_S_MB_OF), b, c);
    h += row(T(STR_W_R_FIRMWARE), htmlEsc(a));
    if (pl.data_bytes && flashLogAvailable()) {
      // What the log uses of the whole area. Its own capacity (0.5 MB) read
      // as the size of the data area, which is 3.9 MB on the current table.
      snprintf(b, sizeof(b), "%.1f", flashLogUsedBytes() / 1048576.0);
      snprintf(c, sizeof(c), "%.1f", pl.data_bytes / 1048576.0);
      snprintf(a, sizeof(a), T(STR_W_S_MB_OF), b, c);
      h += row(T(STR_W_R_DATA_AREA), htmlEsc(a));
    } else if (pl.data_bytes) {
      snprintf(b, sizeof(b), "%.1f", pl.data_bytes / 1048576.0);
      snprintf(a, sizeof(a), T(STR_W_S_DATA_UNUSED), b);
      h += row(T(STR_W_R_DATA_AREA), htmlEsc(a));
    } else {
      h += row(T(STR_W_R_DATA_AREA), htmlEsc(T(STR_W_S_NONE)));
    }
    h += row(T(STR_W_R_COREDUMP), pill(pl.has_coredump, STR_W_S_YES, STR_W_S_NO));
    if (!pl.current && FLASHER_HAS_CURRENT_LAYOUT) {
      // A block of its own with air around it: inline, it sat on the last row.
      h += F("<p class='hint' style='margin:14px 0 18px;line-height:1.6'>");
      h += T(STR_W_S_LAYOUT_OLD_HINT);
      h += F(" <a href='" FLASHER_URL "' target='_blank' rel='noopener' style='color:var(--accent)'>");
      h += T(STR_PART_HINT_QR);
      h += F(" &#8599;</a></p>");
    }
  }
  h += F("</div></div>");

  // ---- inventory --------------------------------------------------------
  h += F("<div class='card'><h2>");
  h += T(STR_W_C_INVENTORY);
  h += F("</h2><div class='rows'>");
  h += row(T(STR_W_R_BACKEND), backendNameWithLink());
  h += row(T(STR_W_R_ADDRESS), htmlEsc(backendBaseUrl()), true);
  h += row(T(STR_W_R_REACHABLE), pill(sm_reachable, STR_W_S_YES, STR_W_S_NO));
  h += row(T(STR_W_R_SCANS), String(scan_count));
  h += F("</div></div>");

  // ---- battery ----------------------------------------------------------
  // Only with a fuel gauge. It takes the left half of the row below the four
  // cards above, and the access card the right half; without one the access
  // card spans the row alone.
  const String battery = webBatteryCard();
  h += battery;

  // ---- access -----------------------------------------------------------
  // Not a second navigation - the tabs already do that. This says which
  // sections are actually being served, which the tabs cannot show.
  h += battery.length() ? F("<div class='card'><h2>") : F("<div class='card wide'><h2>");
  h += T(STR_W_C_ACCESS);
  h += F("</h2><div class='rows'>");
  h += row(T(STR_W_NAV_SETTINGS), pill(webConfigEnabled(), STR_W_S_ON, STR_W_S_OFF, true));
  // Named for what it opens. "Device" said nothing about firmware, logs and
  // tags being behind this one switch.
  h += row(T(STR_W_R_MAINT_GATE), pill(webMaintenanceEnabled(), STR_W_S_ON, STR_W_S_OFF, true));
  h += row(T(STR_W_R_PASSWORD),   pill(webHasPassword(), STR_W_S_SET, STR_W_S_NOTSET, true));
  h += F("</div><p class='note'>");
  h += T(STR_W_ACCESS_NOTE);
  h += F(" <b>");
  h += T(STR_W_OFF_PATH);
  h += F("</b>.</p>");
  if (!webHasPassword()) {
    // Said where the switches are shown, because that is the moment someone
    // turns a writing gate on and should know what it opens.
    h += F("<p class='note'>");
    h += T(STR_W_PASS_NOTE);
    h += F(" <b>");
    h += T(STR_W_OFF_PATH);
    h += F("</b>.</p>");
  }
  h += F("</div>");

  // ---- device -----------------------------------------------------------
  h += F("<div class='card wide'><h2>");
  h += T(STR_W_C_DEVICE);
  h += F("</h2><button class='quiet' onclick='doRestart()' data-ic='pw'>");
  h += T(STR_W_RESTART);
  h += F("</button><p class='note'>");
  h += T(STR_W_RESTART_NOTE);
  h += F("</p></div>");

  // The zero drift: the auto-tare corrections as a chart, the support aid for
  // a cell that wanders. Its own wide card at the end of the grid.
  h += webDriftCard();

  h += F("</div>");

  h += webShellRestartUi();

  // Two seconds, and only while the tab is in front. A status page left
  // open in a background tab would otherwise poll the scale all day for
  // nobody. Names are prefixed so nothing collides with the restart
  // overlay above - a duplicate const kills both blocks at parse time.
  h += F("<script>"
         "function wtTick(){if(document.hidden)return;"
         "fetch('/status.json',{cache:'no-store'}).then(r=>r.json()).then(d=>{"
         "const e=document.getElementById('wt');"
         "if(e)e.textContent=d.scaleReady?d.weight:'---';"
         "const q=document.getElementById('i2c');"
         "if(q&&d.i2c)q.textContent=d.i2c;"
         "const g=document.getElementById('diag');"
         "if(g&&d.diagText)g.textContent=d.diagText;"
         "}).catch(()=>{});}"
         "setInterval(wtTick,2000);"
         "document.addEventListener('visibilitychange',wtTick);"
         "const i2cB=document.getElementById('i2cbtn');"
         "if(i2cB)i2cB.addEventListener('click',()=>{"
         "i2cB.disabled=true;"
         "fetch('/api/i2cscan',{method:'POST',cache:'no-store'})"
         ".then(r=>r.json()).then(d=>{"
         "const e=document.getElementById('i2c');"
         "if(e)e.textContent=d.i2c;"
         "}).catch(()=>{}).then(()=>{i2cB.disabled=false;});"
         "});"
         "</script>");
  return h;
}

static void routes(WebServer &srv) {
  // Restarting is not destructive - settings live in NVS - but it is still a
  // remote action, so it sits behind a gate rather than being exposed
  // whenever the landing page is reachable.
  srv.on("/api/restart", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_C_DEVICE))) return;
    logSD("Reboot: requested from web UI");
    srv.send(200, "application/json", "{\"ok\":true}");
    delay(400);            // let the response actually leave before the reset
    ESP.restart();
  });

  // Probing 112 addresses costs about 10 ms of bus time that the reader and
  // the ADC have to wait through, so it happens when someone asks rather than
  // on every poll of the page. It runs in the loop task - the same task that
  // owns I2C_EXT - because handleOtaServerClient() is called from appLoop().
  srv.on("/api/i2cscan", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_STATUS))) return;
    i2cScanRefresh(I2C_EXT);
    logSDf("I2C_EXT rescan: %s", i2cScanLast());
    // The chip in the header follows a sensor that came or went.
    if (climateSensorPoll(true)) header_redraw_pending = true;
    srv.send(200, "application/json",
             String("{\"i2c\":\"") + jsonEsc(i2cScanLast()) + "\"}");
  });

  // Polled by the restart overlay, which needs an answer the moment the
  // device is back. Kept as JSON rather than folded into the page.
  srv.on("/status.json", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_OPEN, T(STR_W_NAV_STATUS))) return;
    srv.send(200, "application/json", statusJson());
  });

}

extern const WebPage PAGE_STATUS;
const WebPage PAGE_STATUS = {
  "/", label, GATE_OPEN, nullptr,
  body, routes
};
