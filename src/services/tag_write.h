#pragma once

#include <Arduino.h>

enum TagFormat : uint8_t {
  TAG_FMT_ACE = 0,        // Anycubic ACE: raw pages, read by the ACE itself
  TAG_FMT_OPENSPOOL = 1,  // OpenSpool: NDEF application/json, what FilaMan resolves
  TAG_FMT_ERASE = 2,      // zero the data pages
  // The same record under FilaMan's own protocol name. Their server offers the
  // choice between the two names and builds identical fields for both, so this
  // differs from OpenSpool in one string and nothing else. It exists so a tag
  // can be labelled the way a FilaMan installation expects to find it.
  TAG_FMT_FILAMAN = 3,
  // Creality CFS: the encrypted record on a 4 byte MIFARE Classic tag, keyed
  // to its UID. Never a setting: offered after a blank MIFARE tag was linked
  // while Creality tags are on, on the tag card and on the tag page. A tag
  // that holds something is only written after a question about it.
  TAG_FMT_CREALITY = 4,
  // TigerTag: raw pages 4 to 0x27 of an NTAG with 144 bytes or more, read by
  // the TigerTag apps, scales and the printers that speak it.
  TAG_FMT_TIGERTAG = 5,
};

// True for the formats that go on the tag as an NDEF JSON record.
#define TAG_FMT_IS_NDEF(f)  ((f) == TAG_FMT_OPENSPOOL || (f) == TAG_FMT_FILAMAN)

// What a tag has to hold before an NDEF record is worth attempting. The record
// is around 150 to 190 bytes depending on how long the brand and material
// names are, plus the TLV wrapper - so an NTAG213 with 144 bytes of user
// memory can never take one, and the only thing offering it there produces is
// "OpenSpool needs 176 bytes, this tag holds 144".
//
// A floor, not a promise: a tag above it can still be too small for a
// particularly long record, and that write reports what happened as before.
// NTAG215 (496) and NTAG216 (872) clear it with room to spare. Those are the
// sizes the capability container reports, the NDEF area rather than the chip.
#define TAGWRITE_NDEF_MIN_BYTES  176
// A TigerTag takes pages 4 to 0x27, the whole of an NTAG213.
#define TAGWRITE_TIGERTAG_BYTES  144

// Whether a write in this format is worth offering on a tag reporting this
// many bytes. An NDEF record needs the floor above; a tag reporting nothing
// is not ruled out, the write says what happened. A TigerTag writes fixed
// pages, which on a smaller chip are its configuration: no size, no offer.
inline bool tagFormatFitsBytes(uint8_t fmt, uint16_t bytes) {
  if (fmt == TAG_FMT_TIGERTAG) return bytes >= TAGWRITE_TIGERTAG_BYTES;
  if (TAG_FMT_IS_NDEF(fmt)) return bytes == 0 || bytes >= TAGWRITE_NDEF_MIN_BYTES;
  return true;
}

// The format's name for a log line or a status text. Plain ASCII and not
// translated - these are protocol names, and this file cannot include lang.h
// because T() collides with ArduinoJson's template parameter.
const char* tagFormatLabel(uint8_t fmt);

// What the last write ended in. The message next to it is English prose meant
// for the web page; the device screen needs an id it can translate, and this
// file cannot include lang.h because T() collides with ArduinoJson.
enum TagWriteResult : uint8_t {
  TW_NONE = 0,        // nothing has run yet
  TW_BUSY,            // parked, waiting for the loop task
  TW_OK,
  TW_ERR_NO_TAG,      // nothing on the reader
  TW_ERR_NOT_NTAG,    // 4 byte UID, read-only for us
  TW_ERR_BACKEND,     // the spool could not be fetched
  TW_ERR_SPACE,       // too small, or no NDEF capability container
  TW_ERR_WRITE,       // a page write failed part way through
  TW_ERR_OTHER_TAG,   // the erase was asked about another tag than the one lying there
  TW_ERR_NOT_BLANK,   // MIFARE: not on the factory key or not empty, left alone
  TW_ERR_OTHER_TAG_WRITE,  // the write was for another tag than the one lying there
};

// How far a write or an erase has come, in pages, for a bar on the device.
// Called from inside the job after every page the tag took, on the loop task,
// with the tag still selected: the listener may redraw, and must not go near
// the reader or the network. `total` is what this job will write, 0 done is
// said once before the first page. nullptr stops the calls.
typedef void (*TagWriteProgressFn)(uint16_t done, uint16_t total);
void tagWriteSetProgress(TagWriteProgressFn fn);

