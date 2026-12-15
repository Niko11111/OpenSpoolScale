#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <strings.h>
#include <time.h>

#include "services/ams_slots.h"

// ============================================================
//  THE RUNNING JOB
//
//  Percentage, minutes left and layers of the print the AMS view names in
//  its header. Pure: the parsers hand in what their server sent, in the
//  server's own unit, and get back a value the struct may hold or
//  AMS_JOB_NA. The view asks amsJobShown() what to draw.
//
//  The three servers spell the same printer values differently:
//
//    FilaMan      job{progress, layer, total_layers, remaining_seconds}
//    BamBuddy     progress, remaining_time (minutes), layer_num, total_layers
//    AMS source   the printer's own mc_percent, mc_remaining_time (minutes),
//                 layer_num, total_layer_num; OpenSpoolman passes only
//                 mc_percent today
//
//  None of them clears a value when the job ends: BamBuddy still reports 73
//  layers on an idle printer, Bambu its 100 % until the next print. So a
//  value is only ever shown beside a state that says a job runs.
// ============================================================

// What the printer's state word means, across the spellings the drivers
// use. Bambu's gcode_state is RUNNING, PAUSE, FINISH, FAILED, IDLE, PREPARE
// and SLICING; a driver that normalises writes the participle instead.
// Matched without case, and anything else is PRINTER_OTHER, which the
// status line prints as it came.
enum PrinterActivity {
  PRINTER_OTHER, PRINTER_PRINTING, PRINTER_PAUSED, PRINTER_FINISHED,
  PRINTER_FAILED, PRINTER_IDLE, PRINTER_PREPARING
};

static inline PrinterActivity printerActivity(const char* st) {
  if (!st || !st[0]) return PRINTER_OTHER;
  static const struct { const char* word; PrinterActivity act; } WORDS[] = {
    { "RUNNING",   PRINTER_PRINTING  }, { "PRINTING",  PRINTER_PRINTING  },
    { "PAUSE",     PRINTER_PAUSED    }, { "PAUSED",    PRINTER_PAUSED    },
    { "FINISH",    PRINTER_FINISHED  }, { "FINISHED",  PRINTER_FINISHED  },
    { "COMPLETED", PRINTER_FINISHED  },
    { "FAILED",    PRINTER_FAILED    }, { "FAILURE",   PRINTER_FAILED    },
    { "ERROR",     PRINTER_FAILED    },
    { "IDLE",      PRINTER_IDLE      }, { "READY",     PRINTER_IDLE      },
    { "PREPARE",   PRINTER_PREPARING }, { "PREPARING", PRINTER_PREPARING },
    { "SLICING",   PRINTER_PREPARING },
  };
  for (const auto& w : WORDS) {
    if (strcasecmp(st, w.word) == 0) return w.act;
  }
  return PRINTER_OTHER;
}

// Whether a job is under way, so its numbers mean something. Paused counts:
// the job is still there and its layer is the one it stopped at.
static inline bool amsJobRuns(PrinterActivity act) {
  return act == PRINTER_PRINTING || act == PRINTER_PAUSED;
}

#define AMS_JOB_SECONDS_PER_MIN 60L
// The most an int16_t holds, 22 days. A longer value is a broken report,
// not a print, and is dropped rather than wrapped.
#define AMS_JOB_MAX_MINUTES     INT16_MAX
#define AMS_JOB_MAX_LAYERS      INT16_MAX
#define AMS_JOB_MINUTES_PER_H   60

// Minutes left as BamBuddy and the printer report them.
static inline int16_t amsJobMinutes(long minutes) {
  if (minutes < 0 || minutes > AMS_JOB_MAX_MINUTES) return AMS_JOB_NA;
  return (int16_t)minutes;
}

// FilaMan counts seconds. Rounded up, so the last 40 seconds read "1 min"
// and not "0 min" beside a job that is still printing.
static inline int16_t amsJobMinutesFromSeconds(long seconds) {
  if (seconds < 0 || seconds > AMS_JOB_MAX_MINUTES * AMS_JOB_SECONDS_PER_MIN) return AMS_JOB_NA;
  return amsJobMinutes((seconds + AMS_JOB_SECONDS_PER_MIN - 1) / AMS_JOB_SECONDS_PER_MIN);
}

// The layer pair, both or neither: "120 of 300" needs the two, and a layer
// past the total or a total of zero is a report that does not add up.
// Layer 0 stays, Bambu reports it while the first layer is laid down.
static inline void amsJobSetLayers(AmsSlotState& s, long layer, long total) {
  const bool fits = total > 0 && total <= AMS_JOB_MAX_LAYERS && layer >= 0 && layer <= total;
  s.job_layer  = fits ? (int16_t)layer : (int16_t)AMS_JOB_NA;
  s.job_layers = fits ? (int16_t)total : (int16_t)AMS_JOB_NA;
}

// What the header may draw, AMS_JOB_NA for whatever it must not.
struct AmsJobShown {
  int8_t  percent;
  int16_t remain_min;
  int16_t layer;
  int16_t layers;
};

