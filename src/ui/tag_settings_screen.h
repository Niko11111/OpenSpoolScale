#pragma once

#include <stddef.h>
#include <stdint.h>

// ============================================================
//  TAG SETTINGS: WRITE AND READ
//
//  Two screens behind "Spools & scale". Write: what happens after
//  a link, the format, the mismatch question and the remaining
//  weight onto TigerTag and OpenPrintTag. Read: whether the scale
//  tries the keys of Creality and Snapmaker tags. Every choice of
//  more than on and off is a value row that opens a picker
//  (ui/option_picker.h).
// ============================================================

// The pickers these screens open, through show_tagpick_pending.
enum TagPicker : uint8_t {
  TAGPICK_NONE = 0,
  TAGPICK_WRITE_MODE,
  TAGPICK_FORMAT,
  TAGPICK_TIGER_WEIGHT,
  TAGPICK_READ_CREALITY,
  TAGPICK_READ_SNAPMAKER,
  TAGPICK_READ_QIDI,
};

void buildTagWriteScreen();
void buildTagReadScreen();

// Loop task: opens the read screen or a picker a row asked for.
void tagSettingsTick();

// The subtitles of the two rows in "Spools & scale": "Ask - TigerTag",
// "Creality, Snapmaker: Automatic".
void tagWriteSummary(char* out, size_t n);
void tagReadSummary(char* out, size_t n);