// For the next MIFARE write only (Creality CFS and whatever follows it in
// services/mifare_formats.cpp): the UID it is meant for ("6E:C6:DB:4F", empty
// for any), and a callback while it waits for a tag that does not answer to
// be put back - MIFARE_WAIT_BEGIN once, then MIFARE_WAIT_TICK about every
// 150 ms, and MIFARE_WAIT_OVER when the tag is back. Both are used by one
// write and then forgotten.
// overwrite: the tag may already carry the format (an own tag whose spool
// changed, or an original on a refilled spool); only on an explicit answer.
// spool_id_only: Creality, the original's record stays and only its serial
// becomes the spool id (crealitySpoolIdJob()).
void tagWriteMifareTarget(const char* uid_str, void (*wait)(int phase, int seconds_left),
                          bool overwrite = false, bool spool_id_only = false);

// True for the formats written to a 4 byte MIFARE Classic tag.
bool tagFormatIsMifare(uint8_t fmt);

// Compares the Creality tag on the reader (as last read) with what the spool
// in Spoolman would put on it now. own: the UID is in the spool's nfc_uid,
// so a scale wrote it. differs: anything but the date is different. False
// when it could not be decided (no record for that UID, spool not fetched).
// Fetches the spool: loop task only.
// serial_only: a foreign tag that describes the same filament and lacks only
// the spool id in its serial - an original Creality tag on a spool that is
// now in Spoolman. CFSync needs the id there to link the CFS slot.
// other_filament: material, maker or colour are not the spool's, by the rule
// every tag is compared by (services/filament_compare.h). differs goes by the
// record as it would be written, and a spool named without the product
// ("Hyper 9E007E") gets another filament code there than its own tag has.
struct CrealityCheck {
  bool own;
  bool differs;
  bool serial_only;
  bool other_filament;
};
bool tagCrealityCheck(int spool_id, const char* uid_str, CrealityCheck* out);

// Parks a request. The write itself runs in tagWriteTick(): the NFC bus
// belongs to the main poll, and a handler that wrote from inside its request
// would hold the loop for the whole write with the browser waiting on it.
// link also writes the tag's UID onto the spool record, so presenting it
// selects that spool.
bool tagWriteRequest(int spool_id, TagFormat fmt, bool link);
// An erase bound to one tag: uid_expected as g_tag.uid_str spells it, the
// tag the question was asked about. The tick refuses when another lies there
// by then; the seconds between question and erase are long enough to swap.
// An empty uid erases whatever writable tag is on the reader, as before.
bool tagWriteRequestErase(const char* uid_expected);
// A UID as the cache prints it: 11 characters for a 4 byte MIFARE Classic
// tag, whose erase empties its CFS sector and keeps its key (mifareErase()),
// 20 for a 7 byte NTAG.
#define TAG_UID_STR_LEN_MIFARE 11
#define TAG_UID_STR_LEN_NTAG   20
// An 8 byte ISO 15693 UID (PN7160 only), read-only here.
#define TAG_UID_STR_LEN_VICINITY 23
// A write bound to one tag the same way: finishing a write that was cut short
// on exactly that tag (services/tag_pending.h). A MIFARE format is bound
// through tagWriteMifareTarget() instead.
bool tagWriteRequestFor(int spool_id, TagFormat fmt, const char* uid_expected);
// The tag page's Creality CFS write: bound to the 4 byte tag uid (as the cache
// spells it), with overwrite only when the page's question was answered for a
// tag that holds something (cfs_offer_rules.h). linked: tag_link.cpp bound the
// tag to the spool just before, which the report then says. No wait for a
// tag that stops answering: nothing on the device would say what it waits for.
bool tagWriteRequestCfs(int spool_id, const char* uid, bool overwrite, bool linked);
// The tag page's erase of a CFS tag, bound to uid the same way.
bool tagWriteRequestCfsErase(const char* uid);
void tagWriteTick();

// The same write without the detour through the parking slot: fetches the
// spool, builds the record and puts it on the tag. Only for callers that are
// already on the loop task - it talks to the reader and to the backend, so it
// must never be reached from an LVGL callback.
bool tagWriteSpoolNow(int spool_id, TagFormat fmt);

// Whether the tag the main poll is looking at can be written at all. Answered
// from what that poll already found, so it never competes with it for the
// reader. Both UI paths ask before they offer to write.
bool tagIsWritableNtag();

// Parks a scan trigger from FilaMan. The tag on the reader is sent back on
// the next tick, or the request expires.
void tagScanRequest();

