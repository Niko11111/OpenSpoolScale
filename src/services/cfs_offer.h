#pragma once

#include <stddef.h>
#include <stdint.h>

#include "services/cfs_offer_rules.h"

// ============================================================
//  CREALITY CFS: WHAT THE TAG ON THE READER ALLOWS
//
//  The rules of cfs_offer_rules.h applied to a real tag: the device's tag
//  card and the browser's tag page ask here whether a MIFARE tag may be
//  written or erased as CFS and which question comes first, so the two
//  never decide it twice. Everything is answered from what the loop task
//  already read (tag cache, family, factory-key probe, last CFS record);
//  nothing here touches the reader. Loop task only.
// ============================================================

// The format a card shows for this tag: the cached one, and "blank" for a
// MIFARE tag known to be empty, which the cache calls "unsupported".
void cfsShownFormat(const char* uid_str, uint8_t kind, const char* cached_fmt,
                    char* out, size_t out_size);

// The tag the cache holds, by the rules: writable as CFS, erasable, shown
// as blank.
bool cfsWritableOnReader();
// The same rule for a tag as a card shows it: the MIFARE format the scale
// writes now (mifareWriteFormat()) may be written onto it.
bool mifareWritableShown(bool is_mifare, const char* shown_fmt, bool held);
bool cfsErasableOnReader();
bool cfsReaderShowsBlank();

// Whether this MIFARE tag opened with the factory key and holds data
// (mifareFactoryHeld()).
bool cfsHeldData(const char* uid_str);

// The question before spool_id is written onto the tag uid_str that shows
// shown_fmt (a CfsAsk). A CFS record is compared with the spool, which
// fetches it from the backend.
uint8_t cfsAskFor(int spool_id, const char* uid_str, const char* shown_fmt);

// What a tag on the factory key holds, in the user's language, for the
// question's "It holds %s": "an unfinished CFS record (PLA, #1144BB)", "the
// text 'ACCESS 0815'". False when the probe found it blank or never saw it.
bool cfsHeldText(const char* uid_str, char* out, size_t out_size);
