#pragma once

#include <stddef.h>
#include <stdint.h>

#include "services/load_cell_rules.h"

// ============================================================
//  THE LOAD CELL'S RATED CAPACITY ON THE DEVICE (issue #116)
//
//  The decisions are in services/load_cell_rules.h. This side knows
//  where the load comes from, keeps the state between readings, writes
//  the log line, and is the one gate every weight a backend would get
//  from the pad goes through (loadCellMayWrite()).
// ============================================================

// The setting, an index into LOAD_CELL_KG: 0 is "not set". Kept by the
// settings table (services/settings_registry.cpp, id "cell_cap"), which
// loads it, writes it and shows it on the scale and in the browser.
extern uint8_t g_load_cell;

// The rated load in kg, 0 while not set.
uint16_t loadCellKg();

// Room for an option's name: "Nicht eingestellt" in the widest language.
#define LOAD_CELL_NAME_BYTES 32

// "Not set" or the size, "2 kg", in the current language: the picker's rows,
// the subtitle of the settings row, the browser's choice and the popup.
void loadCellOptionName(uint8_t option, char *out, size_t out_size);

// The raw zero of the last calibration, kept apart from the tare's zero.
// Saved by the calibration's own zero step (ui/factor_screen.cpp) and read
// once at boot (services/app_settings.cpp).
void loadCellSaveCalZero(int32_t raw);
void loadCellLoadCalZero();

// What the cell physically carries, in grams, for a reading of pad_g on the
// current zero. See the comment on the definition for why this is not the
// number on the screen.
float loadCellGrossG(float pad_g);

// Whether a calibration under this firmware left its own zero. Until then the
// load is counted from the tare's zero, as before (see loadCellGrossG()).
bool loadCellCalZeroKnown();

// Fed with the filtered reading from the loop. Updates the state, and logs the
// moment a limit is crossed on the way up and the moment the load is back
// under the rated load, never once per reading.
void loadCellNoteSample(float pad_g);

// The state the last reading left. LOAD_OK without a cell, without a scale,
// or on a scale that is not calibrated yet.
LoadCellState loadCellCurrent();

// The one gate for a weight on its way to a backend, any backend and any way
// there: by hand, the automatic weighing, the AMS report, bringing an
// archived spool back, an empty spool weight or an initial weight measured on
// the pad, and a new spool created with what lies on it (from a tag, or as a
// copy). False while the cell is out of range now, or when pad_g - the
// reading the value was taken from, negative when there is none - was out of
// range itself. A refusal is logged with `what` and raises a flag the loop
// turns into a popup (loadCellTakeRefusal()), so it is never silent. Loop task.
bool loadCellMayWrite(float pad_g, const char *what);

// The same judgement as loadCellMayWrite(), without the log line and the
// popup: for a caller that only decides whether to keep a reading for later.
bool loadCellOutOfRange(float pad_g);

// True once after a refusal, for the popup. Clears it.
bool loadCellTakeRefusal();
