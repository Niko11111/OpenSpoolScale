#pragma once

#include "services/ble_service.h"
#include "services/label_raster.h"

// ============================================================
//  BRADY M211 / M511 OVER BLE
//
//  Protocol facts from JonBons/hacs-brady (MIT), spec and Python
//  reference at 19ed2251a1e95bcb102a1fc40ad48c960291d0cd,
//  cross-referenced there to ggiesen/pybrady. No vendor code.
//  BLE VGL ordering corrected from an official-app M211 capture
//  whose TEST output the maintainer confirmed (2026-11-20). Two generated
//  152x56 RLE labels also confirmed on M21-750-595-WT stock.
//  M211 general media units and physical feed remain unverified; no UI profile.
//  M511 framing and continuous sizing come from black-box BLE captures
//  and paper tests on B-595 1.5-inch stock (2026-12-03/04), not vendor sources.
//  Other M511 media and physical margins remain unverified.
// ============================================================

#define BRADY_M511_WIDTH_DOTS 450
#define BRADY_MAX_HEIGHT_DOTS 7310
#define BRADY_JOB_NAME_BYTES 32
#define BRADY_CHUNK_HEADER_BYTES 3
#define BRADY_CHUNK_DATA_BYTES 148
#define BRADY_FLUSH_BYTES 4096
#define BRADY_DRAIN_MS 1000
#define BRADY_FLUSH_DELAY_MS 10
#define BRADY_STATUS_POLL_MS 10
#define BRADY_JOB_POLL_MS 50
#define BRADY_RX_READ_BYTES 256
#define BRADY_REQUEST_BYTES 512
#define BRADY_RLE_MAX_DOTS 128
#define BRADY_RLE_MAX_RUNS 255
#define BRADY_PICL_HEADER_BYTES 20
#define BRADY_PROPERTY_COUNT 13
#define BRADY_CONTINUOUS_DOTS_PER_INCH 288

constexpr size_t BRADY_MAX_JOB_BYTES = 32768;
constexpr size_t BRADY_PICL_BYTES = 4096;
// Measured black-box continuous-page sizing; die-cut geometry stays at 300 dpi.
inline unsigned bradyContinuousRows(uint16_t nominal_mils) {
  return (uint32_t(nominal_mils) * BRADY_CONTINUOUS_DOTS_PER_INCH + 500u) / 1000u;
}
enum BradyResult : uint8_t {
  BRADY_OK, BRADY_TRANSPORT, BRADY_OWNERSHIP, BRADY_INVALID_STATUS,
  BRADY_INVALID_RASTER, BRADY_DEVICE_ERROR, BRADY_UNCONFIRMED
};
enum BradyJobResult : uint8_t { BRADY_JOB_PENDING, BRADY_JOB_SUCCESS, BRADY_JOB_FAILED };
enum BradyModel : uint8_t { BRADY_M211, BRADY_M511, BRADY_UNKNOWN };
inline BradyModel bradyModelFromName(const char* name) {
  const bool m211 = name && strstr(name,"M211"), m511 = name && strstr(name,"M511");
  return m211 == m511 ? BRADY_UNKNOWN : m211 ? BRADY_M211 : BRADY_M511;
}
inline unsigned bradyDpi(BradyModel model) {
  return model == BRADY_M211 ? 203 : model == BRADY_M511 ? 300 : 0;
}
inline unsigned bradyMaxWidth(BradyModel model) {
  return model == BRADY_M211 ? 192 : model == BRADY_M511 ? BRADY_M511_WIDTH_DOTS : 0;
}
struct BradyStatus {
  BradyModel model = BRADY_M211;
  uint16_t width = 0, x = 0, height = 0, y = 0;
  uint16_t valid = 0, errors = 0;
  bool die_cut = false;
  char cartridge[65]{}, y_number[33]{};
  bool locked_open = false;
  BradyJobResult job = BRADY_JOB_PENDING;
};
// PICL units are a 1/100-inch hypothesis; only 75/0/0/0 -> 152 dots is verified.
inline bool bradyGeometryExperiment(const BradyStatus& raw, BradyStatus& dots) {
  const unsigned units = raw.model == BRADY_M511 ? 1000 : 100;
  auto convert = [&](uint16_t value) { return (uint32_t(value) * bradyDpi(raw.model) + units/2) / units; };
  const uint32_t width = convert(raw.width), x = convert(raw.x);
  const uint32_t height = convert(raw.height), y = convert(raw.y);
  if (!width || width > bradyMaxWidth(raw.model) || width + x > (raw.model == BRADY_M511 ? 512u : 192u) || height > BRADY_MAX_HEIGHT_DOTS || y + height > BRADY_MAX_HEIGHT_DOTS ||
      (raw.die_cut && !height) || (!raw.die_cut && height)) return false;
  dots = raw;
  dots.width = width; dots.x = x; dots.height = height; dots.y = y;
  return true;
}
struct BradyOwnership { const char* guid; bool first_claim; };
struct BradySession {
  BradyStatus status{};
  bool open = false, malformed = false, refresh_needed = false, refreshing = false;
  uint32_t media_generation = 0;
  char job_name[BRADY_JOB_NAME_BYTES + 1]{};
  uint8_t rx[BRADY_PICL_BYTES + BRADY_PICL_HEADER_BYTES]{};
  size_t received = 0;
  BleProgressFn progress = nullptr;
};
struct BradyChunks {
  BleBlock payload{};
  size_t offset = 0, capacity = 0, since_flush = 0;
  uint16_t sequence = 0;
};

bool bradyOwnershipBytes(const BradyOwnership& ownership, uint8_t out[17]);
bool bradyChunksBegin(BradyChunks& chunks, BleBlock payload, size_t max_write);
size_t bradyChunkNext(BradyChunks& chunks, uint8_t* out, size_t capacity);
size_t bradyPiclPacket(const char* json, uint8_t* out, size_t capacity);
bool bradyReceive(BradySession& session, const uint8_t* data, size_t length);
bool bradyReady(const BradyStatus& status);
// Only our captured supply identity has a verified PartName mapping.
const char* bradyPartName(const BradyStatus& status);
size_t bradyVgl(const LabelRaster& image, const BradyStatus& status, const char* job_name,
               uint8_t* out, size_t capacity);
BradyResult bradyOpen(const char* address, const BradyOwnership& ownership, BradySession& session,
                      BradyModel model = BRADY_M211, BleProgressFn progress = nullptr);
BradyResult bradyStatus(BradySession& session, uint32_t wait_ms);
// job_name is a log label; session.job_name holds the unique wire correlation name.
// Optional raster geometry must match converted raw PICL; media changes are refused.
BradyResult bradyPrint(BradySession& session, const LabelRaster& image, const char* job_name,
                       const BradyStatus* geometry = nullptr);
BradyResult bradyCut(BradySession& session);
BradyResult bradyClose(BradySession& session);
