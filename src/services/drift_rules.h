#pragma once

#include <stdint.h>
#include <string.h>

#include "services/climate_day_rules.h"   // climateDayIndex, the CRC and the 16-bit helpers

// ============================================================
//  DRIFT WATCH - pure rules
// ============================================================
//
// Auto-tare quietly corrects the zero while the pad is empty. Every correction
// is one record: the day, the amount in grams and the room temperature. The
// records sit in a ring in the data partition (drift_watch.cpp) and are judged
// here: a cell that drifts more than usual shows up as a week total that
// grows, corrections pinned at the auto-tare limit, or a jump the temperature
// does not explain.
//
// Pure logic, no Arduino and no flash: the flash comes in as three functions,
// so the host test (test/test_drift_rules.py) runs both the record and the
// ring against a simulated NOR flash.

// ---- one record ----------------------------------------------------------
//
// Eight bytes. The amount is in centigrams (1/100 g) so a 5 g correction is
// 500 and int16 never overflows; the temperature in centi-Celsius. The layout
// version and a CRC-8 follow the six payload bytes, so a torn write or a
// foreign slot is refused rather than trusted.
constexpr uint8_t  DRIFT_REC_BYTES    = 8;
constexpr uint8_t  DRIFT_REC_VERSION  = 1;
constexpr uint16_t DRIFT_NO_TEMP      = 0x7FFF;   // no SHT4x: the temperature is unknown
constexpr uint8_t  DRIFT_VER_AT       = 6;
constexpr uint8_t  DRIFT_CRC_AT       = 7;

struct DriftRec {
  uint16_t day;        // days since 1970-01-01, local calendar
  int16_t  amount_cg;  // the correction in 1/100 g, signed
  int16_t  temp_c;     // room temperature in 1/100 C, DRIFT_NO_TEMP when unknown
};

inline void driftEncode(const DriftRec &r, uint8_t out[DRIFT_REC_BYTES]) {
  climateDayPut16(out, r.day);
  climateDayPut16(out + 2, (uint16_t)r.amount_cg);
  climateDayPut16(out + 4, (uint16_t)r.temp_c);
  out[DRIFT_VER_AT] = DRIFT_REC_VERSION;
  out[DRIFT_CRC_AT] = climateDayCrc(out, DRIFT_CRC_AT);
}

// False for an erased slot, a broken CRC or another layout.
inline bool driftDecode(const uint8_t in[DRIFT_REC_BYTES], DriftRec *r) {
  if (climateDayGet16(in) == CLIMATE_DAY_EMPTY) return false;
  if (in[DRIFT_VER_AT] != DRIFT_REC_VERSION) return false;
  if (climateDayCrc(in, DRIFT_CRC_AT) != in[DRIFT_CRC_AT]) return false;
  r->day      = climateDayGet16(in);
  r->amount_cg = (int16_t)climateDayGet16(in + 2);
  r->temp_c    = (int16_t)climateDayGet16(in + 4);
  return true;
}

// ---- the ring, one 4 kB sector ------------------------------------------
//
// Slot 0 is the header (magic, layout, a sequence number that grows with every
// wrap, CRC); the 511 slots behind it take one record each, in the order they
// happened. A sector full of records is erased and opened again, so the oldest
// go with it. That is the one place anything is erased: a slot once written is
// never touched again. Robust against power lost while writing a record or
// while erasing the sector, and against whatever the area held before - a
// sector without our header is never read.
constexpr uint32_t DRIFT_RING_SECTOR_BYTES  = 4096;
constexpr uint16_t DRIFT_RING_SLOTS         = DRIFT_RING_SECTOR_BYTES / DRIFT_REC_BYTES;   // 512
constexpr uint16_t DRIFT_RING_FIRST_REC     = 1;    // 0 is the header
constexpr uint16_t DRIFT_RING_CAPACITY      = DRIFT_RING_SLOTS - DRIFT_RING_FIRST_REC;     // 511

constexpr uint8_t  DRIFT_RING_MAGIC[4]      = { 'D', 'R', 'F', 'T' };
constexpr uint8_t  DRIFT_RING_LAYOUT        = 1;
constexpr uint8_t  DRIFT_RING_LAYOUT_AT     = 4;
constexpr uint8_t  DRIFT_RING_SEQ_AT        = 5;

static_assert(DRIFT_RING_SECTOR_BYTES % DRIFT_REC_BYTES == 0, "a sector is whole records");

struct DriftRingFlash {
  void *ctx;
  bool (*read)(void *ctx, uint32_t offset, uint8_t *buf, uint32_t len);
  bool (*write)(void *ctx, uint32_t offset, const uint8_t *buf, uint32_t len);
  bool (*erase)(void *ctx, uint32_t offset, uint32_t len);
};

struct DriftRing {
  DriftRingFlash flash;
  bool     scanned;
  uint16_t seq;    // the header's sequence number, 0 before the first format
  uint16_t next;   // the slot the next record goes into, DRIFT_RING_SLOTS when full
};

