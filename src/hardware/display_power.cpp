#include "display_power.h"
#include "app/app_state.h"

#include <Arduino.h>
#include <esp_sleep.h>
#include <math.h>
#include "services/nfc_wake_test.h"
#include "services/sleep_cuts.h"
#include "services/user_options.h"

#include "app_config.h"
#include "display.h"
#include "sd_logger.h"
#include "sound.h"


static unsigned long last_activity_ms = 0;
// Deep sleep asked for over the web (the NFC wake test), taken on the next pass.
static bool sleep_now = false;
static bool is_dimmed = false;
static bool is_off = false;

void displayPowerInit() {
  last_activity_ms = millis();
  is_dimmed = false;
  is_off = false;
  // loadPrefs() has already restored bright_normal from NVS by this point;
  // nothing else pushed it to the hardware, so the saved level only took
  // effect after the first dim/wake cycle.
  displaySetBrightness((uint8_t)bright_normal);
}

bool displayIdleFor(uint32_t ms) {
  return is_dimmed && (millis() - last_activity_ms) >= ms;
}

bool displayIsOff() { return is_off; }

void resetActivityTimer() {
  last_activity_ms = millis();
  if (is_off) {
    displayBacklightOn((uint8_t)bright_normal);
  } else if (is_dimmed) {
    displaySetBrightness((uint8_t)bright_normal);
  }
  is_dimmed = false;
  is_off = false;
}


// Chosen well above the load cell's noise and the slow drift it shows as it
// warms, and well below the lightest thing anyone puts on the pad: even a bare
// spool is around 130 g. A gradual change never reaches it because the
// reference moves with every sample; a spool being set down clears it in one.
#define WEIGHT_WAKE_DELTA_G 15.0f

static float weight_ref_g   = 0.0f;
static bool  weight_ref_set = false;

void displayNoteWeight(float grams) {
  if (!g_wake_on_load) return;
  if (!weight_ref_set) {          // first reading after boot is the baseline
    weight_ref_g   = grams;
    weight_ref_set = true;
    return;
  }
  const float delta = fabsf(grams - weight_ref_g);
  weight_ref_g = grams;
  if (delta >= WEIGHT_WAKE_DELTA_G) resetActivityTimer();
}

void displayPowerSleepNow() { sleep_now = true; }

void handlePowerManagement() {
  // A tag on the reader is not activity: it used to reset the timer on every
  // poll, so a spool left on the scale kept the panel at full brightness for
  // good. It dims now like an idle scale. What the tag still does is hold off
  // deep sleep, because a scale with a spool on it has always stayed online
  // and a backend would otherwise see it vanish after twenty minutes. When the
  // tag goes, the countdown starts from that moment rather than from whenever
  // the screen was last touched, or the first dropout of a weakly coupling
  // NTAG would switch the device off on the spot. Brightness stays as it is.
  static bool tag_held_sleep = false;
  if (tag_present) {
    tag_held_sleep = true;
  } else if (tag_held_sleep) {
    tag_held_sleep = false;
    last_activity_ms = millis();
  }

  unsigned long elapsed = millis() - last_activity_ms;

  // A sleep timeout of zero means never. Without the first test the
  // comparison would be true on the very first pass and the scale would drop
  // into deep sleep right after booting.
  if (sleep_now || (sleep_timeout_ms > 0 && !tag_present &&
                    elapsed >= (unsigned long)sleep_timeout_ms)) {
    Serial.println("Deep sleep...");
    logSD(sleep_now ? "Deep sleep: entering, asked for over the web" : "Deep sleep: entering");
    const bool wake_armed = nfcWakeTestBeforeSleep();   // false unless the wake test is on
    sleepCutsBeforeSleep(wake_armed);                    // nothing with the bench mask at 0
    soundPrepareDeepSleep();
    displayPrepareDeepSleep();
    delay(100);
    esp_deep_sleep_start();
  }

  // Dim to the lowest the panel is driven at, not to a fixed level of its own.
  // That fixed level was 77, so anyone running below it watched the display get
  // brighter when it went idle and darker again on the next touch - exactly
  // backwards. Going to the minimum is dimmer than any setting by definition.
  //
  // Only reachable since the saved brightness actually arrives at the panel.
  // Before that every boot ran at a hardcoded 204 and 204 -> 77 was a real dim.
  if (!is_dimmed && dim_timeout_ms > 0 &&
      elapsed >= (unsigned long)dim_timeout_ms) {
    displaySetBrightness(BRIGHT_MIN);
    is_dimmed = true;
  }

  // Backlight off, everything else still running, so the device stays
  // reachable. No wake source needed: nothing slept.
  if (!is_off && off_timeout_ms > 0 &&
      elapsed >= (unsigned long)off_timeout_ms) {
    displayBacklightOff();
    is_off = true;
    is_dimmed = true;
    logSD("Screen off: panel dark, device still online");
  }
}
