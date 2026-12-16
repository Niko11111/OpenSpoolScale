#pragma once
#include <stdint.h>

// ============================================================
//  TAG WRITE / ERASE POPUP
//
//  Two questions that only make sense with a tag on the reader,
//  built the same way and answered the same way:
//
//   - after a link the user made on the device: put the spool
//     data on the tag as well
//   - after an unlink: take it off again
//
//  Both hand the work to tagWriteRequest() and report the
//  outcome as its own modal. The status line cannot be used for
//  that: appLoop() repaints it from the NFC poll later in the
//  same pass, so a result written there is gone unread.
//
//  Bambu and MIFARE tags never get here, neither can be written.
// ============================================================

// Asks whether to write the spool onto the tag. No HTTP and no NFC of its own,
// so it is safe to call from appLoop() right after a link.
void showTagWriteAskPopup(int spool_id);
// The same question for a given TagFormat instead of the one in Settings.
// TAG_FMT_CREALITY asks in its own words: a blank tag becomes a CFS tag.
// variant, Creality only: 0 = blank tag, 1 = own tag whose spool changed,
// 2 = original (or foreign) Creality tag on a spool that was refilled,
// 3 = the spool id onto an original tag. Variant 0 turns into 4 by itself
// when the probe found data under the factory key: the question then says
// what is on the card and asks before it is overwritten.
void showTagWriteAskPopupFmt(int spool_id, uint8_t fmt, uint8_t variant = 0);
// Whether the CFS write has been offered for this tag UID already.
bool tagCfsAskedFor(const char *uid);

// Asks whether to erase the tag as well. Parked rather than built, because the
// unlink that leads here runs inside an LVGL callback and tears down its own
// screen on the way out.
// Writes the tag for a spool that was just linked, with no question in front
// of it - what g_tagwrite_mode == TAGWRITE_ALWAYS asks for. The result is
// reported exactly as it is after a confirmed question.
void startTagWriteNoAsk(int spool_id);

void requestTagEraseAsk();
// The same, with the question already answered: after "release the tag" the
// tag on the reader is erased straight away. Same gate, so a Bambu tag, a
// MIFARE card or a tag without a record of ours is never touched. uid is the
// tag the question named, as g_tag.uid_str spells it: another tag lying
// there by now is left alone. Empty for "the one on the reader".
void requestTagEraseNow(const char* uid);

// The tag view's erase button. Its own words, because nothing was unlinked,
// and any NTAG that is not blank qualifies: a record this scale cannot read is
// as worth erasing as one it can. Built at once, so from appLoop() only.
void askTagEraseFromView();

// Checks the tag on the reader against the spool it is bound to and offers to
// write it again when the two disagree. Loop task only - it fetches the spool.
// Does nothing unless g_tagmismatch_ask is on.
void tagMismatchTick();

// After a spool was linked to a maker's own tag: the same question, only when
// the two disagree, whatever g_tagmismatch_ask says. Loop task only.
void askMakersTagIfDiffers(int spool_id);

bool isTagWritePopupOpen();

// A tag was put down. When it is the one a write was cut short on
// (services/tag_pending.h), offers to finish it once the screen is free.
// Only a compare in RAM otherwise, so the scan pays nothing for it.
void tagUnfinishedNotice(const uint8_t* uid, uint8_t uid_len, const char* uid_str);

// Closes the overlay once the callback that asked for it has returned, starts
// the write or the erase, and shows the result when it is done. Called from
// appLoop() like the other deferred UI work.
void handleTagWritePopupDeferredActions();

// The write or rewrite question as the browser sees it: the spool it is about,
// 0 while none stands. An erase question is not offered there.
int  tagWriteAskSpool();
bool tagWriteAskIsRewrite();
// The CFS question standing (a CfsAsk), -1 when the question is about another
// format or none stands, and what the tag holds for the HELD one, so the
// browser asks in the device's words.
int  tagWriteAskCfsVariant();
const char* tagWriteAskHeldText();
// The browser's answer, parked exactly like the buttons park theirs.
void tagWriteAskAnswer(bool yes);