// FilaMan's write trigger can carry the tag contents as an OpenSpool record.
// They are parked until the user confirms on the device: the server decided
// what goes on the tag, not the scale. Two fields are corrected on the way in,
// because FilaMan describes the spool for its own protocol rather than for the
// tag - spool_id and location_id are dropped, and sm_id is added, which is
// what points a written tag back at the spool.
// spool_id is the request's own id, used for that sm_id.
void tagRemotePayloadSet(const char *json, int spool_id);
bool tagRemotePayloadPending();
bool tagWriteRemotePayload();

// The format the next write will produce, for the question on the screen:
// whatever protocol name the parked record carries, "OpenSpool" when there is
// none, because that is what the scale builds for itself.
const char* tagRemotePayloadProtocol();

// The spool a write just linked, handed over once and then forgotten. The
// display should show what the tag on the reader now points at, but this file
// runs on the service side and must not reach into the UI - appLoop() takes it
// from here and does the lookup.
int tagWriteTakeLinkedSpool();

// Whether a tag was erased since this was last asked, cleared by the asking.
//
// Every erase passes through tagWriteTick(), including the one the web
// interface triggers, so this is the one place that knows. The display is
// painted from the tag cache and nothing reads the tag again by itself, so
// without this the brand and material of what was just wiped stay on screen
// and the erase reads as if it had not worked.
bool tagWriteTakeErased();

const char* tagWriteState();     // idle | pending | ok | error
const char* tagWriteMessage();
uint8_t     tagWriteResultCode();   // a TagWriteResult, for the device screen

// The same answer taken apart, for callers that have to say it in the user's
// language. tagWriteMessage() is English prose and stays that way - it goes
// into the log and back to FilaMan - but the web page is translated, and a
// German page reading "Wrote spool 272 (PLA Army Green) as OpenSpool" is the
// one place that showed. This file cannot reach lang.h (T() collides with
// ArduinoJson's template parameter), so it hands out the parts and the page
// puts the sentence together, the same way the device screen already does with
// tagWriteResultCode().
enum TagLinkState : int8_t {
  TAG_LINK_NONE = 0,   // no link was asked for
  TAG_LINK_OK   = 1,
  TAG_LINK_FAIL = -1,
};
struct TagWriteReport {
  uint8_t  code;        // a TagWriteResult
  bool     erase;       // the job was an erase, not a write
  int      spool_id;
  char     name[48];    // the filament name, empty until the spool was fetched
  uint8_t  fmt;         // a TagFormat
  int8_t   link;        // a TagLinkState
  int      link_http;   // the code the link attempt came back with
  char     link_note[48];  // what the backend said about the link, may be empty
};
const TagWriteReport* tagWriteReportData();

// Last reader state, refreshed on the loop task. The HTTP handler must use
// these rather than touching the reader itself: its page reads would race the
// main NFC poll and come back with fields missing.
const char* tagCachedUid();
const char* tagCachedKind();
// What tagCachedKind() says, as a number, for the translated web page.
enum TagKind : uint8_t {
  TAG_KIND_NONE   = 0,
  TAG_KIND_MIFARE = 1,   // 4 byte UID; written only as Creality CFS (services/cfs_offer.h)
  TAG_KIND_NTAG   = 2,   // 7 byte UID, writable; tagCachedBytes() has the size
  TAG_KIND_VICINITY = 3, // 8 byte ISO 15693 UID (PN7160), read-only: OpenPrintTag
};
uint8_t     tagCachedKindCode();
const char* tagCachedContent();
const char* tagCachedRaw();
// User memory of the tag on the reader, 0 when there is none or it reports no
// size. Read on the loop task with everything else, so a web handler can ask
// without touching the reader.
uint16_t    tagCachedBytes();

