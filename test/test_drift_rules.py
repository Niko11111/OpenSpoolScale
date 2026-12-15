"""Compile the production drift rules and run them against a simulated NOR
flash (erase sets a 4 kB sector to 0xFF, a write can only clear bits). Covers
the record encode/decode, a torn or foreign slot, the ring's first sector, a
full lap (wrap), power lost while writing and while erasing, and the three
verdict signals plus the minimum-record guard (services/drift_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/drift_rules.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

struct Sim {
  uint8_t mem[DRIFT_RING_SECTOR_BYTES];
  bool dead;
  bool glitch_write;   // the next write stops halfway and fails, the flash carries on
  bool glitch_erase;   // the next erase fails without touching anything
};

static bool simRead(void *c, uint32_t off, uint8_t *buf, uint32_t len) {
  Sim *s = (Sim *)c;
  assert(off + len <= DRIFT_RING_SECTOR_BYTES);
  memcpy(buf, s->mem + off, len);
  return true;
}

static bool simWrite(void *c, uint32_t off, const uint8_t *buf, uint32_t len) {
  Sim *s = (Sim *)c;
  assert(off + len <= DRIFT_RING_SECTOR_BYTES);
  if (s->dead) return false;
  for (uint32_t i = 0; i < len; i++) assert(s->mem[off + i] == 0xFF);   // never written twice
  uint32_t n = len;
  if (s->glitch_write) {
    s->glitch_write = false;
    for (uint32_t i = 0; i < len / 2; i++) s->mem[off + i] &= buf[i];
    return false;
  }
  for (uint32_t i = 0; i < n; i++) s->mem[off + i] &= buf[i];
  return true;
}

static bool simErase(void *c, uint32_t off, uint32_t len) {
  Sim *s = (Sim *)c;
  assert(off == 0 && len == DRIFT_RING_SECTOR_BYTES);
  if (s->dead) return false;
  if (s->glitch_erase) { s->glitch_erase = false; return false; }
  memset(s->mem, 0xFF, len);
  return true;
}

static DriftRec rec(uint16_t day, int amount_cg, int temp_c) {
  DriftRec r = { day, (int16_t)amount_cg, (int16_t)temp_c };
  return r;
}

static DriftRing makeRing(Sim &s) {
  DriftRing r;
  driftRingInit(&r, DriftRingFlash{ &s, simRead, simWrite, simErase });
  return r;
}

int main() {
  // ---- record ----
  DriftRec a = rec(20788, 125, 2150);
  uint8_t buf[DRIFT_REC_BYTES];
  driftEncode(a, buf);
  DriftRec back{};
  assert(driftDecode(buf, &back));
  assert(back.day == 20788 && back.amount_cg == 125 && back.temp_c == 2150);
  buf[3] ^= 0x08;                       // a flipped bit
  assert(!driftDecode(buf, &back));
  buf[3] ^= 0x08;
  buf[DRIFT_VER_AT] = DRIFT_REC_VERSION + 1;
  assert(!driftDecode(buf, &back));
  uint8_t erased[DRIFT_REC_BYTES];
  for (uint8_t &b : erased) b = 0xFF;
  assert(!driftDecode(erased, &back));

  // ---- ring: first sector, read back in order ----
  {
    Sim s; memset(s.mem, 0xFF, sizeof(s.mem)); s.dead = s.glitch_write = s.glitch_erase = false;
    DriftRing r = makeRing(s);
    assert(driftRingAppend(&r, rec(100, 50, 2100)));
    assert(driftRingAppend(&r, rec(100, -40, 2100)));
    assert(driftRingAppend(&r, rec(101, 60, 2110)));
    DriftRec out[DRIFT_RING_CAPACITY];
    bool complete = false;
    uint16_t n = driftRingRead(&r, out, DRIFT_RING_CAPACITY, &complete);
    assert(complete && n == 3);
    assert(out[0].amount_cg == 50 && out[1].amount_cg == -40 && out[2].day == 101);

    // A fresh ring over the same flash scans to the same place.
    DriftRing r2 = makeRing(s);
    n = driftRingRead(&r2, out, DRIFT_RING_CAPACITY, &complete);
    assert(complete && n == 3);
    assert(r2.seq == 1 && r2.next == 4);
  }

  // ---- ring: a full lap wraps and erases, losing the oldest ----
  {
    Sim s; memset(s.mem, 0xFF, sizeof(s.mem)); s.dead = s.glitch_write = s.glitch_erase = false;
    DriftRing r = makeRing(s);
    for (uint16_t i = 0; i < DRIFT_RING_CAPACITY + 3; i++) {
      assert(driftRingAppend(&r, rec(100 + i, 1, 2000)));
    }
    DriftRec out[DRIFT_RING_CAPACITY];
    bool complete = false;
    uint16_t n = driftRingRead(&r, out, DRIFT_RING_CAPACITY, &complete);
    assert(complete && n == 3);          // only the three after the wrap survive
    assert(out[0].day == 100 + DRIFT_RING_CAPACITY);
    assert(r.seq == 2);                  // wrapped once
  }

  // ---- ring: power lost while writing a record ----
  {
    Sim s; memset(s.mem, 0xFF, sizeof(s.mem)); s.dead = s.glitch_write = s.glitch_erase = false;
    DriftRing r = makeRing(s);
    assert(driftRingAppend(&r, rec(100, 50, 2100)));
    s.glitch_write = true;
    assert(!driftRingAppend(&r, rec(100, 60, 2100)));   // torn
    // The torn slot is used up, not written again.
    assert(driftRingAppend(&r, rec(100, 70, 2100)));
    DriftRec out[DRIFT_RING_CAPACITY];
    bool complete = false;
    uint16_t n = driftRingRead(&r, out, DRIFT_RING_CAPACITY, &complete);
    assert(complete && n == 2);
    assert(out[0].amount_cg == 50 && out[1].amount_cg == 70);
  }

  // ---- ring: power lost while erasing ----
  {
    Sim s; memset(s.mem, 0xFF, sizeof(s.mem)); s.dead = s.glitch_write = s.glitch_erase = false;
    DriftRing r = makeRing(s);
    for (uint16_t i = 0; i < DRIFT_RING_CAPACITY; i++) assert(driftRingAppend(&r, rec(100, 1, 2000)));
    s.glitch_erase = true;
    assert(!driftRingAppend(&r, rec(200, 1, 2000)));   // the wrap fails
    // The sector still holds the old header; the next call reads it again and
    // recovers by re-opening rather than guessing.
    DriftRing r2 = makeRing(s);
    DriftRec out[DRIFT_RING_CAPACITY];
    bool complete = false;
    uint16_t n = driftRingRead(&r2, out, DRIFT_RING_CAPACITY, &complete);
    assert(complete && n == DRIFT_RING_CAPACITY);
    assert(driftRingAppend(&r2, rec(200, 1, 2000)));
  }

  // ---- verdict: the minimum-record guard ----
  assert(driftVerdict(nullptr, 0) == DRIFT_OK);
  DriftRec few[2] = { rec(100, 500, 2100), rec(101, 500, 2100) };
  assert(driftVerdict(few, 2) == DRIFT_OK);

  // ---- verdict: limit hits (5 g corrections) ----
  {
    DriftRec r[8];
    for (int i = 0; i < 8; i++) r[i] = rec(100 + i, 495, 2100);   // 4.95 g, a hair under the 5 g band
    assert(driftVerdict(r, 8) == DRIFT_HINT);                     // 7 of them in the window
  }

  // ---- verdict: growing week total ----
  {
    DriftRec r[10];
    for (int i = 0; i < 5; i++) r[i] = rec(100 + i, 40, 2100);    // previous week: 2.0 g total
    for (int i = 0; i < 5; i++) r[5 + i] = rec(107 + i, 200, 2100); // this week: 10.0 g total
    assert(driftVerdict(r, 10) == DRIFT_HINT);                    // grew by 8 g >= 5 g
  }

  // ---- verdict: a first week with no baseline is not "growth" ----
  {
    DriftRec r[6];
    for (int i = 0; i < 6; i++) r[i] = rec(200 + i, 120, 2100);   // 7.2 g this week alone
    assert(driftVerdict(r, 6) == DRIFT_OK);   // no prior week to compare against
  }

  // ---- verdict: a jump the temperature does not explain ----
  {
    DriftRec r[4] = {
      rec(100, 30, 2100), rec(101, 20, 2110),
      rec(102, 350, 2115),   // a 3.5 g jump while the room moved 0.05 C
      rec(103, 20, 2115),
    };
    assert(driftVerdict(r, 4) == DRIFT_HINT);
  }

  // ---- verdict: quiet corrections following the room temperature ----
  {
    DriftRec r[6] = {
      rec(100, 50, 1900), rec(100, -30, 1910),
      rec(101, 60, 2100), rec(101, 40, 2110),
      rec(102, 70, 2300), rec(102, -50, 2310),
    };
    assert(driftVerdict(r, 6) == DRIFT_OK);
  }

  // ---- verdict: no temperature sensor - the jump rule stays quiet ----
  {
    DriftRec r[6];
    for (int i = 0; i < 6; i++) r[i] = rec(100 + i, 50, DRIFT_NO_TEMP);
    // Small corrections (0.5 g each, 3 g over the week): no limit hits, no
    // growth, and without temperatures the jump rule cannot run.
    assert(driftVerdict(r, 6) == DRIFT_OK);
  }

  std::printf("drift rules ok\n");
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "test.cpp"
    binary = Path(tmp) / "test"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("drift rules ok")
