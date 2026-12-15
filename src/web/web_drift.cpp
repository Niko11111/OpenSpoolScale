#include "web_drift.h"

#include <math.h>
#include <stdio.h>

#include "services/drift_watch.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

// The chart is drawn from the mirror, which holds at most DRIFT_RAM_MAX
// records, so the SVG is bounded no matter how long the device has run.

// How far a bar is scaled, in grams: everything is drawn against this ceiling
// so a single large correction does not flatten the rest into a line.
#define DRIFT_SCALE_G 5.0f
// The zero line's y and how far a full-scale bar reaches above and below it.
#define DRIFT_ZERO_Y 85.0f
#define DRIFT_HALF   60.0f

// One correction as a vertical bar from the zero line. Positive up, negative
// down; the width is the step minus a hair so neighbours do not touch.
static void bar(String &s, float x, float w, float g) {
  const float y1 = DRIFT_ZERO_Y - (g / DRIFT_SCALE_G) * DRIFT_HALF;
  char b[48];
  snprintf(b, sizeof(b), "<rect x='%.1f' y='%.1f' width='%.1f' height='%.1f'/>",
           x, y1 < DRIFT_ZERO_Y ? y1 : DRIFT_ZERO_Y, w, fabsf(DRIFT_ZERO_Y - y1));
  s += b;
}

static String driftSvg(const DriftRec *recs, uint16_t n) {
  const float left = 40.0f, right = 580.0f;
  const float span = n > 1 ? (float)(n - 1) : 1.0f;
  const float step = (right - left) / span;
  float bar_w = step * 0.62f;
  if (bar_w > 24.0f) bar_w = 24.0f;   // one record stays a thin bar, not a block
  if (bar_w < 2.0f)  bar_w = 2.0f;

  String s;
  s.reserve(96 + n * 56);
  s += F("<svg viewBox='0 0 600 150' role='img' aria-label='");
  s += T(STR_W_C_DRIFT);
  s += F("'>");
  // The zero line and the scale's top and bottom marks.
  s += F("<line x1='40' y1='85' x2='580' y2='85' stroke='var(--line)' stroke-width='1'/>");
  char m[40];
  snprintf(m, sizeof(m), "<text x='6' y='30' class='drt'>+%d g</text>",
           (int)DRIFT_SCALE_G);
  s += m;
  s += F("<text x='6' y='90' class='drt'>0</text>");
  snprintf(m, sizeof(m), "<text x='6' y='138' class='drt'>-%d g</text>",
           (int)DRIFT_SCALE_G);
  s += m;
  for (uint16_t i = 0; i < n; i++) {
    const float g = (float)recs[i].amount_cg / 100.0f;
    const float cx = (n == 1) ? (left + right) / 2.0f : left + i * step;
    bar(s, cx - bar_w / 2.0f, bar_w, g);
  }
  s += F("</svg>");
  return s;
}

String webDriftCard() {
  uint16_t n = 0;
  const DriftRec *recs = driftWatchMirror(&n);

  String h;
  h.reserve(8400);   // up to 128 bars, ~55 bytes each in the SVG
  h += F("<div class='card wide'><h2>");
  h += T(STR_W_C_DRIFT);
  h += F("</h2>");

  if (n == 0) {
    h += F("<p class='note'>");
    h += T(STR_W_DRIFT_EMPTY);
    h += F("</p>");
  } else {
    // The verdict is a pill like the rest of the status page: green while
    // quiet, amber once the zero wanders.
    const bool hint = driftWatchHint();
    h += F("<div class='row'><span class='k'>");
    h += T(STR_W_DRIFT_KEY);
    h += F("</span><span class='v'>");
    h += F("<span class='pill ");
    h += hint ? F("wr'>") : F("ok'>");
    h += hint ? T(STR_W_DRIFT_HINT) : T(STR_W_DRIFT_OK);
    h += F("</span>");
    h += F("</span></div>");
    h += F("<style>.drt{font-size:10px;fill:var(--ink-soft)}</style>");
    h += driftSvg(recs, n);
  }

  h += F("<p class='note'>");
  h += T(STR_W_DRIFT_NOTE);
  h += F("</p></div>");
  return h;
}