inline void driftRingInit(DriftRing *r, const DriftRingFlash &flash) {
  memset(r, 0, sizeof(*r));
  r->flash = flash;
}

inline uint32_t driftRingSlotOffset(uint16_t slot) {
  return (uint32_t)slot * DRIFT_REC_BYTES;
}

inline void driftRingHeaderEncode(uint16_t seq, uint8_t out[DRIFT_REC_BYTES]) {
  memset(out, 0xFF, DRIFT_REC_BYTES);
  memcpy(out, DRIFT_RING_MAGIC, sizeof(DRIFT_RING_MAGIC));
  out[DRIFT_RING_LAYOUT_AT] = DRIFT_RING_LAYOUT;
  climateDayPut16(out + DRIFT_RING_SEQ_AT, seq);
  out[DRIFT_CRC_AT] = climateDayCrc(out, DRIFT_CRC_AT);
}

// False for anything but a header of this layout. The header is erased-flash
// except for what it writes, so a torn write still decodes while its CRC does
// not.
inline bool driftRingHeaderDecode(const uint8_t in[DRIFT_REC_BYTES], uint16_t *seq) {
  if (memcmp(in, DRIFT_RING_MAGIC, sizeof(DRIFT_RING_MAGIC)) != 0) return false;
  if (in[DRIFT_RING_LAYOUT_AT] != DRIFT_RING_LAYOUT) return false;
  if (climateDayCrc(in, DRIFT_CRC_AT) != in[DRIFT_CRC_AT]) return false;
  *seq = climateDayGet16(in + DRIFT_RING_SEQ_AT);
  return true;
}

inline bool driftRingSlotErased(const uint8_t *slot) {
  for (uint8_t i = 0; i < DRIFT_REC_BYTES; i++) {
    if (slot[i] != 0xFF) return false;
  }
  return true;
}

// Scans the sector once: reads the header, then finds the slot after the last
// one written. False on a flash error, and then tried again by the next call.
inline bool driftRingScan(DriftRing *r) {
  if (r->scanned) return true;
  uint8_t h[DRIFT_REC_BYTES];
  if (!r->flash.read(r->flash.ctx, driftRingSlotOffset(0), h, sizeof(h))) return false;
  // A header that does not decode (a torn write, a foreign sector) means "no
  // header yet": seq stays 0 and the next append formats the sector. NOR reads
  // are deterministic, so there is nothing a second read would change.
  if (!driftRingHeaderDecode(h, &r->seq)) r->seq = 0;
  // The next record goes after the last non-erased slot. A record torn by a
  // power loss still counts as used, so it is never written twice.
  uint8_t buf[DRIFT_REC_BYTES];
  r->next = DRIFT_RING_FIRST_REC;
  for (uint16_t s = DRIFT_RING_FIRST_REC; s < DRIFT_RING_SLOTS; s++) {
    if (!r->flash.read(r->flash.ctx, driftRingSlotOffset(s), buf, sizeof(buf))) return false;
    if (!driftRingSlotErased(buf)) r->next = s + 1;
  }
  r->scanned = true;
  return true;
}

// Erases the sector and writes its header, read back to be sure: a header that
// does not stand would leave the sector out at the next boot.
inline bool driftRingFormat(DriftRing *r, uint16_t seq) {
  if (!r->flash.erase(r->flash.ctx, 0, DRIFT_RING_SECTOR_BYTES)) return false;
  uint8_t h[DRIFT_REC_BYTES], back[DRIFT_REC_BYTES];
  driftRingHeaderEncode(seq, h);
  if (!r->flash.write(r->flash.ctx, driftRingSlotOffset(0), h, sizeof(h))) return false;
  if (!r->flash.read(r->flash.ctx, driftRingSlotOffset(0), back, sizeof(back))) return false;
  return memcmp(h, back, sizeof(h)) == 0;
}

// Opens the sector: first time with seq 1, on a wrap with the next number.
inline bool driftRingOpen(DriftRing *r) {
  const bool first = r->seq == 0;
  const uint16_t seq = first ? 1 : r->seq + 1;
  if (!driftRingFormat(r, seq)) {
    r->scanned = false;   // what the flash holds now is unknown: read it again
    return false;
  }
  r->seq = seq;
  r->next = DRIFT_RING_FIRST_REC;
  return true;
}

// Appends one record. A sector with no header yet, or one full of records, is
// opened first - so the header exists before the first record, and a full ring
// is erased and opened again with the oldest records going with it. A failed
// write still uses up its slot.
inline bool driftRingAppend(DriftRing *r, const DriftRec &rec) {
  if (!driftRingScan(r)) return false;
  if (r->seq == 0 || r->next >= DRIFT_RING_SLOTS) {
    if (!driftRingOpen(r)) return false;
  }
  uint8_t b[DRIFT_REC_BYTES];
  driftEncode(rec, b);
  const uint32_t at = driftRingSlotOffset(r->next);
  r->next++;
  return r->flash.write(r->flash.ctx, at, b, sizeof(b));
}