static inline AmsJobShown amsJobShown(const AmsSlotState& s) {
  if (!s.connected || !amsJobRuns(printerActivity(s.state))) {
    return AmsJobShown{ AMS_JOB_NA, AMS_JOB_NA, AMS_JOB_NA, AMS_JOB_NA };
  }
  return AmsJobShown{ s.job_percent, s.job_remain_min, s.job_layer, s.job_layers };
}

// "1:23 h" or "45 min", empty for AMS_JOB_NA. Both patterns come from T(),
// so a language may order them its own way: fmt_hours takes hours and
// minutes, fmt_minutes the minutes alone.
static inline void amsJobFormatRemain(char* buf, size_t n, int16_t minutes,
                                      const char* fmt_hours, const char* fmt_minutes) {
  if (!buf || n == 0) return;
  buf[0] = '\0';
  if (minutes < 0) return;
  if (minutes < AMS_JOB_MINUTES_PER_H) {
    snprintf(buf, n, fmt_minutes, (int)minutes);
    return;
  }
  snprintf(buf, n, fmt_hours, (int)(minutes / AMS_JOB_MINUTES_PER_H),
           (int)(minutes % AMS_JOB_MINUTES_PER_H));
}

// ---- the end time ----------------------------------------------------
//
// "bis 14:35" is the clock at the fetch plus the minutes left. Bambu's
// minutes wobble (83, 82, 83) and a fetch lands anywhere inside a minute,
// so a fresh end time replaces the shown one only when the two are more
// than a minute apart; otherwise the line would flicker between 14:35 and
// 14:36. A paused job has no end time: the clock would run on while the
// printer stands, so it reads "--:--" and is worked out afresh on resume.

#define AMS_JOB_END_SLACK_S   60
// Before this year the clock runs from the epoch, not from the network
// (the same test the log's clockReady() makes).
#define AMS_JOB_CLOCK_SET_YEAR 2024
#define AMS_JOB_TM_YEAR_BASE   1900

// The end time to show, from the shown one and a fresh one; 0 for none.
static inline time_t amsJobEndKeep(time_t shown, time_t fresh) {
  if (fresh <= 0) return 0;
  if (shown <= 0) return fresh;
  const time_t gap = (fresh > shown) ? fresh - shown : shown - fresh;
  return gap > AMS_JOB_END_SLACK_S ? fresh : shown;
}

// The fresh end time a fetch at `now` gives; 0 when there is none to give.
static inline time_t amsJobEndFrom(time_t now, const AmsJobShown& j, bool paused) {
  if (paused || j.remain_min < 0 || now <= 0) return 0;
  return now + (time_t)j.remain_min * AMS_JOB_SECONDS_PER_MIN;
}

enum AmsJobEndKind {
  AMS_JOB_END_NONE,       // no clock or no minutes: the part is left out
  AMS_JOB_END_PAUSED,     // "bis --:--"
  AMS_JOB_END_TODAY,      // "bis 14:35"
  AMS_JOB_END_TOMORROW,   // "bis morgen 03:10"
  AMS_JOB_END_LATER,      // "bis 12.12. 03:10"
};

struct AmsJobEnd {
  AmsJobEndKind kind;
  int hour, minute;       // local time
  int mday, mon;          // day of month, month from 1
};

// Days since 1970-01-01 for a civil date (Howard Hinnant's days_from_civil),
// so "tomorrow" is a date one further, whatever the time zone and DST did.
static inline long amsJobDayNumber(int year, int mon, int mday) {
  const int y = year - (mon <= 2 ? 1 : 0);
  const long era = (y >= 0 ? y : y - 399) / 400;
  const long yoe = y - era * 400;
  const long doy = (153L * (mon + (mon > 2 ? -3 : 9)) + 2) / 5 + mday - 1;
  const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

static inline long amsJobDayOf(const struct tm& t) {
  return amsJobDayNumber(t.tm_year + AMS_JOB_TM_YEAR_BASE, t.tm_mon + 1, t.tm_mday);
}

// Which words the end time takes, in local time. `end` 0 means none.
static inline AmsJobEnd amsJobEnd(time_t now, time_t end, bool paused) {
  AmsJobEnd e{ AMS_JOB_END_NONE, 0, 0, 0, 0 };
  struct tm tn, te;
  localtime_r(&now, &tn);
  if (tn.tm_year + AMS_JOB_TM_YEAR_BASE < AMS_JOB_CLOCK_SET_YEAR) return e;
  if (paused) { e.kind = AMS_JOB_END_PAUSED; return e; }
  if (end <= 0) return e;
  localtime_r(&end, &te);
  const long days = amsJobDayOf(te) - amsJobDayOf(tn);
  e.kind   = days <= 0 ? AMS_JOB_END_TODAY : days == 1 ? AMS_JOB_END_TOMORROW : AMS_JOB_END_LATER;
  e.hour   = te.tm_hour;
  e.minute = te.tm_min;
  e.mday   = te.tm_mday;
  e.mon    = te.tm_mon + 1;
  return e;
}
