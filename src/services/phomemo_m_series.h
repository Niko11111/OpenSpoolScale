#pragma once

#include <stdint.h>

#include "services/ble_service.h"
#include "services/label_raster.h"

// ============================================================
//  PHOMEMO M-SERIES OVER BLE
//
//  The byte protocol of the M220 and its siblings: ESC/POS-like
//  raster commands into one GATT characteristic. The M220 is
//  hardware proven (Dan's fork, 2026-09); the M110 and M100
//  speak the same transport with their own preamble, proven
//  on an M100 by a user (09.2026). The transport is
//  ble_service's write session; this file only assembles the
//  blocks. Informed by the MIT-licensed myphomemo project.
// ============================================================

// PHOMEMO_M110 is a byte set: the M110 and the M100 both take it.
enum PhomemoModel : uint8_t { PHOMEMO_NONE = 0, PHOMEMO_M220 = 1, PHOMEMO_M110 = 2 };

// The GATT endpoint every M-series printer exposes.
#define PHOMEMO_SERVICE_UUID 0xff00
#define PHOMEMO_WRITE_UUID   0xff02
// Status from the printer: "01 01" per chunk taken, "1A 0F 0C" when a job
// has printed (read off the M220, 24.09.2026). An M110 sends only the "01 01"
// there and its "1A 0F 0C" on ff01, 2.7 s after the last byte (a user's capture of
// all its channels, 10.12.2026), so an M110 session listens on both; the
// M220 family stays on ff03 alone until a capture shows when it uses ff01.
#define PHOMEMO_STATUS_UUID  0xff03
#define PHOMEMO_DONE_UUID    0xff01

// The pause after each chunk on the M220 itself. Its 50 x 30 raster is 135
// chunks of 128 bytes, so 20 ms of pause each spent 2.7 s; a phone printed
// it cleanly at 10 ms (TapeWatch, 13.12.2026). The M200 and M221 share its
// bytes but nobody has printed on them: they keep the default with the M110.
#define PHOMEMO_M220_CHUNK_GAP_MS 10

// Sends one raster. The raster must already fit the head; the printer
// service checks that. chunk_gap_ms is the pause after each chunk, 0 for
// the transport's default. Returns the transport's verdict.
BleWriteResult phomemoMSeriesPrint(PhomemoModel model, const char* address,
                                   const LabelRaster& image, BleProgressFn progress,
                                   uint16_t chunk_gap_ms);
