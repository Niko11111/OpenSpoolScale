#pragma once

#include <stdint.h>

// ============================================================
//  ACCURACY SELF-TEST - the repeatability verdict
// ============================================================
//
// The manual "Check accuracy" flow asks the owner to put any object on the pad
// and lift it off again, five times. What comes out is the spread of the five
// readings and the zero the pad returns to. Only the spread is judged here:
// a load cell that rubs on the case gives a steady but different reading each
// time, and the spread is what makes that visible without a reference weight.
//
// The thresholds are a starting point (the issue says they could follow the
// selected load cell capacity, see #116) and live here, beside the code that
// interprets them, so the host test (test/test_accuracy_rules.py) pins them.

enum AccuracyVerdict : uint8_t {
  ACCURACY_GOOD = 0,    // the scale repeats well
  ACCURACY_SLIGHT,      // a slight spread, check the clearance
  ACCURACY_LARGE,       // a large spread, check the mechanics
};

// How many times the object is placed and lifted (the issue: five).
#define ACCURACY_CYCLES 5
// The spread of the readings, in grams, that still reads as "repeats well".
#define ACCURACY_SPREAD_GOOD_G   1.0f
// Above this the spread reads as "large".
#define ACCURACY_SPREAD_LARGE_G  3.0f

// Classifies the spread of the readings, in grams.
inline AccuracyVerdict accuracyVerdict(float spread_g) {
  if (spread_g <= ACCURACY_SPREAD_GOOD_G) return ACCURACY_GOOD;
  if (spread_g <= ACCURACY_SPREAD_LARGE_G) return ACCURACY_SLIGHT;
  return ACCURACY_LARGE;
}

// Peak to peak spread of n readings: max - min. A negative reading counts as
// itself; only the repeatability matters, never the absolute value.
inline float accuracySpreadG(const float *r, uint8_t n) {
  if (n == 0) return 0.0f;
  float lo = r[0], hi = r[0];
  for (uint8_t i = 1; i < n; i++) {
    if (r[i] < lo) lo = r[i];
    if (r[i] > hi) hi = r[i];
  }
  return hi - lo;
}
