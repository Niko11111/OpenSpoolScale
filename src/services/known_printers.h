#pragma once

#include <stddef.h>
#include <stdint.h>

#include "services/label_printer.h"

// ============================================================
//  THE PRINTERS THE SCALE REMEMBERS
//
//  A Phomemo announces itself by its serial number, so its name
//  never says which model it is. What was set for a printer once
//  is therefore kept with its address: picking it again brings
//  its model and label stock back. Pure: text in, list out; the
//  NVS side is services/label_printer.cpp.
// ============================================================

#define KNOWN_PRINTERS_MAX 6
// One line per printer: address, model, width, length, name.
#define KNOWN_PRINTERS_TEXT_MAX (KNOWN_PRINTERS_MAX * (BLE_ADDR_LEN + BLE_NAME_LEN + 18) + 1)

struct KnownPrinter {
  char name[BLE_NAME_LEN];
  char address[BLE_ADDR_LEN];
  LabelPrinterModel model;
  uint16_t media_width_mm, media_length_mm;
};

// The one used last comes first.
struct KnownPrinters {
  KnownPrinter item[KNOWN_PRINTERS_MAX];
  int count;
};

// A line that does not read is left out, the others still count.
void knownPrintersParse(const char* text, KnownPrinters* out);
void knownPrintersFormat(const KnownPrinters& list, char* out, size_t n);

const KnownPrinter* knownPrintersFind(const KnownPrinters& list, const char* address);
// Puts it first, in place of what was known about the same address; a full
// list loses the one used longest ago. Ignored without an address.
void knownPrintersRemember(KnownPrinters* list, const KnownPrinter& printer);
void knownPrintersForget(KnownPrinters* list, const char* address);

// The model a name gives away ("M2_H-I717050439", "M220"); NONE for every
// other name, the serial number most Phomemos use above all.
LabelPrinterModel knownPrinterModelFromName(const char* name);

// Where a scanned device belongs in a list that is read for printers: 0 a
// remembered one, 1 a name that gives one away, 2 anything else.
int knownPrinterRank(const KnownPrinters& list, const char* name, const char* address);
