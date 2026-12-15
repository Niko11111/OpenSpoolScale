#include "services/empty_spool.h"

#include <math.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "services/auto_weight_state.h"
#include "services/empty_spool_rules.h"
#include "services/prefs_store.h"
#include "services/tare_chain.h"

bool  g_empty_spool_detect        = true;
float g_empty_spool_threshold_g   = EMPTY_SPOOL_THRESHOLD_DEFAULT_G;

// The reading the pending offer is for. Kept rather than re-read when the
// popup is built a pass later: the pad may have moved on since the settle.
static int   s_offer_spool_id = 0;
static float s_offer_gross_g  = 0.0f;

// "No" was answered for this spool at this reading. The offer stays silent
// until the weight moves by EMPTY_SPOOL_RECHANGE_G or another spool lies there.
static int   s_refused_spool_id = 0;
static float s_refused_gross_g  = -1.0f;

int   emptySpoolOfferSpoolId() { return s_offer_spool_id; }
float emptySpoolOfferGrossG()  { return s_offer_gross_g; }

void emptySpoolThresholdSet(float grams) {
  g_empty_spool_threshold_g = grams;
  prefsPutFloat("empty_threshold", grams);
}

void emptySpoolRefuse(int spool_id, float gross_g) {
  s_refused_spool_id = spool_id;
  s_refused_gross_g  = gross_g;
}

void emptySpoolConsider(float gross_g) {
  if (!g_empty_spool_detect) return;
  if (!sm_found || sm_archived || sm_id <= 0) return;
  // Only when the backend has a real empty spool weight. TARE_NONE or a 0 g
  // tare leaves the scale without a number to compare the pad against, and a
  // 0 g tare is exactly the case the pad-too-light guard below exists for.
  if (sm_tare_source == TARE_NONE || sm_spool_weight <= 0.0f) return;
  // A tag held to the reader without its spool reads as present over an empty
  // pad; the offer must not fire then (issue #102).
  if (autoWeightPadTooLight(gross_g, sm_spool_weight)) return;

  const float remaining = emptySpoolRemainingG(gross_g, sm_spool_weight, 0.0f);
  if (!emptySpoolShouldAsk(remaining, g_empty_spool_threshold_g, true)) return;
  // Not nagging: after "No" the same spool stays quiet until the weight moves.
  if (s_refused_spool_id == sm_id &&
      fabsf(gross_g - s_refused_gross_g) < EMPTY_SPOOL_RECHANGE_G) return;

  s_offer_spool_id = sm_id;
  s_offer_gross_g  = gross_g;
  empty_spool_show_pending = true;
}
