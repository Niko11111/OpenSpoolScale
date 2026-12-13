#pragma once

// A digital load cell on J7, the board's own RS485 port (Sensor and Control
// SC133D-RS485: bridge, ADC and processor in the beam, factory calibrated).
// Only hardware/scale.cpp calls the first four, after neither a NAU7802 nor
// an HX711 answered. Nothing here writes a register of the cell: every
// request is a read, so the cell's own zero, gravity and address stay as
// they came.

#include <Arduino.h>
#include <stdint.h>

// Looks for a cell: Modbus RTU first, then the maker's own protocol, each at
// address 1 and as broadcast, at every baud rate the datasheet names. Every
// attempt is logged with the bytes that came back. On a find, one survey runs
// (rs485CellSurvey()). False, with the UART let go, when nothing answers.
// wait_cb runs after each protocol's round of baud rates, as for the other ADCs.
bool rs485CellBegin(void (*wait_cb)());

// The probe found a cell at the last rs485CellBegin().
bool rs485CellFound();

// Fewer than three requests in a row went unanswered. Sends the next request
// when the last one is answered or overdue, so asking keeps the cell talking.
bool rs485CellPresent();

// A new reading waits to be taken by rs485CellReadRaw().
bool rs485CellAvailable();

// The last reading in milligrams: the raw count of the scale code, which
// with the default factor of 1000 counts per gram reads as grams uncalibrated.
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

// Every loop pass. Does nothing unless a step capture is armed or recording
// (scale_rs485_capture.h); then it keeps the cell answering at full rate.
void rs485CellTick();

// For exploring a cell: every register from 0000 to 0010 (Modbus) or the
// documented ones (own protocol), then a burst of weight readings back to
// back for latency, rate and noise. Logged, and kept for the status. Blocks
// for about a second; loop task only - the web handlers run there as well.
// False when no cell was found.
bool rs485CellSurvey();

// Everything the driver knows as JSON: protocol, baud, address, unit,
// counters, the last frame raw and decoded, the last readings, the probe
// and the last survey.
String rs485CellStatusJson();
