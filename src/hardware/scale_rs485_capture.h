#pragma once

// A step capture for the RS485 cell: armed from the browser, it waits for the
// weight to move, keeps the half second before that, and records every
// reading at the cell's full rate for a few seconds after. For measuring how
// fast the cell itself settles, which decides how short the scale's own
// average may be (scaleHardwareFilterSize()). A testing aid, maintenance only.

#include <stddef.h>
#include <stdint.h>

enum Rs485CaptureState : uint8_t {
  RS485_CAP_IDLE,
  RS485_CAP_ARMED,       // waiting for the weight to move
  RS485_CAP_RECORDING,
  RS485_CAP_DONE,
  RS485_CAP_NO_TRIGGER,  // armed too long without a change
};

struct Rs485CaptureSample {
  int32_t t_ms;   // relative to the trigger, negative before it
  int32_t mg;
  bool    stable;
};

// False when the buffer cannot be had in PSRAM. Re-arming drops what was kept.
bool rs485CaptureArm(int32_t trigger_mg, uint32_t post_ms);

// Armed or recording: the driver then reads at the cell's full rate. Turns an
// arming that waited too long into RS485_CAP_NO_TRIGGER.
bool rs485CaptureActive();

// Every reading while active, from the driver only.
void rs485CaptureAdd(int32_t mg, bool stable);

Rs485CaptureState rs485CaptureState();
const char *rs485CaptureStateName();
size_t rs485CaptureCount();
bool rs485CaptureAt(size_t i, Rs485CaptureSample *out);
