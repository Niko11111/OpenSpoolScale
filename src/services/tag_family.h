#pragma once

#include <stdint.h>

#include "services/data_layout.h"

// ============================================================
//  TAG FAMILY MEMORY
//
//  Bambu, Creality CFS and Snapmaker tags are all 4 byte MIFARE Classic
//  cards, and nothing readable without a key tells them apart. Every refused
//  key leaves the card unreachable for a while (seen on hardware, 12.10.2026),
//  so trying the wrong family first costs the right one its read. The scale
//  therefore remembers, per UID, which family opened the card, and goes
//  straight to it the next time.
//
//    TAG_FAMILY_UNKNOWN       never read: Creality first (when enabled)
//    TAG_FAMILY_CREALITY      opened with the Creality key
//    TAG_FAMILY_BAMBU         read as a Bambu tag: no Snapmaker attempt
//    TAG_FAMILY_SNAPMAKER     read as a Snapmaker tag: its own keys first,
//                             no Bambu probe and no Creality attempt
//    TAG_FAMILY_NOT_CREALITY  refused the Creality key on the last placement:
//                             Bambu first on the next one. RAM only, and used
//                             once: the next placement drops it, so an unknown
//                             tag alternates Creality first / Bambu first until
//                             one of them reads it. A Creality tag that was
//                             merely badly placed gets Creality again.
//    TAG_FAMILY_BLANK         sector 1 opened with the factory key and held
//                             nothing: a blank tag, which a refused key would
//                             only knock off the reader. Probed with the
//                             factory key first on the next placement. RAM
//                             only; writing the tag makes it Creality.
//    TAG_FAMILY_QIDI          opened with the factory key and held a QIDI Box
//                             record: probed with the factory key first, no
//                             Creality key and no Bambu probe.
//
//  Only what a key actually opened is kept across a restart: Creality, Bambu
//  and Snapmaker. A tag nothing opened is never remembered as anything, so a
//  Bambu tag that was badly placed once is not given up on for good.
//
//  Kept in the data partition right behind the log ring and the Bambu catalog
//  (TAG_FAMILY_BYTES), copied into PSRAM on first use and read from there.
//  Not in NVS: that holds every setting in 20 kB and must never fill up.
//  A change appends one 8 byte record; tag_family.cpp has the layout.
//
//  Full: the tag seen longest ago falls out first. Seeing a tag again moves
//  it to the back in RAM, and the next compaction writes that order, so a
//  spool in use outlives the tags of spools long thrown away. 767 UIDs are
//  some 380 Bambu spools (two tags each).
//
//  Always in use, whatever the Creality and Snapmaker modes are: a Bambu tag
//  remembered as Bambu never gets the one try with the other keys that a
//  refused Bambu key earns while they are automatic (tag_scan_mifare.cpp),
//  and it is already known once a Creality tag switches the full path on.
//  It costs a Bambu user one 8 byte write per new tag.
// ============================================================

// Two halves of 8 kB that take turns, see tag_family.cpp. A host test may
// set a smaller size to make the halves fill quickly.
#ifndef TAG_FAMILY_BYTES
#define TAG_FAMILY_BYTES  DATA_TAG_FAMILY_BYTES
#endif

enum TagFamily : char {
  TAG_FAMILY_UNKNOWN      = 0,
  TAG_FAMILY_CREALITY     = 'C',
  TAG_FAMILY_BAMBU        = 'B',
  TAG_FAMILY_SNAPMAKER    = 'S',
  TAG_FAMILY_NOT_CREALITY = 'n',
  TAG_FAMILY_BLANK        = '0',
  // QIDI Box: sector 1 on the factory key, block 4 holding a record the Box
  // reads (qidi/qidi_tag.h). Kept across a restart like the other families.
  TAG_FAMILY_QIDI         = 'Q',
};

TagFamily tagFamilyGet(const uint8_t uid[4]);
// Records a family for the UID. TAG_FAMILY_UNKNOWN removes the entry. The
// same family again writes nothing and only marks the tag as just seen.
void tagFamilySet(const uint8_t uid[4], TagFamily family);
// Forgets every UID remembered as `family`, one tombstone each. For a test
// that has to see the first tag of a family again. Returns how many.
int tagFamilyForgetAll(TagFamily family);
