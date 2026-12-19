#pragma once

#include <stdint.h>
#include <string.h>

#include "services/ams_job.h"
#include "services/ams_slots.h"

// ============================================================
//  THE AMS VIEW, KEPT CURRENT
//
//  An open AMS view asks the printer again on its own: every 30 seconds
//  while a job runs, so the time left and the layer move, every five
//  minutes otherwise. Pure: when the next fetch is due, and what a fresh
//  answer changes on the page. The view does the fetching and the drawing.
//
//  The fresh answer is compared field by field rather than as a block. A
//  block compare differs on nearly every fetch - the unit's temperature
//  moves by a tenth, and BamBuddy's bays carry no grams (the weights worker
//  lays them over afterwards) - and the grid would be rebuilt every time.
// ============================================================

#define AMS_REFRESH_JOB_MS   30000UL    // a job runs, or stands paused
#define AMS_REFRESH_IDLE_MS  300000UL   // nothing running; also the backoff's ceiling
// No touch for this long before a refresh: a grid rebuilt under a finger
// swallows the tap, and one rebuilt mid-scroll jumps.
#define AMS_REFRESH_QUIET_MS 3000UL

// How long after the last fetch the next one is due. A failed fetch doubles
// the wait, up to the idle interval, so a server that is down is not asked
// every 30 seconds for an hour.
static inline uint32_t amsRefreshIntervalMs(bool job_runs, uint8_t fails) {
  uint32_t ms = job_runs ? AMS_REFRESH_JOB_MS : AMS_REFRESH_IDLE_MS;
  for (uint8_t i = 0; i < fails && ms < AMS_REFRESH_IDLE_MS; i++) ms *= 2;
  return ms < AMS_REFRESH_IDLE_MS ? ms : AMS_REFRESH_IDLE_MS;
}

// What a fresh answer changes on the page.
enum AmsDiff {
  AMS_DIFF_NONE,      // nothing below the status row
  AMS_DIFF_HEADERS,   // only the climate and drying line above a unit
  AMS_DIFF_GRID,      // a bay, a unit or the feed: the grid is drawn again
};

static inline bool amsColorSame(const SpoolColor& a, const SpoolColor& b) {
  // Field by field: the struct has a padding byte that memcmp would read.
  return a.valid == b.valid && a.rgb == b.rgb && a.alpha == b.alpha;
}

// The same spool in the same bay: what decides whether grams carry over.
static inline bool amsTraySameSpool(const AmsSlotTray& a, const AmsSlotTray& b) {
  return a.tray_id == b.tray_id && a.exists == b.exists && a.spool_id == b.spool_id &&
         strcmp(a.name, b.name) == 0 && strcmp(a.type, b.type) == 0 &&
         amsColorSame(a.color, b.color);
}

// Everything a tile shows, its frame and its badge included.
static inline bool amsTraySame(const AmsSlotTray& a, const AmsSlotTray& b) {
  return amsTraySameSpool(a, b) && a.remain_g == b.remain_g && a.remain == b.remain &&
         a.active == b.active && a.hotend == b.hotend &&
         strcmp(a.color_name, b.color_name) == 0 && strcmp(a.backup_of, b.backup_of) == 0;
}

// The unit header's right hand side: climate and how far a drying cycle got.
static inline bool amsUnitHeaderSame(const AmsSlotUnit& a, const AmsSlotUnit& b) {
  return a.humidity == b.humidity && a.humidity_is_level == b.humidity_is_level &&
         a.temp_c10 == b.temp_c10 && a.drying == b.drying &&
         a.dry_minutes == b.dry_minutes && a.dry_target_c == b.dry_target_c;
}

// The chamber of an AMS 3H is drawn inside the grid (ams_rack.cpp): its
// readings, and a drying cycle, which a unit with a chamber shows there
// rather than in its header.
static inline bool amsChamberSame(const AmsSlotUnit& a, const AmsSlotUnit& b) {
  if (a.dryer_mask != b.dryer_mask) return false;
  if (!a.dryer_mask) return true;
  return a.dryer_temp_c10 == b.dryer_temp_c10 && a.dryer_humidity == b.dryer_humidity &&
         a.drying == b.drying && a.dry_minutes == b.dry_minutes &&
         a.dry_target_c == b.dry_target_c;
}

