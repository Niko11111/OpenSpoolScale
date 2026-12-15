"""Compile the production job rules of the AMS view and check them: minutes
from FilaMan's seconds and from BamBuddy's minutes, a layer pair that does
not add up, the values an idle printer keeps from its last job (BamBuddy
1.3.3 on 08.12.2026: IDLE, 0 %, 0 min, layer 0 of 73) and the "1:23 h" and
"45 min" the header writes, and the end time beside them: kept within a
minute, "--:--" while paused, "tomorrow" across midnight and DST."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r'''
#include "services/ams_job.h"
#include <cassert>
#include <cstdlib>
#include <cstring>

static AmsSlotState running(const char* state) {
  AmsSlotState s{};
  s.connected = true;
  strncpy(s.state, state, sizeof(s.state) - 1);
  s.job_percent = 42;
  s.job_remain_min = amsJobMinutes(83);
  amsJobSetLayers(s, 120, 300);
  return s;
}

static void defaults() {
  // A struct reset with {} says "not reported", never "0 min, layer 0 of 0".
  const AmsSlotState s{};
  assert(s.job_remain_min == AMS_JOB_NA);
  assert(s.job_layer == AMS_JOB_NA);
  assert(s.job_layers == AMS_JOB_NA);
}

static void minutes() {
  assert(amsJobMinutes(0) == 0);
  assert(amsJobMinutes(83) == 83);
  assert(amsJobMinutes(-1) == AMS_JOB_NA);
  assert(amsJobMinutes(40000) == AMS_JOB_NA);
  // FilaMan's seconds, rounded up.
  assert(amsJobMinutesFromSeconds(0) == 0);
  assert(amsJobMinutesFromSeconds(1) == 1);
  assert(amsJobMinutesFromSeconds(60) == 1);
  assert(amsJobMinutesFromSeconds(61) == 2);
  assert(amsJobMinutesFromSeconds(4980) == 83);
  assert(amsJobMinutesFromSeconds(-5) == AMS_JOB_NA);
  assert(amsJobMinutesFromSeconds(2000000000L) == AMS_JOB_NA);
}

static void layers() {
  AmsSlotState s{};
  amsJobSetLayers(s, 120, 300);
  assert(s.job_layer == 120 && s.job_layers == 300);
  amsJobSetLayers(s, 0, 300);          // the first layer is under way
  assert(s.job_layer == 0 && s.job_layers == 300);
  amsJobSetLayers(s, 300, 300);
  assert(s.job_layer == 300 && s.job_layers == 300);
  amsJobSetLayers(s, 301, 300);        // past the total
  assert(s.job_layer == AMS_JOB_NA && s.job_layers == AMS_JOB_NA);
  amsJobSetLayers(s, 5, 0);            // no total known
  assert(s.job_layer == AMS_JOB_NA && s.job_layers == AMS_JOB_NA);
  amsJobSetLayers(s, -1, 300);
  assert(s.job_layer == AMS_JOB_NA && s.job_layers == AMS_JOB_NA);
  amsJobSetLayers(s, 5, 40000);
  assert(s.job_layer == AMS_JOB_NA && s.job_layers == AMS_JOB_NA);
}

static void shown() {
  AmsJobShown j = amsJobShown(running("RUNNING"));
  assert(j.percent == 42 && j.remain_min == 83 && j.layer == 120 && j.layers == 300);
  j = amsJobShown(running("PAUSE"));
  assert(j.percent == 42 && j.remain_min == 83 && j.layer == 120);
  j = amsJobShown(running("printing"));
  assert(j.layers == 300);

  // What an idle printer keeps from its last job is never shown.
  AmsSlotState idle{};
  idle.connected = true;
  strncpy(idle.state, "IDLE", sizeof(idle.state) - 1);
  idle.job_percent = 0;
  idle.job_remain_min = amsJobMinutes(0);
  amsJobSetLayers(idle, 0, 73);
  j = amsJobShown(idle);
  assert(j.percent == AMS_JOB_NA && j.remain_min == AMS_JOB_NA);
  assert(j.layer == AMS_JOB_NA && j.layers == AMS_JOB_NA);

  // Bambu's 100 % after the job ended, and a state word nobody knows.
  j = amsJobShown(running("FINISH"));
  assert(j.percent == AMS_JOB_NA && j.layers == AMS_JOB_NA);
  j = amsJobShown(running("unknown"));
  assert(j.percent == AMS_JOB_NA);
  j = amsJobShown(running(""));
  assert(j.remain_min == AMS_JOB_NA);

  // An offline printer's last report is not a running job.
  AmsSlotState off = running("RUNNING");
  off.connected = false;
  j = amsJobShown(off);
  assert(j.percent == AMS_JOB_NA && j.remain_min == AMS_JOB_NA && j.layer == AMS_JOB_NA);
}

static void format() {
  char b[16];
  amsJobFormatRemain(b, sizeof(b), 83, "%d:%02d h", "%d min");
  assert(strcmp(b, "1:23 h") == 0);
  amsJobFormatRemain(b, sizeof(b), 45, "%d:%02d h", "%d min");
  assert(strcmp(b, "45 min") == 0);
  amsJobFormatRemain(b, sizeof(b), 60, "%d:%02d h", "%d min");
  assert(strcmp(b, "1:00 h") == 0);
  amsJobFormatRemain(b, sizeof(b), 59, "%d:%02d h", "%d min");
  assert(strcmp(b, "59 min") == 0);
  amsJobFormatRemain(b, sizeof(b), 1505, "%d:%02d h", "%d min");
  assert(strcmp(b, "25:05 h") == 0);
  amsJobFormatRemain(b, sizeof(b), 0, "%d:%02d h", "%d min");
  assert(strcmp(b, "0 min") == 0);
  // A language that orders it its own way.
  amsJobFormatRemain(b, sizeof(b), 83, "%d h %02d", "%d min");
  assert(strcmp(b, "1 h 23") == 0);
  // Not reported: nothing at all, also over an old text.
  amsJobFormatRemain(b, sizeof(b), AMS_JOB_NA, "%d:%02d h", "%d min");
  assert(b[0] == '\0');
  // Cut to the buffer, never past it.
  char tiny[4];
  amsJobFormatRemain(tiny, sizeof(tiny), 83, "%d:%02d h", "%d min");
  assert(strcmp(tiny, "1:2") == 0);
}

static void activity() {
  assert(printerActivity("RUNNING") == PRINTER_PRINTING);
  assert(printerActivity("pause") == PRINTER_PAUSED);
  assert(printerActivity("FINISH") == PRINTER_FINISHED);
  assert(printerActivity("IDLE") == PRINTER_IDLE);
  assert(printerActivity("SLICING") == PRINTER_PREPARING);
  assert(printerActivity("unknown") == PRINTER_OTHER);
  assert(printerActivity(nullptr) == PRINTER_OTHER);
  assert(amsJobRuns(PRINTER_PRINTING) && amsJobRuns(PRINTER_PAUSED));
  assert(!amsJobRuns(PRINTER_PREPARING) && !amsJobRuns(PRINTER_FINISHED));
}

// 09.12.2026 12:00 UTC, 13:00 in Berlin.
static const time_t NOON = 1796817600;

static void endKeep() {
  assert(amsJobEndKeep(0, 0) == 0);
  assert(amsJobEndKeep(NOON, 0) == 0);                // the job is gone
  assert(amsJobEndKeep(0, NOON) == NOON);             // first fetch, or after a pause
  assert(amsJobEndKeep(NOON, NOON + 60) == NOON);     // a minute of wobble stays put
  assert(amsJobEndKeep(NOON, NOON - 60) == NOON);
  assert(amsJobEndKeep(NOON, NOON + 61) == NOON + 61);
  assert(amsJobEndKeep(NOON, NOON - 300) == NOON - 300);
}

static void endFrom() {
  AmsJobShown j{ 42, 83, 120, 300 };
  assert(amsJobEndFrom(NOON, j, false) == NOON + 83 * 60);
  assert(amsJobEndFrom(NOON, j, true) == 0);
  assert(amsJobEndFrom(0, j, false) == 0);
  j.remain_min = AMS_JOB_NA;
  assert(amsJobEndFrom(NOON, j, false) == 0);
}

static void endWords() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
  AmsJobEnd e = amsJobEnd(NOON, NOON + 95 * 60, false);
  assert(e.kind == AMS_JOB_END_TODAY && e.hour == 14 && e.minute == 35);
  e = amsJobEnd(NOON, NOON + (14 * 60 + 10) * 60, false);   // 03:10 next morning
  assert(e.kind == AMS_JOB_END_TOMORROW && e.hour == 3 && e.minute == 10);
  e = amsJobEnd(NOON, NOON + (62 * 60 + 10) * 60, false);   // 03:10 two days on
  assert(e.kind == AMS_JOB_END_LATER && e.mday == 12 && e.mon == 12 && e.hour == 3);
  e = amsJobEnd(NOON, NOON + 3600, true);
  assert(e.kind == AMS_JOB_END_PAUSED);
  e = amsJobEnd(NOON, 0, false);
  assert(e.kind == AMS_JOB_END_NONE);
  // A clock not yet set by the network says nothing about when.
  e = amsJobEnd(3600, 7200, false);
  assert(e.kind == AMS_JOB_END_NONE);
  e = amsJobEnd(3600, 0, true);
  assert(e.kind == AMS_JOB_END_NONE);
  // Over the change to summer time: Saturday 27.03.2027 22:00 local, eight
  // hours on is 07:00 on Sunday, one hour lost, and still "tomorrow".
  const time_t sat = 1806181200;   // 27.03.2027 21:00 UTC
  e = amsJobEnd(sat, sat + 8 * 3600, false);
  assert(e.kind == AMS_JOB_END_TOMORROW && e.hour == 7);
  // New year: 31.12.2026 23:30 local to 00:30.
  const time_t eve = 1798756200;   // 31.12.2026 22:30 UTC
  e = amsJobEnd(eve, eve + 3600, false);
  assert(e.kind == AMS_JOB_END_TOMORROW && e.mday == 1 && e.mon == 1);
}

int main() {
  defaults();
  minutes();
  layers();
  shown();
  format();
  activity();
  endKeep();
  endFrom();
  endWords();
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
print("AMS job rules tests passed")
