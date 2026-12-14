#include "web/pages/page_scale_rs485.h"

#include <Arduino.h>
#include <stdlib.h>

#include "hardware/scale_rs485.h"
#include "hardware/scale_rs485_capture.h"
#include "hardware/scale_state.h"
#include "web/web_access.h"

#include "lang.h"

// A step of this many grams sets off an armed capture, and it records this
// long after, unless the request says otherwise.
static constexpr long     CAPTURE_TRIGGER_G_DEFAULT = 20;
static constexpr uint32_t CAPTURE_POST_MS_DEFAULT = 3000;
static constexpr int32_t  MG_PER_G = 1000;
// What a request may ask for at most, before the driver's own limits: a
// trigger of 10 kg is beyond any cell here and still fits milligrams in an
// int32, and the capture stops after 5 s whatever is asked.
static constexpr long     CAPTURE_TRIGGER_G_MAX = 10000;
static constexpr long     CAPTURE_POST_MS_ARG_MAX = 5000;
static constexpr long     PACE_MS_ARG_MAX = 1000;
static constexpr long     PACE_N_ARG_MAX = 255;
// The capture goes out in blocks: one chunk per reading would be a packet
// each and hold the loop for seconds (see the session log route).
static constexpr size_t   CAPTURE_BLOCK_BYTES = 1400;

static const char *const NO_CELL = "No RS485 cell was found at boot";

static long argLong(WebServer &srv, const char *name, long fallback) {
  return srv.hasArg(name) ? strtol(srv.arg(name).c_str(), nullptr, 10) : fallback;
}

static bool requireCell(WebServer &srv) {
  if (rs485CellFound()) return true;
  srv.send(409, "text/plain", NO_CELL);
  return false;
}

// [t_ms, mg, stable] per reading, t relative to the trigger.
static void streamCapture(WebServer &srv) {
  srv.setContentLength(CONTENT_LENGTH_UNKNOWN);
  srv.send(200, "application/json", "");
  String block = F("{\"state\":\"");
  block += rs485CaptureStateName();
  block += F("\",\"samples\":[");
  char item[40];
  Rs485CaptureSample smp;
  for (size_t i = 0; rs485CaptureAt(i, &smp); i++) {
    snprintf(item, sizeof(item), "%s[%ld,%ld,%d]", i ? "," : "", (long)smp.t_ms, (long)smp.mg,
             smp.stable ? 1 : 0);
    block += item;
    if (block.length() < CAPTURE_BLOCK_BYTES) continue;
    srv.sendContent(block);
    block = "";
  }
  block += F("]}");
  srv.sendContent(block);
  srv.sendContent("");
}

void scaleRs485Routes(WebServer &srv) {
  // What the probe found, the last frames, the counters, the pace.
  srv.on("/api/scale/rs485", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_LOGS))) return;
    srv.send(200, "application/json", rs485CellStatusJson());
  });
  // Every register and a burst of readings again. Holds the loop for about a
  // second, which the handler shares with the cell's UART.
  srv.on("/api/scale/rs485/survey", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_LOGS))) return;
    if (!rs485CellSurvey()) {
      srv.send(409, "text/plain", NO_CELL);
      return;
    }
    srv.send(200, "application/json", rs485CellStatusJson());
  });
  // ?ms=&n= : the loop's pace for the cell until the next restart.
  srv.on("/api/scale/rs485/pace", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_LOGS))) return;
    if (!requireCell(srv)) return;
    // Clamped while still a long, so n=259 cannot wrap to 3 on the way to a
    // byte; the driver then clamps to what the loop can do.
    const long ms = constrain(argLong(srv, "ms", rs485CellSampleMs()), 0L, PACE_MS_ARG_MAX);
    const long n = constrain(argLong(srv, "n", rs485CellFilterSize()), 0L, PACE_N_ARG_MAX);
    rs485CellSetPace((uint32_t)ms, (uint8_t)n);
    resetScaleFilter();
    srv.send(200, "application/json", rs485CellStatusJson());
  });
  // ?trigger_g=&post_ms= : arm a step capture; GET fetches what it recorded.
  srv.on("/api/scale/rs485/capture", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_LOGS))) return;
    if (!requireCell(srv)) return;
    const long trigger_g =
        constrain(argLong(srv, "trigger_g", CAPTURE_TRIGGER_G_DEFAULT), 1L, CAPTURE_TRIGGER_G_MAX);
    const long post_ms = constrain(argLong(srv, "post_ms", CAPTURE_POST_MS_DEFAULT), 0L,
                                   CAPTURE_POST_MS_ARG_MAX);
    if (!rs485CaptureArm((int32_t)(trigger_g * MG_PER_G), (uint32_t)post_ms)) {
      srv.send(503, "text/plain", "No PSRAM for the capture buffer");
      return;
    }
    srv.send(200, "application/json", "{\"state\":\"armed\"}");
  });
  srv.on("/api/scale/rs485/capture", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_LOGS))) return;
    streamCapture(srv);
  });
}
