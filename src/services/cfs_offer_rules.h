#pragma once

#include <stdint.h>
#include <string.h>

// When a MIFARE tag may be written or erased as Creality CFS, and which
// question comes before the write. Free of the reader, the backend and NVS, so
// test/test_cfs_offer.py can run it. The device's tag card and the browser's
// tag page both decide through these, so the two never disagree about a tag.
//
// fmt is TagInfo::fmt as the card shows it: "Creality", "blank", "Bambu",
// "Snapmaker", or "unsupported" for a MIFARE tag with nothing to decode.

// The question, by what the tag holds. Its number is the device popup's
// variant (showTagWriteAskPopupFmt()), so both sides speak the same codes.
enum CfsAsk : uint8_t {
  CFS_ASK_BLANK   = 0,  // an empty tag becomes this spool's CFS tag
  CFS_ASK_OWN     = 1,  // a tag a scale wrote, whose spool has changed since
  CFS_ASK_FOREIGN = 2,  // another filament's CFS record
  CFS_ASK_SERIAL  = 3,  // an original tag that lacks only the spool id
  CFS_ASK_HELD    = 4,  // factory key with data on it, said in the question
};

// Every question but the blank one replaces what is on the tag, which the
// write is only allowed after an answer (mifareWrite()'s overwrite).
inline bool cfsAskOverwrites(uint8_t ask) { return ask != CFS_ASK_BLANK; }

// The cache calls a MIFARE tag with nothing to decode "unsupported". One known
// to be empty (a blank sticker, or a CFS tag erased) is "blank" on the card.
inline bool cfsShowsBlank(bool is_mifare, const char* fmt, bool known_empty) {
  return is_mifare && known_empty && fmt && !strcmp(fmt, "unsupported");
}

// The CFS write may be offered: Creality tags switched on, a MIFARE tag that
// is a CFS tag, a blank one, or an undecoded one that opened with the factory
// key and holds data (held; the question says what). A positive list: Bambu,
// Snapmaker and anything else stay read only.
inline bool cfsWritable(bool creality_on, bool is_mifare, const char* fmt, bool held) {
  if (!creality_on || !is_mifare || !fmt) return false;
  if (!strcmp(fmt, "Creality") || !strcmp(fmt, "blank")) return true;
  return held && !strcmp(fmt, "unsupported");
}

// Erasing empties the CFS sector and keeps the key: only a tag that carries a
// CFS record, the rule of the device's erase question.
inline bool cfsErasable(bool creality_on, bool is_mifare, const char* fmt) {
  return creality_on && is_mifare && fmt && !strcmp(fmt, "Creality");
}

// The same for the QIDI Box write, which takes the place of CFS while QIDI
// tags are on: a QIDI tag (written again), a blank one, or an undecoded one on
// the factory key with data (the question says what). The record stays on the
// factory key, so a tag holding another format is only ever overwritten after
// that question.
inline bool qidiWritable(bool qidi_on, bool is_mifare, const char* fmt, bool held) {
  if (!qidi_on || !is_mifare || !fmt) return false;
  if (!strcmp(fmt, "QIDI") || !strcmp(fmt, "blank")) return true;
  return held && !strcmp(fmt, "unsupported");
}

// Erasing a QIDI tag empties block 4; the factory key stays.
inline bool qidiErasable(bool qidi_on, bool is_mifare, const char* fmt) {
  return qidi_on && is_mifare && fmt && !strcmp(fmt, "QIDI");
}

// Which of the two applies: QIDI while it is on, CFS otherwise.
inline bool mifareWritable(bool qidi_on, bool creality_on, bool is_mifare, const char* fmt,
                           bool held) {
  return qidi_on ? qidiWritable(true, is_mifare, fmt, held)
                 : cfsWritable(creality_on, is_mifare, fmt, held);
}

// A tag of either format can be erased while its own switch is on.
inline bool mifareErasable(bool qidi_on, bool creality_on, bool is_mifare, const char* fmt) {
  return qidiErasable(qidi_on, is_mifare, fmt) || cfsErasable(creality_on, is_mifare, fmt);
}

// The question for a write. is_creality: the tag holds a CFS record, compared
// with the spool (checked: that comparison could be made; own: a scale wrote
// the tag; serial_only: only the spool id differs). held: no record of ours,
// but data under the factory key.
inline uint8_t cfsAskVariant(bool is_creality, bool checked, bool own, bool serial_only,
                             bool held) {
  if (is_creality) {
    if (checked && own) return CFS_ASK_OWN;
    if (checked && serial_only) return CFS_ASK_SERIAL;
    return CFS_ASK_FOREIGN;
  }
  return held ? CFS_ASK_HELD : CFS_ASK_BLANK;
}
