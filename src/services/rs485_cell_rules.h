#pragma once

#include <stddef.h>
#include <stdint.h>

// ============================================================
//  RS485 LOAD CELL FRAMES (Sensor and Control SC133D-RS485)
//
//  The cell answers in one of two protocols, set at the factory: Modbus RTU
//  (read 03, CRC16 low byte first) or the maker's own (read 05, answer 06,
//  last byte the sum of all before it). Both are built and taken apart here,
//  without a UART, so the host test can hold them against the examples in the
//  datasheets (Notes/datasheets/Loadcell RS485/).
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

constexpr uint8_t  CELL_OWN_FN_READ       = 0x05;
constexpr uint8_t  CELL_OWN_FN_REPLY      = 0x06;  // the request's code plus one
constexpr uint8_t  CELL_OWN_READ_TAIL     = 0x05;  // fixed byte after the register
constexpr uint8_t  CELL_OWN_BROADCAST     = 0x00;
// Register 02: status, sign and division code, then a three byte count of
// divisions. The datasheet's "most common command" for the weight.
constexpr uint8_t  CELL_OWN_REG_WEIGHT    = 0x02;
constexpr uint8_t  CELL_OWN_REQUEST_LEN   = 5;     // addr, fn, reg, 05, sum
constexpr uint8_t  CELL_OWN_WEIGHT_LEN    = 9;     // addr, fn, reg, St, X4..X1, sum
constexpr uint8_t  CELL_OWN_SIGN_BIT      = 0x80;
constexpr uint8_t  CELL_OWN_CODE_MASK     = 0x0F;
constexpr uint8_t  CELL_OWN_ST_STABLE     = 0x02;

// A weight in millionths of whatever unit the cell counts in. Neither
// datasheet names that unit; the first reading with a known weight does.
constexpr int64_t CELL_MICRO_PER_UNIT = 1000000;
// Modbus carries its decimals as a nibble; more than six would not fit.
constexpr uint8_t CELL_MB_MAX_DECIMALS = 6;

// The own protocol's division codes 0 to E (datasheet, attachment 2), as
// millionths: code 0 is 0.0001, code E is 5.
constexpr uint32_t CELL_OWN_DIVISION_MICRO[] = {
  100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000,
  100000, 200000, 500000, 1000000, 2000000, 5000000,
};
constexpr uint8_t CELL_OWN_DIVISION_CODES =
    sizeof(CELL_OWN_DIVISION_MICRO) / sizeof(CELL_OWN_DIVISION_MICRO[0]);

struct CellReading {
  int64_t micro;     // signed, in millionths of the cell's unit
  bool    stable;    // the cell's own standstill bit
  uint8_t decimals;  // Modbus: as sent; own protocol: 0xFF (a division code instead)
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

// A whole Modbus frame, its CRC in the last two bytes, low byte first.
inline bool cellMbFrameOk(const uint8_t *f, size_t len) {
  if (len < 4) return false;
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
  return (size_t)f[2] + 5;   // addr, fn, count, data, CRC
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

inline uint8_t cellOwnSum(const uint8_t *p, size_t n) {
  uint8_t sum = 0;
  for (size_t i = 0; i < n; i++) sum = (uint8_t)(sum + p[i]);
  return sum;
}

inline bool cellOwnFrameOk(const uint8_t *f, size_t len) {
  return len >= 2 && cellOwnSum(f, len - 1) == f[len - 1];
}

inline void cellOwnBuildRead(uint8_t addr, uint8_t reg, uint8_t out[CELL_OWN_REQUEST_LEN]) {
  out[0] = addr;
  out[1] = CELL_OWN_FN_READ;
  out[2] = reg;
  out[3] = CELL_OWN_READ_TAIL;
  out[4] = cellOwnSum(out, 4);
}

// Register 02's answer: n 06 02 St X4 X3 X2 X1 sum. X4 bit 7 is the sign, its
// low nibble the division code; X3 X2 X1 count divisions.
inline bool cellOwnParseWeight(const uint8_t *f, size_t len, CellReading *out) {
  if (len < CELL_OWN_WEIGHT_LEN) return false;
  if (f[1] != CELL_OWN_FN_REPLY || f[2] != CELL_OWN_REG_WEIGHT) return false;
  if (!cellOwnFrameOk(f, CELL_OWN_WEIGHT_LEN)) return false;
  const uint8_t code = f[4] & CELL_OWN_CODE_MASK;
  if (code >= CELL_OWN_DIVISION_CODES) return false;
  const int64_t count = ((int64_t)f[5] << 16) | ((int64_t)f[6] << 8) | f[7];
  const int64_t micro = count * CELL_OWN_DIVISION_MICRO[code];
  out->micro = (f[4] & CELL_OWN_SIGN_BIT) ? -micro : micro;
  out->stable = (f[3] & CELL_OWN_ST_STABLE) != 0;
  out->decimals = 0xFF;
  return true;
}

// Millionths of the cell's unit as milligrams, the raw count the scale code
// works with (CAL_FACTOR_DEFAULT 1000 counts per gram). A cell counting in
// kilograms gives milligrams one to one; one counting in grams a thousandth.
// Clamped to what an int32 holds, far beyond any load the cell survives.
inline int32_t cellMicroToMg(int64_t micro, bool unit_is_kg) {
  const int64_t mg = unit_is_kg ? micro : micro / 1000;
  if (mg > INT32_MAX) return INT32_MAX;
  if (mg < INT32_MIN) return INT32_MIN;
  return (int32_t)mg;
}
