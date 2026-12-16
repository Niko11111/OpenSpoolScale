#pragma once

#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>

#include "services/mifare_write.h"

// ============================================================
//  QIDI BOX AS A MIFARE WRITE FORMAT, AND ITS READ SIDE
//
//  What goes onto a blank tag for the QIDI Box: block 4 (sector 1, block 0)
//  gets the record of qidi/qidi_tag.h, and the sector keeps the factory key,
//  which is what the Box authenticates with. The writing itself is
//  services/mifare_write.cpp, the same door as the Creality CFS write.
//
//  On the read side a tag on the factory key is probed by
//  mifareProbeFactory(); what it found there is decoded here.
// ============================================================

// The two entries of the format table, services/mifare_formats.cpp.
bool qidiBuildJob(JsonObjectConst spool, int spool_id, MifareWriteJob* job,
                  char* text, size_t text_len);
void qidiWritten(const uint8_t uid[4], const char* text);

// The QIDI sector without a record, for mifareErase().
void qidiEraseJob(MifareWriteJob* job);

// The card the factory-key probe has just opened and found data on
// (mifareFactoryHeld()): when that data is a QIDI Box record, g_tag is filled
// from it (decoder "QIDI", material, colour, vendor, the spool id in serial),
// the family is remembered as QIDI and true comes back. g_tag must already be
// the clean record for this UID. Nothing here touches the reader.
bool qidiFillFromProbe(const uint8_t uid[4], const char* uid_str);

// The record the probe found on this card, false when it found none.
bool qidiHeldRecord(const uint8_t uid[4], uint8_t block[MIFARE_BLOCK_BYTES]);
