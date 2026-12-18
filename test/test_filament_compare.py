"""Compile the rule that says whether a tag and its spool name the same
filament (services/filament_compare.cpp) and check it with the tags of
16.12.2026: the scale offered to overwrite an original Anycubic and an
original Creality tag right after making the spool from it."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/filament_compare.h"
#include <cassert>

static FilamentLook look(const char* brand, const char* material, uint32_t rgb) {
  return { brand, material, true, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb };
}

int main() {
  // Originals on the spool made from them.
  assert(!filamentDiffers(look("AC", "PLA", 0x009CBD), look("Anycubic", "PLA", 0x009CBD)));
  assert(!filamentDiffers(look("Creality", "PLA", 0x9E007E), look("Creality", "PLA", 0x9E007E)));

  // A refilled spool: another colour, material or maker.
  const FilamentLook tag = look("Creality", "PLA", 0x9E007E);
  assert(filamentDiffers(tag, look("Creality", "PLA", 0x1144BB)));
  assert(filamentDiffers(tag, look("Creality", "PETG", 0x9E007E)));
  assert(filamentDiffers(tag, look("Sunlu", "PLA", 0x9E007E)));

  // Material by family, unknown names by spelling, cut to 16 characters.
  assert(!filamentDiffers(look("", "PLA", 0), look("", "PLA Basic", 0)));
  assert(filamentDiffers(look("", "WoodX", 0), look("", "StoneX", 0)));
  assert(!filamentDiffers(look("", "Abcdefghijklmnop", 0), look("", "Abcdefghijklmnopqrs", 0)));

  // A side that says nothing is no difference: no maker, "Generic", no colour.
  assert(!filamentDiffers(look("", "PETG", 0xFFFFFF), look("ColorFabb", "PETG", 0xFFFFFF)));
  assert(!filamentDiffers(look("eSUN", "PLA", 0), look("Generic", "PLA", 0)));
  assert(!filamentDiffers(look("eSUN", "", 0), look("eSUN", "PLA", 0)));
  FilamentLook no_color = look("", "PLA", 0);
  no_color.has_color = false;
  assert(!filamentDiffers(look("", "PLA", 0xFF0000), no_color));

  // Black is a colour: a red Creality tag on a spool refilled with black
  // (17.12.2026, the rule skipped every black spool).
  assert(filamentDiffers(look("Creality", "PLA", 0xFF0000), look("Creality", "PLA", 0x000000)));

  // The colour threshold: 120 is the same, 121 is not.
  assert(!filamentDiffers(look("", "PLA", 0x000001 + (120 << 8)), look("", "PLA", 0x000001)));
  assert(filamentDiffers(look("", "PLA", 0x000001 + (121 << 8)), look("", "PLA", 0x000001)));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source)
    services = root / "src" / "services"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), str(services / "filament_compare.cpp"),
                    str(services / "material_family.cpp"),
                    str(services / "tag_create_record.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("filament compare rules: ok")
