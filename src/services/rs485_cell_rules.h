#pragma once

#include <stddef.h>
#include <stdint.h>

// ============================================================
//  RS485 LOAD CELL FRAMES (Sensor and Control SC133D-RS485)
//
//  The cells were ordered with Modbus RTU (read 03, CRC16 low byte first);
//  the maker's own protocol, the other factory setting, is not spoken. Frames
//  are built and taken apart here, without a UART, so the host test can hold
//  them against the examples in the datasheet
//  (Notes/datasheets/Loadcell RS485/), along with the two timing decisions of
//  the driver.
//
//  Only read requests are built. Writing a register of the cell - its zero,
//  its gravity, its address - changes the cell for good and is a later step.
// ============================================================

constexpr uint8_t  CELL_MB_FN_READ        = 0x03;
constexpr uint8_t  CELL_MB_EXCEPTION_BIT  = 0x80;
constexpr uint8_t  CELL_MB_BROADCAST      = 0xFF;
constexpr uint16_t CELL_MB_REG_WEIGHT     = 0x0001;
constexpr uint16_t CELL_MB_REG_TARE       = 0x0007;
constexpr uint16_t CELL_MB_REG_GRAVITY    = 0x0009;
constexpr uint16_t CELL_MB_REG_DISCRIM    = 0x000B;  // also carries the version
constexpr uint16_t CELL_MB_REG_FILTER     = 0x000D;
constexpr uint16_t CELL_MB_REG_ADDRESS    = 0x000F;
// Every register of the cell is two words, four data bytes.
constexpr uint16_t CELL_MB_WORDS          = 2;
constexpr uint8_t  CELL_MB_DATA_BYTES     = 4;
constexpr uint8_t  CELL_MB_REQUEST_LEN    = 8;   // addr, fn, reg, words, CRC
constexpr uint8_t  CELL_MB_REPLY_LEN      = 9;   // addr, fn, count, 4 data, CRC
constexpr uint8_t  CELL_MB_EXCEPTION_LEN  = 5;   // addr, fn | 0x80, code, CRC
constexpr uint16_t CELL_MB_CRC_INIT       = 0xFFFF;
constexpr uint16_t CELL_MB_CRC_POLY       = 0xA001;

// A weight is kept in millionths of the unit the cell counts in: the
// datasheet does not name it, the first cells count in kilograms
// (12.12.2026). Modbus carries its decimals as a nibble; more than six
// would not fit.
constexpr uint8_t CELL_MB_MAX_DECIMALS = 6;

struct CellReading {
  int64_t micro;     // signed, in millionths of the cell's unit
  bool    stable;    // the cell's own standstill bit
  uint8_t decimals;  // as sent
};

inline uint16_t cellMbCrc(const uint8_t *p, size_t n) {
  uint16_t crc = CELL_MB_CRC_INIT;
  for (size_t i = 0; i < n; i++) {
    crc ^= p[i];
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ CELL_MB_CRC_POLY) : (uint16_t)(crc >> 1);
    }
  }
  return crc;
}

// The shortest frame with anything before its CRC: an address and a code.
constexpr size_t CELL_MB_MIN_FRAME_LEN = 4;
// A reply's length beyond its byte count: address, code, count, two CRC bytes.
constexpr size_t CELL_MB_REPLY_OVERHEAD = 5;

// A whole Modbus frame, its CRC in the last two bytes, low byte first.
inline bool cellMbFrameOk(const uint8_t *f, size_t len) {
  if (len < CELL_MB_MIN_FRAME_LEN) return false;
  const uint16_t crc = cellMbCrc(f, len - 2);
  return f[len - 2] == (uint8_t)(crc & 0xFF) && f[len - 1] == (uint8_t)(crc >> 8);
}

