#pragma once
// ============================================================================
//  ams_job_row.h - the running print in the AMS view's header
//
//  Two lines under the title. The status line names the job and gets its
//  time appended here: "druckt 42% - 1:23 h - bis 14:35", "bis --:--" while
//  paused. The row below it holds the layer ("120/300") and a bar across the
//  rest of the width, amber while paused, the bar alone when the server sends
//  no layers. Both only while a job runs (amsJobShown() in ams_job.h).
//
//  The row is two objects on the view's screen, built on the first job and
//  hidden rather than freed between jobs; they go with the screen.
// ============================================================================

#include <lvgl.h>
#include <stddef.h>

#include "services/ams_slots.h"

// What the row adds below the status row, and so how far the grid moves down.
#define AMS_JOB_ROW_H  18

// Where the row may draw: from left to right, its top at y.
struct AmsJobRowArea {
  int left;
  int right;
  int y;
};

// Appends " - 1:23 h - bis 14:35" to the status text of a running job.
// Nothing for a printer that runs no job. Keeps the end time from the last
// call unless the fresh one moved by more than a minute (amsJobEndKeep()).
void amsJobAppendTimes(char* what, size_t n, const AmsSlotState& s);

// Shows, updates or hides the row for this state.
void amsJobRowUpdate(lv_obj_t* scr, const AmsSlotState& s, const AmsJobRowArea& a);

// The height the row takes now: AMS_JOB_ROW_H while shown, otherwise 0.
int amsJobRowHeight();

// Moves the row, when the status row moved (the printer chip's air).
void amsJobRowPlace(const AmsJobRowArea& a);

// Hides the row while the status line says something else (loading failed,
// no printer, no AMS).
void amsJobRowHide();

// The page went: the objects went with it, and the end time is forgotten.
void amsJobRowForget();