// How much room a record of this length needs once it is wrapped in the NDEF
// TLV and rounded up to whole pages. The write and the preview both go through
// this, so the page can turn "it did not fit" into "it will not fit" before
// anything is written.
size_t      tagNdefSizeFor(size_t json_len);
// linked receives the UID the spool is already bound to, from any of the tag
// fields or from Spoolman's relation, normalised to plain hex - and only when
// that is a different tag than the one on the reader. Empty means "nothing to
// warn about": either the spool is unbound, or it is bound to exactly the tag
// the user is holding.
// Field by field view of a tag, so the page can show it as a swatch rather
// than one line of text. Empty strings and zeros mean the format does not
// carry that field.
//
// brand stays at 16 characters: tagDiffersFromSpool() compares it against a
// record built from the backend, and an ACE tag holds no more than 16. Longer
// on one side only would call every long vendor a mismatch. material holds a
// Snapmaker name in full ("PETG-CF Full Spectrum"); the comparison still cuts
// it to FILAMENT_MATERIAL_MAX (services/filament_compare.h).
struct TagInfo {
  char     fmt[16];        // ACE, OpenSpool, TigerTag, blank, unknown; Bambu,
                           // Snapmaker, unsupported for a MIFARE tag; OpenPrintTag
  char     tray_uuid[33];  // Bambu only, 32 hex characters
  char     prod_date[16];  // as the tag's decoder left it
  char     sku[17];
  char     brand[17];
  char     material[24];
  bool     has_color;
  uint8_t  r, g, b;
  uint16_t et_lo, et_hi, bed_lo, bed_hi;
  uint16_t dia_x100, length_m, weight_g;
  // The product code (material id / variant id, "GFA00 / A00-K0"; Bambu and
  // Creality), drying as the maker recommends it, and the second colour of a
  // gradient or dual colour spool (Bambu and Snapmaker).
  char     code[20];
  // From the Bambu catalog, when one is installed and knows the tag: the
  // colour as Bambu names it, and the article number it is sold under.
  char     color_name[48];
  char     article[8];
  uint16_t dry_c, dry_h;
  bool     has_color2;
  uint8_t  r2, g2, b2;
  // TigerTag only so far: a third colour of a tricolour spool, and the tag's
  // free text (UTF-8, control bytes already removed).
  bool     has_color3;
  uint8_t  r3, g3, b3;
  char     message[29];
  int      spool_id;      // 0 if none
  char     proto[17];     // e.g. "openspool"
  char     version[12];   // e.g. "1.0"
  // For the tag view only, where a format has them; 0 or empty when not.
  // OpenPrintTag: the empty spool, the nominal weight beside the actual one
  // (weight_g), the density in hundredths, the preheat temperature, what
  // printers recorded as used (aux) and the workgroup that wrote it, and the
  // format's tags by name. Creality: serial and batch.
  uint16_t empty_g, nominal_g, density_x100, preheat_c;
  bool     has_consumed;
  uint16_t consumed_g;
  char     workgroup[9];
  char     props[48];
  char     serial[8];
  char     batch[4];
};

// Serialises a TagInfo as a JSON object, omitting fields the format lacks.
// A Bambu tag with a catalog hit is the longest, a little over 400 bytes.
#define TAG_INFO_JSON_MAX  512
void tagInfoJson(const TagInfo *ti, char *out, size_t out_len);

// Last complete read of the tag on the reader. fmt is empty when there is none.
const TagInfo* tagCachedInfo();

// Reads the tag on the reader right now instead of waiting for the next tick,
// so tagCachedInfo() answers within the same loop pass. Only for callers on the
// loop task that have just polled and still hold the tag selected - the main
// NFC poll is the one that does, and it is what the cache reads from anyway.
void tagReadInfoNow();

// True when the cached read holds a record worth showing: a format that was
// recognised, rather than an empty tag or bytes nothing could make sense of.
// NTAG records only. A Bambu or Snapmaker tag is in the cache for the pages
// that show it, but every caller of this means a record the scale wrote or
// can write, and the FilaMan scan answers a Bambu tag from g_tag instead.
bool tagCachedHasRecord();

// True when the cached read is an original Elegoo tag, which is cached as
// "unknown": recognised by its link, its filament data is not read (issue #50).
bool tagCachedIsElegoo();

// Whether the record on the tag disagrees with the spool it is bound to.
// want receives what that spool would put on a tag right now, so the caller can
// show both sides. Fetches the spool, so loop task only, never a callback.
//
// Compared are material, brand and colour, and each of the three is skipped
// where one side says nothing:
//  - material by family, PLA against PLA - the scale writes the family and
//    other writers put "PLA Basic" there, which is the same filament
//  - brand only when the spool names a vendor; buildAce() falls back to
//    "Generic", which is an absent vendor rather than a different one. A
//    maker's short name is the maker: "AC" on a tag agrees with "Anycubic"
//  - colour only when the spool carries one, over the same distance threshold
//    the link flow uses. A spool with no colour reads as black here and is
//    left alone, so a real black-against-red difference goes unreported - the
//    quiet way round of the two.
bool tagDiffersFromSpool(int spool_id, TagFormat fmt, TagInfo *want);

// need receives the bytes the chosen format will occupy on the tag, so the
// caller can compare it against tagCachedBytes() before offering the write.
bool tagPreview(int spool_id, TagFormat fmt, char *out, size_t out_len,
                char *linked, size_t linked_len, TagInfo *info = nullptr,
                uint16_t *need = nullptr);
