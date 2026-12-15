#include "ams_assign.h"

#include <Arduino.h>

#include "app/app_state.h"
#include "backend.h"
#include "filaman_api.h"
#include "hardware/sd_logger.h"
#include "load_cell.h"
#include "spoolman_actions.h"

uint8_t g_ams_mode      = AMS_OFF;
bool    g_ams_timer_yes = true;
int     g_ams_window_s  = AMS_WINDOW_DEFAULT_S;

namespace {

// What was last weighed. Copied rather than read back from sm_*, because
// those globals survive a removal by design (60 s, see NO_TAG_CLEAR_MS) and a
// second spool arriving in between would otherwise redirect the report.
struct Pending {
  bool          active           = false;
  int           spool_id         = 0;
  float         netto_g          = 0.0f;
  float         gross_g          = 0.0f;
  bool          already_reported = false;
  unsigned long noted_ms         = 0;
};

Pending s_pending;

// Start of the window the server is currently holding open, for the
// countdown. Elapsed differences only, never an absolute deadline: millis()
// wraps after 49 days and a deadline comparison would expire on the spot.
bool          s_window_open       = false;
unsigned long s_window_started_ms = 0;
int           s_window_spool_id   = 0;

}  // namespace

bool amsAskActive() {
  return backendIsFilaMan() && g_ams_mode == AMS_ASK && filamanDeviceToken()[0] != '\0';
}

void amsNoteMeasurement(int spool_id, float netto_g, float gross_g,
                        bool already_reported) {
  if (spool_id <= 0) return;
  // A reading out of the load cell's range is never reported, so no
  // question on removal is set up for it: a yes would only be refused again
  // (services/load_cell.h). Checked here, where all three weighings meet.
  if (loadCellOutOfRange(gross_g)) {
    logSDf("AMS: id=%d not noted, the reading is out of the load cell's range", spool_id);
    return;
  }
  s_pending.active           = true;
  s_pending.spool_id         = spool_id;
  s_pending.netto_g          = netto_g;
  s_pending.gross_g          = gross_g;
  s_pending.already_reported = already_reported;
  s_pending.noted_ms         = millis();
  logSDf("AMS: noted id=%d netto=%.0fg for the question on removal%s",
         spool_id, netto_g, already_reported ? "" : " (not written yet)");
}

bool  amsHasPending()            { return s_pending.active; }
bool  amsPendingAlreadyReported() { return s_pending.already_reported; }
int   amsPendingSpoolId() { return s_pending.spool_id; }
float amsPendingNetto()   { return s_pending.netto_g; }

unsigned long amsPendingAgeMs() {
  return s_pending.active ? (millis() - s_pending.noted_ms) : 0;
}

void amsDropPending() {
  s_pending = Pending();
}

bool amsWindowOpen() {
  if (!s_window_open) return false;
  if ((millis() - s_window_started_ms) / 1000 >= (unsigned long)g_ams_window_s) {
    s_window_open = false;
    return false;
  }
  return true;
}

int amsWindowRemainingS() {
  if (!amsWindowOpen()) return 0;
  const unsigned long elapsed_s = (millis() - s_window_started_ms) / 1000;
  return g_ams_window_s - (int)elapsed_s;
}

unsigned long amsWindowRemainingMs() {
  if (!amsWindowOpen()) return 0;
  const unsigned long total   = (unsigned long)g_ams_window_s * 1000UL;
  const unsigned long elapsed = millis() - s_window_started_ms;
  return elapsed >= total ? 0 : total - elapsed;
}

int amsWindowSpoolId() {
  return amsWindowOpen() ? s_window_spool_id : 0;
}

// Long enough for a double tap to finish after the report has gone out (the
// second tap lands as soon as the loop runs LVGL again), short against a
// window of tens of seconds.
#define AMS_WINDOW_TAP_GRACE_MS  1500UL

bool amsWindowJustOpened() {
  return amsWindowOpen() && (millis() - s_window_started_ms) < AMS_WINDOW_TAP_GRACE_MS;
}

void amsWindowEnd(const char* why) {
  if (!amsWindowOpen()) return;
  logSDf("AMS: countdown for id=%d ended (%s), FilaMan keeps its own timer",
         s_window_spool_id, why);
  s_window_open = false;
}

