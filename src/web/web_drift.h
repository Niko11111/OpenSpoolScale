#pragma once

#include <Arduino.h>

// The zero-drift card on the status page: the auto-tare corrections of recent
// days as a small server-side chart, plus whether the zero drifts more than
// usual. No client script and no endpoint - the card is drawn from the in-RAM
// mirror in services/drift_watch.h, which the loop task both writes and serves,
// so it cannot be torn. The chart is the support aid: a screenshot of it shows
// what the cell has been doing without a log paste.
String webDriftCard();
