#pragma once

#include <lvgl.h>
#include <stddef.h>

// ============================================================
//  WHICH SIZE OF SPOOL?
//
//  The picker's question for a filament the database lists in two or more
//  weights: a button per size, over the list. Up to four stand below each
//  other, more go in two columns (Formfutura sells PLA in five). Its
//  buttons only park the answer; the picker takes it from its loop pass.
// ============================================================

// "1 kg", "2.3 kg", "750 g"; empty when the weight is unknown.
void dbPickWeightText(int grams, char* out, size_t out_size);

// Asks for one of the n entries from first on, over parent.
void dbPickSizeAsk(lv_obj_t* parent, int first, int n);
void dbPickSizeClose();

// The entry that was picked, and the question is closed; -1 while nothing
// was picked. Cancel closes it as well.
int dbPickSizeTake();
