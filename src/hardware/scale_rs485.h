#pragma once

// A digital load cell on J7, the board's own RS485 port (Sensor and Control
// SC133D-RS485: bridge, ADC and processor in the beam, factory calibrated).
// Only hardware/scale.cpp calls the first five: at boot after neither a
// NAU7802 nor an HX711 answered, and on the loop's recovery of a cell found
// before. Nothing here writes a register of the cell: every
// request is a read, so the cell's own zero, gravity and address stay as
// they came.

#include <Arduino.h>
#include <stdint.h>

// Looks for a cell as ordered, Modbus RTU at 115200 baud, at address 1 and
// as broadcast: at most 80 ms on an empty J7. Both attempts are logged with
// the bytes that came back. The first find of a boot runs one survey
// (rs485CellSurvey()). False, with the UART let go, when nothing answers.
bool rs485CellBegin();

// The probe found a cell at the last rs485CellBegin().
bool rs485CellFound();

// The cell answered within about the last second. Asks nothing itself:
// rs485CellTick() keeps the cell talking.
bool rs485CellPresent();

// A fresh reading has come in since the last call, which takes it: true once
// per reading, as a NAU7802's conversion-ready bit.
bool rs485CellAvailable();

// The newest reading in milligrams: the raw count of the scale code, which
// with the default factor of 1000 counts per gram reads as grams uncalibrated.
// Talks to nothing and takes nothing, so a tare from an event handler reads it
// without costing the loop a sample.
int32_t rs485CellReadRaw();

// How often the loop takes a reading and how many its average spans, for
// this cell (scaleHardwareSampleMs(), scaleHardwareFilterSize()). The cell
// filters inside the beam and answers 333 times a second; the long window a
// NAU7802 needs only makes it slow.
uint32_t rs485CellSampleMs();
uint8_t rs485CellFilterSize();

// For testing: both changed until the next restart, clamped to what the loop
// can do. The caller resets the scale's average.
void rs485CellSetPace(uint32_t sample_ms, uint8_t filter_size);

// Every loop pass, the only place the running read talks to the cell: takes
// the answer that came in and sends the next request once a sample interval
// has passed, at once while a step capture runs (scale_rs485_capture.h).
void rs485CellTick();

// For exploring a cell: every register from 0000 to 0010, then a burst of weight readings back to
// back for latency, rate and noise. Logged, and kept for the status. Blocks
// for about a second; loop task only - the web handlers run there as well.
// False when no cell was found.
bool rs485CellSurvey();

// Everything the driver knows as JSON: protocol, baud, address, unit,
// counters, the last frame raw and decoded, the last readings, the probe
// and the last survey.
String rs485CellStatusJson();
