#pragma once

#include "services/tag_read_rules.h"

// ============================================================
//  CREALITY AND SNAPMAKER TAGS: MODE AND WHAT WAS SEEN
//
//  Per family the mode (AUTO, ON, OFF; see tag_read_rules.h) and whether a
//  tag of it has opened with its key on this device. Both live in NVS:
//
//    creality_m / snapmaker_m   the mode, written when someone picks one
//    creality_l / snapmaker_l   seen, written once, the first time
//    creality / snapmaker       the old on/off switch, only read, to start a
//                               device that had it in the mode it chose
//
//  g_creality_tags and g_snapmaker_tags (user_options.h) are what every gate
//  in the firmware reads. This module alone sets them, to tagReadActive() of
//  the family, whenever the mode or the seen flag changes.
//
//  Loop task only, like the scan and the web routes that call it.
// ============================================================

enum TagReadFamily : uint8_t {
  TAG_READ_CREALITY  = 0,
  TAG_READ_SNAPMAKER = 1,
  TAG_READ_QIDI      = 2,
};

// Reads both families from NVS and sets the two gates. Once at boot.
void tagReadModeLoad();

TagReadMode tagReadModeOf(TagReadFamily family);
bool        tagReadSeen(TagReadFamily family);

// Stores a mode picked in the web interface. False for a value that is no
// mode, which changes nothing.
bool tagReadSetMode(TagReadFamily family, uint8_t mode);

// A tag of the family has just opened with its key. The first time on this
// device it is stored, and in AUTO the family's full path runs from the next
// tag on. Later calls cost nothing.
void tagReadNoteSeen(TagReadFamily family);

// Whether the one try after a refused Bambu key may run for this family.
bool tagReadProbeAllowed(TagReadFamily family);

// Both families back to "none seen yet", and every UID remembered as one of
// them forgotten: the next Creality or Snapmaker tag is a first one again.
// For tests; the maintenance route POST /api/nfc/tagread/reset.
void tagReadForgetSeen();
