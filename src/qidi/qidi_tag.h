#pragma once

#include <stddef.h>
#include <stdint.h>

// The block a QIDI Box reads from a spool tag, and what the scale puts in it.
//
// The Box reads one 16 byte block of a Mifare Classic 1K tag: sector 1, block 0
// (block 4 of the card), authenticated with the factory key A. QIDI's own tags
// hold three index bytes there, into the filament, color and vendor lists the
// printer keeps in officiall_filas_list.cfg:
//
//   [filament] [color] [vendor] 00 ... 00
//
// The Box turns those three bytes into the slot's filament and color and
// ignores the rest. A tag written here keeps them, so a Box that knows nothing
// else still shows a sensible spool, and adds a marker and the backend spool id
// behind them, which a program on the printer can read to assign the spool to
// the slot it was put in:
//
//   [filament] [color] [vendor] 00 'S' 'M' [spool id, 4 bytes big endian] 00 x6
//
// The three bytes are a first guess from the material, the colour and the
// vendor. They cannot name every filament, so the spool id is what counts.
#define QIDI_TAG_BLOCK   4     // the card's block number: sector 1, block 0
#define QIDI_TAG_LEN     16

// Fills out with the block for a spool. material, color_hex ("#RRGGBB" or
// "RRGGBB", anything after the six digits ignored) and vendor may be null or
// empty. The filament byte is 0 when the material is none the table knows.
void qidiTagBuild(uint8_t out[QIDI_TAG_LEN], int spool_id, const char *material,
                  const char *color_hex, const char *vendor);

// The spool id a block carries, or 0 when it has no marker, which is what a tag
// QIDI made looks like.
int qidiTagSpoolId(const uint8_t block[QIDI_TAG_LEN]);

// The three index bytes, for a line of text: filament, color index 1..24.
uint8_t qidiTagColorIndex(const char *color_hex);
uint8_t qidiTagFilamentIndex(const char *material);

// What the index bytes of a tag stand for, to show a tag that carries them: the
// name in the printer's filament list ("PETG Basic"; empty for 0, for a number
// the list leaves out and for one beyond it), and the palette color of a color
// byte (1 to 24) as RGB.
const char *qidiTagFilamentName(uint8_t index);
bool qidiTagPaletteColor(uint8_t index, uint8_t rgb[3]);

// What a block says, when it is one a QIDI Box reads: a tag QIDI made (the
// three bytes and zeros) or one a scale wrote (the three bytes, the marker and
// a spool id). False for anything else - an empty block, text, another
// format's record - so a tag on the factory key that holds somebody else's
// data is never taken for a QIDI tag.
struct QidiTag {
  uint8_t filament;   // 1..50, or 0 on a scale's tag whose material the list lacks
  uint8_t color;      // 1..24
  uint8_t vendor;     // 0 generic, 1 QIDI
  int     spool_id;   // > 0 on a tag a scale wrote, 0 on QIDI's own
};
bool qidiTagDecode(const uint8_t block[QIDI_TAG_LEN], QidiTag *out);
