#pragma once

// The repeatability self-test, from the scale menu's "Check accuracy" row.
//
// The owner puts any object on the pad and lifts it off again, five times.
// What comes out is the spread of the five readings and the zero the pad
// returns to; no reference weight is needed. The verdict is the pure logic in
// services/accuracy_rules.h.
//
// The flow is driven from the loop, not from the screen: scale_weight_g and
// the window spread are measured there, and a screen that polled them itself
// would judge a different window than the diagnosis does. The screen only
// builds the labels the loop writes into.

// Opens and starts the test. From the loop (show_accuracy_check_pending).
void showAccuracyCheck();
// One sample, from the scale block in appLoop(): weight and the peak to peak
// spread of the filter window. No-op while the test is not running.
void accuracyCheckTick(float weight_g, float spread_g);
// Closes the screen and returns to the scale menu. From the loop
// (accuracy_check_back_pending).
void accuracyCheckClose();
// Cancels and frees the screen without rebuilding the menu, for the global
// navigation that is already rebuilding everything (showMainScreen and
// showSettingsScreen).
void accuracyCheckForget();
// True while the test is on screen, so the loop knows the screen is there.
bool accuracyCheckVisible();
