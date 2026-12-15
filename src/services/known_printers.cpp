#include "services/known_printers.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static bool parseLine(const char* line, size_t len, KnownPrinter* p) {
  char buf[BLE_ADDR_LEN + BLE_NAME_LEN + 18];
  if (len >= sizeof(buf)) return false;
  memcpy(buf, line, len);
  buf[len] = '\0';
  unsigned model = 0, w = 0, h = 0;
  int name_at = 0;
  *p = {};
  // 17 is BLE_ADDR_LEN without the terminator.
  if (sscanf(buf, "%17[^|]|%3u|%4u|%4u|%n", p->address, &model, &w, &h, &name_at) != 4 ||
      !name_at || model > UINT8_MAX) return false;
  p->model = (LabelPrinterModel)model;
  p->media_width_mm = (uint16_t)w;
  p->media_length_mm = (uint16_t)h;
  snprintf(p->name, sizeof(p->name), "%.*s", (int)sizeof(p->name) - 1, buf + name_at);
  return true;
}

void knownPrintersParse(const char* text, KnownPrinters* out) {
  *out = {};
  while (text && *text && out->count < KNOWN_PRINTERS_MAX) {
    const size_t len = strcspn(text, "\n");
    if (parseLine(text, len, &out->item[out->count])) out->count++;
    text += len;
    if (*text) text++;
  }
}

void knownPrintersFormat(const KnownPrinters& list, char* out, size_t n) {
  if (!n) return;
  out[0] = '\0';
  size_t used = 0;
  for (int i = 0; i < list.count; i++) {
    const KnownPrinter& p = list.item[i];
    const int k = snprintf(out + used, n - used, "%s|%u|%u|%u|%s\n", p.address, (unsigned)p.model,
                           (unsigned)p.media_width_mm, (unsigned)p.media_length_mm, p.name);
    // Never half a line: a cut name would come back as another one.
    if (k < 0 || (size_t)k >= n - used) { out[used] = '\0'; return; }
    used += k;
  }
}

const KnownPrinter* knownPrintersFind(const KnownPrinters& list, const char* address) {
  if (!address || !address[0]) return nullptr;
  for (int i = 0; i < list.count; i++)
    if (strcasecmp(list.item[i].address, address) == 0) return &list.item[i];
  return nullptr;
}

void knownPrintersForget(KnownPrinters* list, const char* address) {
  const KnownPrinter* p = knownPrintersFind(*list, address);
  if (!p) return;
  for (int i = (int)(p - list->item); i + 1 < list->count; i++) list->item[i] = list->item[i + 1];
  list->count--;
}

void knownPrintersRemember(KnownPrinters* list, const KnownPrinter& printer) {
  if (!printer.address[0]) return;
  KnownPrinter p = printer;        // printer may point into the list
  // The line break ends a printer in the stored text.
  for (char* c = p.name; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
  knownPrintersForget(list, p.address);
  if (list->count == KNOWN_PRINTERS_MAX) list->count--;
  for (int i = list->count; i > 0; i--) list->item[i] = list->item[i - 1];
  list->item[0] = p;
  list->count++;
}

LabelPrinterModel knownPrinterModelFromName(const char* name) {
  static const struct { const char* word; LabelPrinterModel model; } WORDS[] = {
    { "M2",   LP_MODEL_NIIMBOT_M2 },   { "B1PRO", LP_MODEL_NIIMBOT_B1PRO },
    { "B1",   LP_MODEL_NIIMBOT_B },    { "B21",   LP_MODEL_NIIMBOT_B },
    { "B203", LP_MODEL_NIIMBOT_B },    { "D110",  LP_MODEL_NIIMBOT_D110 },
    // A Phomemo that does say its model; most give their serial number.
    { "M220", LP_MODEL_M220 },         { "M110",  LP_MODEL_M110 },
    { "M110S", LP_MODEL_M110S },       { "M100",  LP_MODEL_M100 },
    { "M120", LP_MODEL_M120 },         { "M200",  LP_MODEL_M200 },
    { "M221", LP_MODEL_M221 },
  };
  static const char BRAND[] = "NIIMBOT ";
  if (!name) return LP_MODEL_NONE;
  if (strncasecmp(name, BRAND, sizeof(BRAND) - 1) == 0) name += sizeof(BRAND) - 1;
  // The whole first word, so that "M220" is not taken for an M2.
  const size_t len = strcspn(name, "-_ ");
  if (len == 2 && strncasecmp(name, "B1", 2) == 0 && name[2] && strncasecmp(name + 3, "PRO", 3) == 0)
    return LP_MODEL_NIIMBOT_B1PRO;
  for (const auto& w : WORDS)
    if (strlen(w.word) == len && strncasecmp(name, w.word, len) == 0) return w.model;
  return LP_MODEL_NONE;
}

int knownPrinterRank(const KnownPrinters& list, const char* name, const char* address) {
  if (knownPrintersFind(list, address)) return 0;
  return knownPrinterModelFromName(name) != LP_MODEL_NONE ? 1 : 2;
}
