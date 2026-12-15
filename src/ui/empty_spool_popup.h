#pragma once

// The empty-spool offer popup (issue #120): three answers to "the spool is
// empty". Built from the loop, never from the write path that noticed it.

// Shows the offer for `spool_id`, computed from the gross reading the settle
// parked. A stale offer - the spool left the pad meanwhile - is dropped.
void emptySpoolShow(int spool_id, float gross_g);

bool isEmptySpoolPopupOpen();

// Runs the answer a popup button parked (empty_spool_action_pending), from
// appLoop(): the archive, and the tag release after it.
void emptySpoolHandleActions();

// For hideAllOverlays(): closed, not hidden, so it leaves uiModalWaiting().
void emptySpoolClosePopups();
