// ============================================================
//  IS THERE A PN7160 ON THE BUS
//
//  Looks for the chip at boot and whenever the reader is gone, with nothing
//  set up yet: pin 7 may still be wired the old PN532 way. Everything that
//  talks to the chip once it is found is in nfc_pn7160.cpp.
// ============================================================

#include "hardware/nfc_pn7160.h"

#include <Arduino.h>
#include <Wire.h>
#include <driver/gpio.h>

#include "app_config.h"
#include "hardware/i2c_scan.h"
#include "hardware/pins.h"
#include "hardware/sd_logger.h"

// VEN high to the first probe. The library allows 5 ms; unmeasured on our
// boards, so twice that.
constexpr uint16_t PROBE_SETTLE_MS     = 10;
// Pad drive while the probe drives VEN high. On scales built before September
// 2026 pin 7 meets an output of the PN532 module (hardware/pins.h); when that
// PN532 is broken, unplugged or hung, the probe drives against it. The weakest
// step (about 5 mA instead of about 20 mA) is still plenty for a CMOS input
// like VEN. The default step comes back after the probe, either way.
constexpr gpio_drive_cap_t PROBE_VEN_DRIVE   = GPIO_DRIVE_CAP_0;
constexpr gpio_drive_cap_t DEFAULT_PIN_DRIVE = GPIO_DRIVE_CAP_2;
// A chip waking from standby may refuse its address, as for the writes in
// nfc_pn7160.cpp.
constexpr uint8_t  PROBE_TRIES         = 3;
constexpr uint16_t PROBE_RETRY_MS      = 10;

static bool answersOnBus(TwoWire* wire) {
  for (uint8_t i = 0; i < PROBE_TRIES; i++) {
    if (i2cPresent(*wire, I2C_ADDR_PN7160)) return true;
    delay(PROBE_RETRY_MS);
  }
  return false;
}

bool pn7160OnBus(TwoWire* wire) { return wire && answersOnBus(wire); }

// Drives VEN high at PROBE_VEN_DRIVE and asks for the chip once. Set after
// pinMode(), which rewrites the pin's configuration. The level goes high
// before the pin becomes an output, so the moment until the weak step holds
// drives the level an idle PN532 output holds too. A PN7160 that answered
// keeps VEN high at the default drive; otherwise the pin is an input again
// before the drive goes back up.
static bool probeWithWeakDrive(TwoWire* wire) {
  const gpio_num_t ven = (gpio_num_t)hw_pins::NFC_VEN;
  gpio_set_level(ven, 1);
  pinMode(hw_pins::NFC_VEN, OUTPUT);
  gpio_set_drive_capability(ven, PROBE_VEN_DRIVE);
  gpio_drive_cap_t applied = DEFAULT_PIN_DRIVE;
  gpio_get_drive_capability(ven, &applied);
  logSDf("NFC: PN7160 probe drives pin 7 at drive step %d", (int)applied);
  digitalWrite(hw_pins::NFC_VEN, HIGH);
  delay(PROBE_SETTLE_MS);
  const bool found = answersOnBus(wire);
  if (!found) pinMode(hw_pins::NFC_VEN, INPUT);
  gpio_set_drive_capability(ven, DEFAULT_PIN_DRIVE);
  return found;
}

bool pn7160Probe(TwoWire* wire) {
  if (!wire) return false;
  // Pin 7 may still be wired the old PN532 way, to a module output
  // (hardware/pins.h). A pull-up never fights that, and may already be enough
  // for VEN; driving the pin comes second, for the length of one probe.
  pinMode(hw_pins::NFC_VEN, INPUT_PULLUP);
  delay(PROBE_SETTLE_MS);
  if (answersOnBus(wire)) return true;
  if (probeWithWeakDrive(wire)) return true;
  pinMode(hw_pins::NFC_VEN, INPUT);
  return false;
}
