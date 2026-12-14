#include "scale_rs485_capture.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <stdlib.h>

#include <algorithm>

#include "sd_logger.h"

// 2000 readings are six seconds at 333 per second, 24 kB, PSRAM only: a
// testing aid must not take internal RAM from LVGL and the workers.
static constexpr size_t   CAP_MAX = 2000;
// Kept from before the trigger, as a ring: about half a second.
static constexpr size_t   CAP_PRE = 150;
static constexpr uint32_t CAP_ARM_TIMEOUT_MS = 60000;
static constexpr uint32_t CAP_POST_MS_MAX = 5000;

struct CapRaw {
  uint32_t at_ms;
  int32_t  mg;
  uint8_t  stable;
};

static CapRaw           *s_buf = nullptr;
static Rs485CaptureState s_state = RS485_CAP_IDLE;
static size_t            s_count = 0;      // recorded, the pre ring included
static size_t            s_ring_pos = 0;   // next ring slot while armed
static size_t            s_ring_n = 0;
static bool              s_have_base = false;
static int32_t           s_base_mg = 0;
static int32_t           s_trigger_mg = 0;
static uint32_t          s_post_ms = 0;
static uint32_t          s_armed_ms = 0;
static uint32_t          s_trigger_ms = 0;

bool rs485CaptureArm(int32_t trigger_mg, uint32_t post_ms) {
  if (!s_buf) {
    s_buf = (CapRaw *)heap_caps_malloc(CAP_MAX * sizeof(CapRaw), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  if (!s_buf) {
    logSD("RS485 capture: no PSRAM for the buffer");
    return false;
  }
  s_trigger_mg = abs(trigger_mg);
  s_post_ms = std::min(post_ms, CAP_POST_MS_MAX);
  s_count = 0;
  s_ring_pos = 0;
  s_ring_n = 0;
  s_have_base = false;
  s_armed_ms = millis();
  s_state = RS485_CAP_ARMED;
  logSDf("RS485 capture armed: trigger %ld mg, %lu ms after", (long)s_trigger_mg,
         (unsigned long)s_post_ms);
  return true;
}

bool rs485CaptureActive() {
  if (s_state == RS485_CAP_ARMED && millis() - s_armed_ms >= CAP_ARM_TIMEOUT_MS) {
    s_state = RS485_CAP_NO_TRIGGER;
    logSD("RS485 capture: no change while armed, given up");
  }
  return s_state == RS485_CAP_ARMED || s_state == RS485_CAP_RECORDING;
}

// The ring is turned so its oldest reading comes first, and recording goes
// on right behind it.
static void startRecording(const CapRaw &now) {
  if (s_ring_n == CAP_PRE) std::rotate(s_buf, s_buf + s_ring_pos, s_buf + CAP_PRE);
  s_count = s_ring_n;
  s_trigger_ms = now.at_ms;
  s_buf[s_count++] = now;
  s_state = RS485_CAP_RECORDING;
}

static void finish() {
  s_state = RS485_CAP_DONE;
  const uint32_t span = s_buf[s_count - 1].at_ms - s_buf[0].at_ms;
  logSDf("RS485 capture done: %u readings over %lu ms, %ld -> %ld mg", (unsigned)s_count,
         (unsigned long)span, (long)s_base_mg, (long)s_buf[s_count - 1].mg);
}

static void addArmed(const CapRaw &now) {
  if (!s_have_base) {
    s_base_mg = now.mg;
    s_have_base = true;
  }
  if (abs(now.mg - s_base_mg) >= s_trigger_mg) {
    startRecording(now);
    return;
  }
  s_buf[s_ring_pos] = now;
  s_ring_pos = (s_ring_pos + 1) % CAP_PRE;
  if (s_ring_n < CAP_PRE) s_ring_n++;
}

void rs485CaptureAdd(int32_t mg, bool stable) {
  const CapRaw now = { millis(), mg, (uint8_t)stable };
  if (s_state == RS485_CAP_ARMED) {
    addArmed(now);
    return;
  }
  if (s_state != RS485_CAP_RECORDING) return;
  s_buf[s_count++] = now;
  if (s_count == CAP_MAX || now.at_ms - s_trigger_ms >= s_post_ms) finish();
}

Rs485CaptureState rs485CaptureState() { return s_state; }

const char *rs485CaptureStateName() {
  switch (s_state) {
    case RS485_CAP_ARMED:      return "armed";
    case RS485_CAP_RECORDING:  return "recording";
    case RS485_CAP_DONE:       return "done";
    case RS485_CAP_NO_TRIGGER: return "no_trigger";
    default:                   return "idle";
  }
}

size_t rs485CaptureCount() {
  return s_state == RS485_CAP_DONE || s_state == RS485_CAP_RECORDING ? s_count : 0;
}

bool rs485CaptureAt(size_t i, Rs485CaptureSample *out) {
  if (i >= rs485CaptureCount()) return false;
  out->t_ms = (int32_t)(s_buf[i].at_ms - s_trigger_ms);
  out->mg = s_buf[i].mg;
  out->stable = s_buf[i].stable != 0;
  return true;
}
