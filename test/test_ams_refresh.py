"""Compile the production refresh rules of the AMS view and check them: the
30 second and 5 minute intervals and their backoff, which fresh answers
rebuild the grid and which only touch the unit headers or nothing, and the
grams the weights worker laid over a bay surviving a fresh BamBuddy answer
that carries none, weighed again once its fill level moves."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r'''
#include "services/ams_refresh.h"
#include <cassert>
#include <cstring>

static AmsSlotState two_units(const char* state) {
  AmsSlotState s{};
  s.connected = true;
  strncpy(s.state, state, sizeof(s.state) - 1);
  s.unit_count = 2;
  for (uint8_t u = 0; u < 2; u++) {
    AmsSlotUnit& unit = s.unit[u];
    unit.ams_id = u;
    unit.tray_count = 4;
    unit.temp_c10 = 245;
    unit.humidity = 2;
    for (uint8_t t = 0; t < 4; t++) {
      AmsSlotTray& tray = unit.tray[t];
      tray.tray_id = t;
      tray.exists = true;
      tray.spool_id = 10 * (u + 1) + t;
      strncpy(tray.name, "PLA Basic", sizeof(tray.name) - 1);
      strncpy(tray.type, "PLA", sizeof(tray.type) - 1);
      tray.color = SpoolColor{ 0x112233, 0xFF, true };
      tray.remain = 80;
      tray.remain_g = AMS_REMAIN_NA;
    }
  }
  s.unit[0].tray[1].active = true;
  return s;
}

static void intervals() {
  assert(amsRefreshIntervalMs(true, 0) == 30000UL);
  assert(amsRefreshIntervalMs(false, 0) == 300000UL);
  // A server that is down: 30 s, 60 s, 2 min, 4 min, then 5 min for good.
  assert(amsRefreshIntervalMs(true, 1) == 60000UL);
  assert(amsRefreshIntervalMs(true, 2) == 120000UL);
  assert(amsRefreshIntervalMs(true, 3) == 240000UL);
  assert(amsRefreshIntervalMs(true, 4) == 300000UL);
  assert(amsRefreshIntervalMs(true, 255) == 300000UL);
  assert(amsRefreshIntervalMs(false, 3) == 300000UL);
}

static void diffs() {
  const AmsSlotState was = two_units("RUNNING");
  AmsSlotState now = was;
  assert(amsStateDiff(was, now) == AMS_DIFF_NONE);

  // The job moved on: nothing below the status row changes.
  now.job_percent = 43;
  now.job_layer = 121;
  assert(amsStateDiff(was, now) == AMS_DIFF_NONE);

  // A tenth of a degree is the header's business only.
  now = was;
  now.unit[1].temp_c10 = 246;
  assert(amsStateDiff(was, now) == AMS_DIFF_HEADERS);
  // A cycle starting frames the unit's bays: the grid is laid out again.
  // While it runs, the minutes ticking down are the header's business.
  now = was;
  now.unit[0].drying = true;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  AmsSlotState drying = now;
  drying.unit[0].dry_minutes = 569;
  now = drying;
  now.unit[0].dry_minutes = 568;
  assert(amsStateDiff(drying, now) == AMS_DIFF_HEADERS);
  // The cycle ending takes the frame away again.
  now = drying;
  now.unit[0].drying = false;
  assert(amsStateDiff(drying, now) == AMS_DIFF_GRID);

  // The printer feeds from another bay: frame and stroke move.
  now = was;
  now.unit[0].tray[1].active = false;
  now.unit[1].tray[2].active = true;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);

  // Every other thing a tile shows.
  now = was; now.unit[1].tray[3].remain = 79;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  now = was; now.unit[1].tray[3].exists = false;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  now = was; now.unit[0].tray[0].color.rgb = 0x445566;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  now = was; now.unit[0].tray[0].hotend = AMS_HOTEND_LEFT;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  now = was; strncpy(now.unit[0].tray[0].backup_of, "B2", sizeof(now.unit[0].tray[0].backup_of) - 1);
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  now = was; now.unit_count = 1;
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  // An AMS 3H shows its chamber, and the chamber's drying, in the grid.
  AmsSlotState rack = was;
  rack.unit[0].dryer_mask = 0x0F;
  now = rack; now.unit[0].dryer_temp_c10 = 550;
  assert(amsStateDiff(rack, now) == AMS_DIFF_GRID);
  now = rack; now.unit[0].drying = true;
  assert(amsStateDiff(rack, now) == AMS_DIFF_GRID);
  now = rack; now.unit[0].dry_minutes = 118;
  assert(amsStateDiff(rack, now) == AMS_DIFF_GRID);
  // Without a chamber its readings are not drawn at all.
  now = was; now.unit[0].dryer_temp_c10 = 550;
  assert(amsStateDiff(was, now) == AMS_DIFF_NONE);

  // Paused: the feed stroke goes, so does the room kept for it.
  now = was;
  strncpy(now.state, "PAUSE", sizeof(now.state) - 1);
  assert(amsStateDiff(was, now) == AMS_DIFF_GRID);
  // Between two states without a feed, nothing.
  AmsSlotState idle = two_units("IDLE");
  AmsSlotState finished = idle;
  strncpy(finished.state, "FINISH", sizeof(finished.state) - 1);
  assert(amsStateDiff(idle, finished) == AMS_DIFF_NONE);
}

static void grams() {
  AmsSlotState was = two_units("RUNNING");
  was.unit[0].tray[0].remain_g = 812;   // laid over by the weights worker
  was.unit[1].tray[2].remain_g = 140;

  // BamBuddy's fresh answer carries no grams.
  AmsSlotState now = two_units("RUNNING");
  // A different spool went into unit 2, bay 3.
  now.unit[1].tray[2].spool_id = 99;
  amsCarryGrams(was, now);
  assert(now.unit[0].tray[0].remain_g == 812);
  assert(now.unit[1].tray[2].remain_g == AMS_REMAIN_NA);
  assert(now.unit[0].tray[1].remain_g == AMS_REMAIN_NA);
  // So the grid shows the same grams and only the new spool is weighed.
  was.unit[1].tray[2].remain_g = AMS_REMAIN_NA;
  was.unit[1].tray[2].spool_id = 99;
  assert(amsStateDiff(was, now) == AMS_DIFF_NONE);
  assert(amsGramsMissing(now));

  // A server that does send grams keeps its own figure.
  AmsSlotState fm = two_units("RUNNING");
  fm.unit[0].tray[0].remain_g = 790;
  AmsSlotState fm_was = fm;
  fm_was.unit[0].tray[0].remain_g = 812;
  amsCarryGrams(fm_was, fm);
  assert(fm.unit[0].tray[0].remain_g == 790);

  // A bay that was emptied takes nothing over.
  AmsSlotState gone = two_units("RUNNING");
  gone.unit[0].tray[0].exists = false;
  amsCarryGrams(was, gone);
  assert(gone.unit[0].tray[0].remain_g == AMS_REMAIN_NA);

  // BamBuddy names no spool (spool_id 0): an empty black PLA swapped for a
  // full one of the same name looks like the same spool and keeps its grams
  // for the moment, but the fill level moved, so it is weighed again.
  AmsSlotState bb_was = two_units("IDLE");
  bb_was.unit[0].tray[0].spool_id = 0;
  bb_was.unit[0].tray[0].remain = 5;
  bb_was.unit[0].tray[0].remain_g = 12;
  AmsSlotState bb_now = bb_was;
  bb_now.unit[0].tray[0].remain = 100;
  bb_now.unit[0].tray[0].remain_g = AMS_REMAIN_NA;
  assert(amsRemainMoved(bb_was, bb_now));
  amsCarryGrams(bb_was, bb_now);
  assert(bb_now.unit[0].tray[0].remain_g == 12);
  assert(!amsRemainMoved(bb_was, bb_was));
  // A bay that was not there before counts as moved.
  AmsSlotState fewer = bb_was;
  fewer.unit_count = 1;
  assert(amsRemainMoved(fewer, bb_was));

  // Every bay weighed: nothing left to start the worker for.
  AmsSlotState full = two_units("IDLE");
  for (uint8_t u = 0; u < 2; u++)
    for (uint8_t t = 0; t < 4; t++) full.unit[u].tray[t].remain_g = 500;
  assert(!amsGramsMissing(full));
  full.unit[1].tray[0].exists = false;
  full.unit[1].tray[0].remain_g = AMS_REMAIN_NA;
  assert(!amsGramsMissing(full));
}

int main() {
  intervals();
  diffs();
  grams();
  return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "test.cpp"
    cpp.write_text(source)
    binary = Path(tmp) / "test"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-I", str(root / "src"), str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("AMS refresh rules tests passed")
