#pragma once

// The load cell's rated capacity on the display (issue #116): the picker the
// row in Spools & scale opens, the popup after a weight was refused, and the
// weight on the main screen in the out-of-range colour. The state behind all
// three is services/load_cell.h.

// Once per loop pass. Judges the load (loadCellNoteSample()), opens the
// picker on show_load_cell_pending, goes back to Spools & scale after a pick,
// shows why a weight was not saved, and keeps the colour of the main screen's
// weight in step with the load. Loop task only: it builds and deletes screens.
void loadCellUiTick();

// The first setup asks for the cell's size right after the calibration, done
// or put off. Called from the calibration's end (ui/factor_screen.cpp), an
// event: it only raises the flag, loadCellUiTick() builds the step.
void loadCellAskInSetup();
