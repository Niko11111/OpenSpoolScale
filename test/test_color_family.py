"""Compile the colour families the filament database picker sorts by and check
the ones that went wrong: beige and cream belong to brown and not to orange,
a white entered a touch warm or cold is white, and the strong colours beside
them stay where they were (services/color_family.cpp). The values are real
entries of SpoolmanDB and the FilamentDB."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]

source = r"""
#include "services/color_family.h"
#include <cstdio>
#include <initializer_list>

struct Case { const char* hex; ColorFamily want; const char* name; };

static const Case CASES[] = {
  // Pale orange and yellow: nobody looks for them under orange.
  { "#FFD9A8", CF_BROWN,  "SUNLU Beige" },
  { "E6D3B5",  CF_BROWN,  "Elfenbein" },
  { "D6CCA3",  CF_BROWN,  "White Oak" },
  { "CFBCAE",  CF_BROWN,  "Almond" },
  { "CBC6B8",  CF_BROWN,  "Bone White" },
  // Brown as it was.
  { "8B4513",  CF_BROWN,  "Saddle Brown" },
  // White with a touch of any hue.
  { "FFFAF2",  CF_WHITE,  "White" },
  { "F4F9FF",  CF_WHITE,  "Ceramic White" },
  { "FFFFF9",  CF_WHITE,  "White" },
  { "FFFFFF",  CF_WHITE,  "White" },
  // The strong colours next to them.
  { "FF6A13",  CF_ORANGE, "Orange" },
  { "FFA500",  CF_ORANGE, "Orange" },
  // Either side of the edge between a pale orange and an orange.
  { "FFCC99",  CF_BROWN,  "chroma 0.40" },
  { "FFC68C",  CF_ORANGE, "chroma 0.45" },
  { "FFD700",  CF_YELLOW, "Gold" },
  { "FFFF00",  CF_YELLOW, "Yellow" },
  { "ADD8E6",  CF_BLUE,   "Light Blue" },
  { "FF69B4",  CF_PINK,   "Hot Pink" },
  { "808080",  CF_GREY,   "Grey" },
  { "000000",  CF_BLACK,  "Black" },
  // See-through: clear without a hue, also a warm one; with a hue it stays.
  { "FFFFFF00", CF_CLEAR, "Clear" },
  { "FFFAF210", CF_CLEAR, "Natural clear" },
  { "D8100C3C", CF_RED,   "Translucent Red" },
  // No colour, or none that can be read.
  { "",        CF_CLEAR,  "none" },
  { "zz0000",  CF_CLEAR,  "broken" },
};

int main() {
  int bad = 0;
  for (const Case& c : CASES) {
    const ColorFamily got = colorFamilyOf(c.hex, 1);
    if (got != c.want) { printf("%s %s: family %d, want %d\n", c.name, c.hex, got, c.want); bad++; }
  }
  if (colorFamilyOf("FFD9A8", 2) != CF_MULTI) { printf("two colours are not multi\n"); bad++; }
  // The tile of brown shows a brown while there is one, not a beige.
  // "6F5B4B" is about as muted as a brown gets before it reads as grey.
  for (const char* brown : { "7B5141", "6F5B4B" })
    for (const char* beige : { "FFD9A8", "D2B48C", "E6D3B5" })
      if (colorFamilyTypicality(brown, CF_BROWN) <= colorFamilyTypicality(beige, CF_BROWN)) {
        printf("%s paints the tile of brown before %s\n", beige, brown); bad++;
      }
  return bad ? 1 : 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    main = Path(tmp) / "main.cpp"
    main.write_text(source, encoding="utf-8")
    binary = Path(tmp) / "test"
    subprocess.run(["c++", "-std=c++11", "-Wall", "-Werror", f"-I{root / 'src'}",
                    str(main), str(root / "src/services/color_family.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("color family: ok")
