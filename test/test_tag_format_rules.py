"""Compile the production rule for the format a tag is linked with in
Spoolman's tag relation, and check that a MIFARE card is no longer filed as an
NTAG (services/tag_format_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/tag_format_rules.h"
#include <cassert>
#include <cstring>

static bool is(const char* got, const char* want) { return strcmp(got, want) == 0; }

int main() {
  // A Bambu tray uuid, whatever the Creality flag says.
  assert(is(tagFormatFor(32, false), "bambu"));
  assert(is(tagFormatFor(32, true), "bambu"));

  // A 7 byte UID is an NTAG.
  assert(is(tagFormatFor(14, false), "ntag"));

  // A 4 byte card: Creality when it read as one, else a plain MIFARE card.
  // This was "ntag" before 15.11.2026.
  assert(is(tagFormatFor(8, true), "creality"));
  assert(is(tagFormatFor(8, false), "mifare"));
  // An NTAG read after a Creality tag: the decoder field still names Creality
  // (two Anycubic tags filed as "creality", 16.12.2026).
  assert(is(tagFormatFor(14, true), "ntag"));

  // An 8 byte UID is an ISO 15693 tag (PN7160): OpenPrintTag.
  assert(is(tagFormatFor(16, false), "openprinttag"));

  // A 7 byte NTAG that read as a TigerTag; the flag means nothing elsewhere.
  assert(is(tagFormatForRecord(14, false, true), "tigertag"));
  assert(is(tagFormatForRecord(14, false, false), "ntag"));
  assert(is(tagFormatForRecord(8, true, true), "creality"));
  assert(is(tagFormatForRecord(32, false, true), "bambu"));

  // Anything else keeps the old name.
  assert(is(tagFormatFor(0, false), "ntag"));
  assert(is(tagFormatFor(20, false), "ntag"));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("tag format rules: ok")