// The unit's place in the grid, its name, its chamber and its bays.
static inline bool amsUnitGridSame(const AmsSlotUnit& a, const AmsSlotUnit& b) {
  // A cycle starting or ending puts a frame around the unit's bays or takes
  // it away (ams_view.cpp), which only the grid can lay out.
  if (a.ams_id != b.ams_id || a.tray_count != b.tray_count || a.model != b.model ||
      a.is_ext != b.is_ext || a.is_ht != b.is_ht || strcmp(a.label, b.label) != 0 ||
      a.drying != b.drying || !amsChamberSame(a, b)) {
    return false;
  }
  for (uint8_t t = 0; t < a.tray_count && t < AMS_MAX_TRAYS; t++) {
    if (!amsTraySame(a.tray[t], b.tray[t])) return false;
  }
  return true;
}

// Whether the feed stroke is drawn: only while printing, not while paused.
static inline bool amsFeedShown(const AmsSlotState& s) {
  return printerActivity(s.state) == PRINTER_PRINTING;
}

static inline AmsDiff amsStateDiff(const AmsSlotState& was, const AmsSlotState& now) {
  if (was.unit_count != now.unit_count || amsFeedShown(was) != amsFeedShown(now)) {
    return AMS_DIFF_GRID;
  }
  bool headers = false;
  for (uint8_t u = 0; u < now.unit_count && u < AMS_UNITS_TOTAL; u++) {
    if (!amsUnitGridSame(was.unit[u], now.unit[u])) return AMS_DIFF_GRID;
    if (!amsUnitHeaderSame(was.unit[u], now.unit[u])) headers = true;
  }
  return headers ? AMS_DIFF_HEADERS : AMS_DIFF_NONE;
}

static inline const AmsSlotTray* amsFindTray(const AmsSlotState& s, uint8_t ams_id,
                                             uint8_t tray_id) {
  for (uint8_t u = 0; u < s.unit_count && u < AMS_UNITS_TOTAL; u++) {
    const AmsSlotUnit& unit = s.unit[u];
    if (unit.ams_id != ams_id) continue;
    for (uint8_t t = 0; t < unit.tray_count && t < AMS_MAX_TRAYS; t++) {
      if (unit.tray[t].tray_id == tray_id) return &unit.tray[t];
    }
  }
  return nullptr;
}

// The grams the weights worker laid over the last answer, kept for every bay
// that still holds the same spool and got none in the fresh answer. Without
// this a BamBuddy bay would fall back from "812 g" to "81%" every 30 seconds
// and be weighed again.
static inline void amsCarryGrams(const AmsSlotState& was, AmsSlotState& now) {
  for (uint8_t u = 0; u < now.unit_count && u < AMS_UNITS_TOTAL; u++) {
    AmsSlotUnit& unit = now.unit[u];
    for (uint8_t t = 0; t < unit.tray_count && t < AMS_MAX_TRAYS; t++) {
      AmsSlotTray& tray = unit.tray[t];
      if (tray.remain_g != AMS_REMAIN_NA || !tray.exists) continue;
      const AmsSlotTray* old = amsFindTray(was, unit.ams_id, tray.tray_id);
      if (old && amsTraySameSpool(*old, tray)) tray.remain_g = old->remain_g;
    }
  }
}

// A bay whose fill level the printer reports differently from the last
// answer. BamBuddy names no spool per bay (spool_id 0), so a spool swapped
// for one of the same name and colour looks like the same spool and keeps
// the old grams; its fill level gives it away, and the weights worker is
// started again. The same holds for the spool being printed from.
static inline bool amsRemainMoved(const AmsSlotState& was, const AmsSlotState& now) {
  for (uint8_t u = 0; u < now.unit_count && u < AMS_UNITS_TOTAL; u++) {
    const AmsSlotUnit& unit = now.unit[u];
    for (uint8_t t = 0; t < unit.tray_count && t < AMS_MAX_TRAYS; t++) {
      const AmsSlotTray* old = amsFindTray(was, unit.ams_id, unit.tray[t].tray_id);
      if (unit.tray[t].exists && (!old || old->remain != unit.tray[t].remain)) return true;
    }
  }
  return false;
}

// A bay with a spool and no grams: the weights worker is worth starting
// again after a fresh answer.
static inline bool amsGramsMissing(const AmsSlotState& s) {
  for (uint8_t u = 0; u < s.unit_count && u < AMS_UNITS_TOTAL; u++) {
    const AmsSlotUnit& unit = s.unit[u];
    for (uint8_t t = 0; t < unit.tray_count && t < AMS_MAX_TRAYS; t++) {
      if (unit.tray[t].exists && unit.tray[t].remain_g == AMS_REMAIN_NA) return true;
    }
  }
  return false;
}
