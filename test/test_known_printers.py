"""Compile the production list of remembered printers and check what it keeps."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r'''
#include "services/known_printers.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static KnownPrinter make(const char* address, const char* name, LabelPrinterModel model) {
  KnownPrinter p{};
  snprintf(p.address, sizeof(p.address), "%s", address);
  snprintf(p.name, sizeof(p.name), "%s", name);
  p.model = model;
  p.media_width_mm = 50;
  p.media_length_mm = 30;
  return p;
}

int main() {
  KnownPrinters list{};
  knownPrintersRemember(&list, make("5e:f9:70:9b:8f:04", "Q893G65M1770023", LP_MODEL_M220));
  knownPrintersRemember(&list, make("c2:27:17:05:04:39", "M2_H-I717050439", LP_MODEL_NIIMBOT_M2));
  assert(list.count == 2);
  assert(list.item[0].model == LP_MODEL_NIIMBOT_M2);   // the last one first
  assert(knownPrintersFind(list, "5E:F9:70:9B:8F:04")->model == LP_MODEL_M220);
  assert(!knownPrintersFind(list, ""));

  // Through the stored text and back.
  char text[KNOWN_PRINTERS_TEXT_MAX];
  knownPrintersFormat(list, text, sizeof(text));
  KnownPrinters back{};
  knownPrintersParse(text, &back);
  assert(back.count == 2);
  assert(strcmp(back.item[1].name, "Q893G65M1770023") == 0);
  assert(back.item[1].media_width_mm == 50 && back.item[1].media_length_mm == 30);

  // Remembered again: one entry, moved to the front with its new model. The
  // argument may be the list's own entry.
  KnownPrinter again = make("c2:27:17:05:04:39", "a|b\nc", LP_MODEL_M110);
  knownPrintersRemember(&list, list.item[1]);
  assert(list.count == 2 && list.item[0].model == LP_MODEL_M220);
  knownPrintersRemember(&list, again);
  assert(list.count == 2 && list.item[0].model == LP_MODEL_M110);
  knownPrintersFormat(list, text, sizeof(text));
  knownPrintersParse(text, &back);
  assert(back.count == 2 && strcmp(back.item[0].name, "a|b c") == 0);

  // A name left empty, and lines that do not read.
  knownPrintersParse("aa:bb:cc:dd:ee:01|1|40|30|\nrubbish\n\naa:bb:cc:dd:ee:02|5|50|30|M2", &back);
  assert(back.count == 2 && !back.item[0].name[0] && back.item[1].model == LP_MODEL_NIIMBOT_M2);
  knownPrintersParse("", &back);
  assert(back.count == 0);

  // Full: the oldest goes, and the longest names still fit the text.
  KnownPrinters full{};
  for (int i = 0; i <= KNOWN_PRINTERS_MAX; i++) {
    char address[BLE_ADDR_LEN];
    snprintf(address, sizeof(address), "aa:bb:cc:dd:ee:%02d", i);
    knownPrintersRemember(&full, make(address, "0123456789012345678901234567890", LP_MODEL_M220));
  }
  assert(full.count == KNOWN_PRINTERS_MAX && !knownPrintersFind(full, "aa:bb:cc:dd:ee:00"));
  knownPrintersFormat(full, text, sizeof(text));
  knownPrintersParse(text, &back);
  assert(back.count == KNOWN_PRINTERS_MAX);
  knownPrintersForget(&full, "aa:bb:cc:dd:ee:03");
  assert(full.count == KNOWN_PRINTERS_MAX - 1 && !knownPrintersFind(full, "aa:bb:cc:dd:ee:03"));

  // What a name gives away.
  assert(knownPrinterModelFromName("M2_H-I717050439") == LP_MODEL_NIIMBOT_M2);
  assert(knownPrinterModelFromName("M2-H") == LP_MODEL_NIIMBOT_M2);
  assert(knownPrinterModelFromName("NIIMBOT B1") == LP_MODEL_NIIMBOT_B);
  assert(knownPrinterModelFromName("B1 Pro-1") == LP_MODEL_NIIMBOT_B1PRO);
  assert(knownPrinterModelFromName("D110_M-1") == LP_MODEL_NIIMBOT_D110);
  assert(knownPrinterModelFromName("M220") == LP_MODEL_M220);
  assert(knownPrinterModelFromName("M22") == LP_MODEL_NONE);
  assert(knownPrinterModelFromName("Q893G65M1770023") == LP_MODEL_NONE);
  assert(knownPrinterModelFromName("") == LP_MODEL_NONE);

  // Printers first in the device list.
  assert(knownPrinterRank(list, "Q893G65M1770023", "5e:f9:70:9b:8f:04") == 0);
  assert(knownPrinterRank(list, "Q893G65M1770024", "5e:f9:70:9b:8f:05") == 2);
  assert(knownPrinterRank(list, "B21-1", "aa:bb:cc:dd:ee:01") == 1);
  assert(knownPrinterRank(list, "", "aa:bb:cc:dd:ee:02") == 2);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "test.cpp"
    cpp.write_text(source)
    binary = Path(tmp) / "test"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"), str(cpp),
                    str(root / "src/services/known_printers.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("Remembered printer tests passed")
