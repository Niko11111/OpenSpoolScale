#pragma once

#include <stddef.h>

// The format a tag is linked with in Spoolman's own tag relation. Spoolman
// takes any name and only shows it, but a MIFARE card filed as "ntag" read as
// an NTAG in its list. Names from Spoolman's KNOWN_FORMATS where one fits
// ("bambu", "creality", "ntag", "openprinttag"); "mifare" for any other 4 byte
// card. Every 8 byte UID is an ISO 15693 tag, which only the PN7160 reads, and
// it is filed as "openprinttag" whether or not it carried that format.

// Hex digits of a normalised id: a Bambu tray uuid, a 4 byte and an 8 byte UID.
constexpr size_t TAG_HEX_LEN_TRAY_UUID = 32;
constexpr size_t TAG_HEX_LEN_4_BYTE    = 8;
constexpr size_t TAG_HEX_LEN_8_BYTE    = 16;

// hex_len: length of the normalised id the link is made with.
// creality: that id is the tag on the reader, and the last decoded tag was a
// Creality one. It counts for a 4 byte UID only, which every Creality tag has:
// an NTAG does not overwrite the decoder field the scan before it left.
inline const char* tagFormatFor(size_t hex_len, bool creality) {
  if (hex_len == TAG_HEX_LEN_TRAY_UUID) return "bambu";
  if (hex_len == TAG_HEX_LEN_8_BYTE) return "openprinttag";
  if (hex_len == TAG_HEX_LEN_4_BYTE) return creality ? "creality" : "mifare";
  return "ntag";
}

// The same for a 7 byte NTAG whose record is known: "tigertag" when the tag
// read as one (Spoolman's KNOWN_FORMATS has the name), else as above.
constexpr size_t TAG_HEX_LEN_7_BYTE = 14;
inline const char* tagFormatForRecord(size_t hex_len, bool creality, bool tigertag) {
  if (tigertag && hex_len == TAG_HEX_LEN_7_BYTE) return "tigertag";
  return tagFormatFor(hex_len, creality);
}