int amsWriteEnabled(bool enabled) {
  const int id = filamanDeviceId();
  if (id <= 0) return FILAMAN_NO_DEVICE_TOKEN;
  return filamanSetDeviceAutoAssign(backendBaseUrl(), filamanApiKey(), id, &enabled, nullptr);
}

int amsWriteWindow(int seconds) {
  if (seconds < AMS_WINDOW_MIN_S) seconds = AMS_WINDOW_MIN_S;
  if (seconds > AMS_WINDOW_MAX_S) seconds = AMS_WINDOW_MAX_S;
  const int id = filamanDeviceId();
  if (id <= 0) return FILAMAN_NO_DEVICE_TOKEN;
  int code = filamanSetDeviceAutoAssign(backendBaseUrl(), filamanApiKey(), id,
                                        nullptr, &seconds);
  if (code == 200) g_ams_window_s = seconds;
  return code;
}

int amsReadServer(bool* out_enabled) {
  const int id = filamanDeviceId();
  if (id <= 0) return FILAMAN_NO_DEVICE_TOKEN;
  int window = g_ams_window_s;
  int code = filamanGetDeviceAutoAssign(backendBaseUrl(), filamanApiKey(), id,
                                        out_enabled, &window);
  if (code == 200) g_ams_window_s = window;
  return code;
}

bool amsCommitWithWindow() {
  if (!s_pending.active) return false;

  const int   spool_id = s_pending.spool_id;
  const float gross    = s_pending.gross_g;
  const float netto    = s_pending.netto_g;
  const bool  written  = s_pending.already_reported;
  amsDropPending();

  // Before the window is armed, which is a request of its own. The noted
  // reading is checked rather than the pad, which is empty again by now;
  // a note is not taken out of range, but the cell may have been set smaller
  // since (services/load_cell.h).
  if (!loadCellMayWrite(gross, "AMS report")) return false;

  int code = amsWriteEnabled(true);
  if (code != 200) {
    // Without the flag the report would land as an ordinary weighing and
    // nothing would be assigned. Sending it anyway would either book a
    // pointless duplicate or write a weight nobody asked for.
    logSDf("AMS: could not arm the window for id=%d, HTTP %d - nothing sent",
           spool_id, code);
    return false;
  }

  int rc;
  if (!written && sm_found && sm_id == spool_id) {
    // Nothing has been written for this spool yet, and the screen still shows
    // it. patchSpoolmanWeight() reaches the same endpoint but also pulls the
    // weight, percentage and date on the main screen along, which matters
    // here: without auto weighing the display would otherwise keep showing
    // the old value right after a new one was written.
    rc = patchSpoolmanWeight(netto);
  } else {
    // Either the value is already in FilaMan and has to go out a second time
    // because the window opens nowhere else, or the display has moved on to
    // another spool and must not be touched.
    rc = filamanReportWeight(backendBaseUrl(), filamanDeviceToken(),
                             spool_id, nullptr, gross);
  }

  // Closed again immediately: the driver holds its own countdown, so this
  // does not shorten the window, it only stops the next weighing from
  // opening one by itself. Back to what the mode says rather than to false:
  // the AMS button on a device without a load cell commits in every mode,
  // and under "always" the flag is meant to stay up.
  int off = amsWriteEnabled(g_ams_mode == AMS_ALWAYS);
  if (off != 200) {
    logSDf("AMS: WARNING could not clear auto_assign_enabled, HTTP %d", off);
  }

  if (rc != 200) {
    logSDf("AMS: re-report for id=%d failed, HTTP %d - no window", spool_id, rc);
    return false;
  }

  s_window_open       = true;
  s_window_started_ms = millis();
  s_window_spool_id   = spool_id;
  logSDf("AMS: window opened for id=%d, %d s (%.0fg %s)",
         spool_id, g_ams_window_s, gross,
         written ? "booked a second time" : "written for the first time");
  return true;
}

void amsBootReconcile() {
  // Every mode but "always" can leave the flag standing: ask raises it for a
  // commit, and so does the AMS button on a scale without a load cell, which
  // commits under "off" as well. Only "always" means it to stay up.
  if (!backendIsFilaMan() || g_ams_mode == AMS_ALWAYS) return;
  if (filamanDeviceId() <= 0 || filamanApiKey()[0] == '\0') return;
  int code = amsWriteEnabled(false);
  if (code == 200) {
    logSD("AMS: auto_assign_enabled cleared on boot");
  } else {
    logSDf("AMS: boot reconcile failed, HTTP %d", code);
  }
}
