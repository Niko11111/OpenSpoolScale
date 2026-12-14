#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

bool scaleHardwareBegin(TwoWire* wire, void (*calibration_wait_cb)() = nullptr);

// Does the ADC still acknowledge its address? Ask before trusting a reading:
// Adafruit_BusIO answers a failed transfer with -1, so every register of an
// absent NAU7802 reads back as all ones. available() sees the conversion ready
// bit set forever and read() returns a sample of -1, and neither can tell the
// caller that the chip is gone.
bool scaleHardwarePresent();

bool scaleHardwareAvailable();
int32_t scaleHardwareReadRaw();
// "NAU7802", "HX711", "RS485" or "no ADC": which one the last scaleHardwareBegin() found,
// for log lines.
const char* scaleHardwareName();

// Before deep sleep: a NAU7802 powers down its analog and digital part, which
// switches off its LDO and with it the load cell's excitation. The next boot's
// begin() resets, powers up and calibrates it as on any start. An HX711 gets
// SCK held high (hx711PowerDown()). False for no ADC: nothing is done then,
// and for an RS485 cell, which has no command to sleep and stays on J7's 5 V.
bool scaleHardwarePowerDown();

// How often the loop takes a reading and how many readings its average
// spans. A NAU7802, an HX711 and no ADC keep SCALE_SAMPLE_MS and
// SCALE_FILTER_SIZE; an RS485 cell filters in the beam and sets its own.
uint32_t scaleHardwareSampleMs();
uint8_t scaleHardwareFilterSize();

// Every loop pass. Only an RS485 cell does anything here: its requests and
// answers run from this call alone. The other ADCs are left alone.
void scaleHardwareTick();