inline void cellMbBuildRead(uint8_t addr, uint16_t reg, uint8_t out[CELL_MB_REQUEST_LEN]) {
  out[0] = addr;
  out[1] = CELL_MB_FN_READ;
  out[2] = (uint8_t)(reg >> 8);
  out[3] = (uint8_t)(reg & 0xFF);
  out[4] = (uint8_t)(CELL_MB_WORDS >> 8);
  out[5] = (uint8_t)(CELL_MB_WORDS & 0xFF);
  const uint16_t crc = cellMbCrc(out, 6);
  out[6] = (uint8_t)(crc & 0xFF);
  out[7] = (uint8_t)(crc >> 8);
}

// How long the answer to a read is, read from its first bytes: a normal
// reply or an exception. Zero while too little has arrived to tell.
inline size_t cellMbExpectedLen(const uint8_t *f, size_t len) {
  if (len < 2) return 0;
  if (f[1] & CELL_MB_EXCEPTION_BIT) return CELL_MB_EXCEPTION_LEN;
  if (len < 3) return 0;
  return (size_t)f[2] + CELL_MB_REPLY_OVERHEAD;
}

// The weight register's answer: n 03 04 HG FE DC BA crc. H is the sign, G
// the standstill bit, F the decimals, E DC BA the amount (2.5 bytes). The
// address is the caller's to check: a broadcast read answers with the cell's.
inline bool cellMbParseWeight(const uint8_t *f, size_t len, CellReading *out) {
  if (len < CELL_MB_REPLY_LEN) return false;
  if (f[1] != CELL_MB_FN_READ || f[2] != CELL_MB_DATA_BYTES) return false;
  if (!cellMbFrameOk(f, CELL_MB_REPLY_LEN)) return false;
  const uint8_t sign = f[3] >> 4;
  const uint8_t decimals = f[4] >> 4;
  if (decimals > CELL_MB_MAX_DECIMALS) return false;
  const int64_t amount = ((int64_t)(f[4] & 0x0F) << 16) | ((int64_t)f[5] << 8) | f[6];
  int64_t scale = 1;
  for (uint8_t i = decimals; i < CELL_MB_MAX_DECIMALS; i++) scale *= 10;
  out->micro = (sign ? -amount : amount) * scale;
  out->stable = (f[3] & 0x0F) != 0;
  out->decimals = decimals;
  return true;
}

// A cell counting in grams: millionths of a gram per milligram.
constexpr int64_t CELL_MICROGRAMS_PER_MG = 1000;

// Millionths of the cell's unit as milligrams, the raw count the scale code
// works with (CAL_FACTOR_DEFAULT 1000 counts per gram). A cell counting in
// kilograms gives milligrams one to one; one counting in grams a thousandth.
// Clamped to what an int32 holds, far beyond any load the cell survives.
inline int32_t cellMicroToMg(int64_t micro, bool unit_is_kg) {
  const int64_t mg = unit_is_kg ? micro : micro / CELL_MICROGRAMS_PER_MG;
  if (mg > INT32_MAX) return INT32_MAX;
  if (mg < INT32_MIN) return INT32_MIN;
  return (int32_t)mg;
}

// How many requests in a row may go unanswered before the cell counts as
// gone: about loss_ms worth, at least min_misses. A request goes out once per
// sample interval, and an unanswered one waits out the reply timeout first,
// so the slower of the two spaces the misses.
inline uint32_t cellMissesForLoss(uint32_t sample_ms, uint32_t reply_timeout_ms,
                                  uint32_t loss_ms, uint32_t min_misses) {
  const uint32_t spacing_ms = sample_ms > reply_timeout_ms ? sample_ms : reply_timeout_ms;
  const uint32_t misses = spacing_ms ? loss_ms / spacing_ms : min_misses;
  return misses > min_misses ? misses : min_misses;
}

// An answer taken this long after its request went out still shows the
// weight of now: it waited in the UART at most max_intervals sample intervals.
// Older, the loop was held up (an NFC read, an HTTP call), and the reading
// only proves the cell is still there.
inline bool cellAnswerFresh(uint32_t age_ms, uint32_t sample_ms, uint32_t max_intervals) {
  return age_ms <= sample_ms * max_intervals;
}
