#pragma once

// Pure rules for the empty-spool offer (issue #120). No Arduino and no device
// state, so test/test_empty_spool_rules.py can run them on the host.

// The offer fires when the remaining filament - the gross reading minus the
// empty spool weight - is at or below this threshold. Whole grams, like the
// bag rows show. A real reel is easily 10-20 g off the catalog empty weight,
// so a truly empty spool can read a few grams negative: the check counts
// those too.
#define EMPTY_SPOOL_THRESHOLD_DEFAULT_G 10.0f
#define EMPTY_SPOOL_THRESHOLD_MAX_G     999.0f

// A weight moved this much since "No" counts as a new reading and asks again;
// below it the refusal stands so the same spool is not nagged.
#define EMPTY_SPOOL_RECHANGE_G 2.0f

// The remaining filament the offer compares. bag_g is 0 where no bag is set.
static inline float emptySpoolRemainingG(float gross_g, float spool_weight_g,
                                         float bag_g) {
  return gross_g - spool_weight_g - bag_g;
}

// Whether the offer should be asked for this reading. Negative remaining
// counts (see above), and has_tare is false when the backend supplied no
// empty spool weight, in which case the scale cannot tell and must not ask.
// The threshold is inclusive: a spool that reads exactly 0 g left is empty.
static inline bool emptySpoolShouldAsk(float remaining_g, float threshold_g,
                                       bool has_tare) {
  return has_tare && remaining_g <= threshold_g;
}