// Every record, oldest first. *complete is false when part of the flash could
// not be read, so the caller does not take a short list for the whole.
inline uint16_t driftRingRead(DriftRing *r, DriftRec *out, uint16_t cap, bool *complete) {
  *complete = driftRingScan(r);
  if (!*complete) return 0;
  uint8_t buf[DRIFT_REC_BYTES];
  uint16_t n = 0;
  for (uint16_t s = DRIFT_RING_FIRST_REC; s < DRIFT_RING_SLOTS && n < cap; s++) {
    if (!r->flash.read(r->flash.ctx, driftRingSlotOffset(s), buf, sizeof(buf))) {
      *complete = false;
      continue;
    }
    if (driftDecode(buf, &out[n])) n++;
  }
  return n;
}

// ---- the verdict ---------------------------------------------------------
//
// Three signals, each one a named constant. A hint is raised when any of them
// fires; a pad that merely follows the room temperature fires none. The
// thresholds are a starting point (the issue: they could follow the load cell
// capacity) and the host test pins them.

// A correction at the auto-tare limit: the cell needed more than the 5 g it
// was allowed. A hair under, so a value clamped at the band reads as a hit.
#define DRIFT_LIMIT_G         4.9f
// How far back the counters look, in days.
#define DRIFT_WINDOW_DAYS     7
// This many limit-hits inside the window raise the hint.
#define DRIFT_LIMIT_HITS      5
// A single correction this large, with the room temperature steady, is a jump
// the physics does not explain.
#define DRIFT_JUMP_G          3.0f
#define DRIFT_JUMP_TEMP_C     1.0f
// The week total grows by this much over the week before it.
#define DRIFT_GROW_G          5.0f
// Fewer records than this are not judged: noise, not evidence.
#define DRIFT_MIN_RECORDS     3

enum DriftVerdict : uint8_t {
  DRIFT_OK = 0,
  DRIFT_HINT,
};

// The absolute amount in grams of one record.
inline float driftAbsG(const DriftRec &r) {
  const float g = (float)r.amount_cg / 100.0f;
  return g < 0.0f ? -g : g;
}

// The absolute total, in grams, of the records inside [end_day - days + 1,
// end_day], how many of them hit the limit, and how many records that window
// held at all. The count is what tells "no corrections that week" (a healthy
// quiet cell) from "corrections summing to zero" (not a thing that happens).
struct DriftWindowSum {
  float    total;
  uint16_t hits;
  uint16_t count;
};

inline DriftWindowSum driftWindow(const DriftRec *recs, uint16_t n, uint16_t end_day,
                                  uint16_t days) {
  DriftWindowSum out = { 0.0f, 0, 0 };
  if (end_day < days - 1) return out;
  const uint16_t first = (uint16_t)(end_day - days + 1);
  for (uint16_t i = 0; i < n; i++) {
    if (recs[i].day < first || recs[i].day > end_day) continue;
    const float g = driftAbsG(recs[i]);
    out.total += g;
    out.count++;
    if (g >= DRIFT_LIMIT_G) out.hits++;
  }
  return out;
}

// A correction much larger than the temperature change can explain: the room
// moved by less than DRIFT_JUMP_TEMP_C between two records, yet one of them is
// a jump. Only judged where both records carry a temperature.
inline bool driftJumpWithoutTemp(const DriftRec *recs, uint16_t n) {
  int16_t prev_temp = DRIFT_NO_TEMP;
  for (uint16_t i = 0; i < n; i++) {
    const bool has_prev = prev_temp != DRIFT_NO_TEMP;
    if (recs[i].temp_c != DRIFT_NO_TEMP) {
      if (has_prev && driftAbsG(recs[i]) >= DRIFT_JUMP_G) {
        float moved = (float)(recs[i].temp_c - prev_temp) / 100.0f;
        if (moved < 0.0f) moved = -moved;
        if (moved < DRIFT_JUMP_TEMP_C) return true;
      }
      prev_temp = recs[i].temp_c;
    }
  }
  return false;
}

// The whole judgement. `recs` is oldest first (as the ring hands them over).
inline DriftVerdict driftVerdict(const DriftRec *recs, uint16_t n) {
  if (n < DRIFT_MIN_RECORDS) return DRIFT_OK;
  const uint16_t end_day = recs[n - 1].day;
  const DriftWindowSum now = driftWindow(recs, n, end_day, DRIFT_WINDOW_DAYS);
  if (now.hits >= DRIFT_LIMIT_HITS) return DRIFT_HINT;
  // The growth signal needs a baseline: only compare against a week that
  // actually had corrections, or a quiet first week reads as "grew".
  const DriftWindowSum prev =
      driftWindow(recs, n, (uint16_t)(end_day - DRIFT_WINDOW_DAYS), DRIFT_WINDOW_DAYS);
  if (prev.count > 0 && now.total - prev.total >= DRIFT_GROW_G) return DRIFT_HINT;
  if (driftJumpWithoutTemp(recs, n)) return DRIFT_HINT;
  return DRIFT_OK;
}
