"""Compile the production QIDI Box tag builder and check the block it makes."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]

# The printer's colordict, the same 24 entries the firmware holds.
PALETTE = ["FAFAFA", "060606", "D9E3ED", "5CF30F", "63E492", "2850FF", "FE98FE", "DFD628",
           "228332", "99DEFF", "1714B0", "CEC0FE", "CADE4B", "1353AB", "5EA9FD", "A878FF",
           "FE717A", "FF362D", "E2DFCD", "898F9B", "6E3812", "CAC59F", "F28636", "B87F2B"]
COLORS = ["151616", "#FFFFFF", "000000", "FF0000", "0000FF", "00FF00", "808080", "F5A623",
          "7B3F00", "FFD700", "800080", "00CED1", "C0C0C0", "123456", "FEFEFE", "010101"]


def nearest(hex_color):
    r, g, b = (int(hex_color[i:i + 2], 16) for i in (0, 2, 4))

    def dist(p):
        pr, pg, pb = (int(p[i:i + 2], 16) for i in (0, 2, 4))
        return 2 * (r - pr) ** 2 + 4 * (g - pg) ** 2 + 3 * (b - pb) ** 2

    return min(range(24), key=lambda i: (dist(PALETTE[i]), i)) + 1


source = r'''
#include "qidi/qidi_tag.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static void hex(const uint8_t *b) {
  for (int i = 0; i < QIDI_TAG_LEN; i++) printf("%02X", b[i]);
  printf("\n");
}

int main() {
  uint8_t b[QIDI_TAG_LEN];

  // Spool 39 of the printer owner: Sunlu PETG, black. Written to a real tag and
  // read by a Box, which showed QIDI PETG Basic, black.
  qidiTagBuild(b, 39, "PETG", "151616", "Sunlu");
  hex(b);
  assert(qidiTagSpoolId(b) == 39);

  // A QIDI spool: the vendor byte is 1.
  qidiTagBuild(b, 38, "ASA", "#060606", "Qiditech");
  hex(b);
  assert(b[0] == 18 && b[1] == 2 && b[2] == 1);

  // A tag QIDI made carries no marker and so no spool.
  const uint8_t qidi_tag[QIDI_TAG_LEN] = {0x12, 0x02, 0x01};
  assert(qidiTagSpoolId(qidi_tag) == 0);

  // Families end at a boundary.
  assert(qidiTagFilamentIndex("PLA+") == 7);
  assert(qidiTagFilamentIndex("pla") == 7);
  assert(qidiTagFilamentIndex("PETG HF") == 39);
  assert(qidiTagFilamentIndex("PETG-CF") == 42);
  assert(qidiTagFilamentIndex("PLA-CF") == 5);
  assert(qidiTagFilamentIndex("PC") == 23);
  assert(qidiTagFilamentIndex("PC-CF") == 23);
  assert(qidiTagFilamentIndex("PCTG") == 0);
  assert(qidiTagFilamentIndex("PC/ABS") == 34);
  assert(qidiTagFilamentIndex("TPU 95A") == 50);
  assert(qidiTagFilamentIndex("HIPS") == 0);
  assert(qidiTagFilamentIndex("") == 0);
  assert(qidiTagFilamentIndex(nullptr) == 0);

  // No colour, or something that is not one, is the first palette entry.
  assert(qidiTagColorIndex(nullptr) == 1);
  assert(qidiTagColorIndex("") == 1);
  assert(qidiTagColorIndex("#GG0000") == 1);
  assert(qidiTagColorIndex("12345") == 1);
  // An alpha suffix is ignored.
  assert(qidiTagColorIndex("#060606FF") == 2);

  // Ids round trip, the largest the block can hold and the smallest.
  qidiTagBuild(b, 2147483647, "PLA", "", "");
  assert(qidiTagSpoolId(b) == 2147483647);
  qidiTagBuild(b, 1, "PLA", "", "");
  assert(qidiTagSpoolId(b) == 1);
  // An id of zero or below is no spool.
  qidiTagBuild(b, 0, "PLA", "", "");
  assert(qidiTagSpoolId(b) == 0);
  qidiTagBuild(b, -5, "PLA", "", "");
  assert(qidiTagSpoolId(b) == 0);

  // The bytes after the id stay zero.
  qidiTagBuild(b, 123456, "PLA", "FF0000", "x");
  for (int i = 10; i < QIDI_TAG_LEN; i++) assert(b[i] == 0);
  assert(b[3] == 0);

  // Names and palette colours of the index bytes, for showing a tag.
  assert(strcmp(qidiTagFilamentName(39), "PETG Basic") == 0);
  assert(strcmp(qidiTagFilamentName(18), "ASA") == 0);
  assert(strcmp(qidiTagFilamentName(50), "TPU 95A-HF") == 0);
  assert(strcmp(qidiTagFilamentName(9), "") == 0);    // a gap in the printer's list
  assert(strcmp(qidiTagFilamentName(0), "") == 0);
  assert(strcmp(qidiTagFilamentName(51), "") == 0);
  uint8_t rgb[3];
  assert(qidiTagPaletteColor(2, rgb) && rgb[0] == 0x06 && rgb[1] == 0x06 && rgb[2] == 0x06);
  assert(qidiTagPaletteColor(24, rgb) && rgb[0] == 0xB8 && rgb[1] == 0x7F && rgb[2] == 0x2B);
  assert(!qidiTagPaletteColor(0, rgb));
  assert(!qidiTagPaletteColor(25, rgb));

  // Decoding: a scale's tag, QIDI's own, and what is neither.
  QidiTag t;
  qidiTagBuild(b, 39, "PETG", "151616", "Sunlu");
  assert(qidiTagDecode(b, &t) && t.filament == 39 && t.color == 2 && t.vendor == 0 && t.spool_id == 39);
  qidiTagBuild(b, 7, "HIPS", "FF0000", "QIDI");   // a material the list lacks: filament 0
  assert(qidiTagDecode(b, &t) && t.filament == 0 && t.vendor == 1 && t.spool_id == 7);
  assert(qidiTagDecode(qidi_tag, &t) && t.filament == 18 && t.color == 2 && t.spool_id == 0);
  const uint8_t empty[QIDI_TAG_LEN] = {0};
  assert(!qidiTagDecode(empty, &t));
  const uint8_t gap[QIDI_TAG_LEN] = {9, 2, 0};        // no filament 9 in the list
  assert(!qidiTagDecode(gap, &t));
  const uint8_t bad_color[QIDI_TAG_LEN] = {7, 25, 0};
  assert(!qidiTagDecode(bad_color, &t));
  const uint8_t text[QIDI_TAG_LEN] = {'A', 'C', 'C', 'E', 'S', 'S', ' ', '0', '8', '1', '5'};
  assert(!qidiTagDecode(text, &t));
  uint8_t tail[QIDI_TAG_LEN];
  qidiTagBuild(tail, 5, "PLA", "", "");
  tail[15] = 1;                                     // something behind the id
  assert(!qidiTagDecode(tail, &t));
  const uint8_t qidi_extra[QIDI_TAG_LEN] = {7, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3};
  assert(!qidiTagDecode(qidi_extra, &t));

  // Colours, for the other side to check against its own table.
  const char *colors[] = {COLORS_HERE};
  for (const char *c : colors) printf("%u\n", (unsigned)qidiTagColorIndex(c));
  return 0;
}
'''.replace("COLORS_HERE", ", ".join('"%s"' % c for c in COLORS))

with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp) / "t.cpp"
    exe = Path(tmp) / "t"
    src.write_text(source)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-I", str(root / "src"),
                    str(src), str(root / "src/qidi/qidi_tag.cpp"), "-o", str(exe)],
                   check=True)
    out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.split()

assert out[0] == "27020000534D00000027000000000000", out[0]
assert out[1] == "12020100534D00000026000000000000", out[1]
got = [int(x) for x in out[2:]]
want = [nearest(c.lstrip("#")) for c in COLORS]
assert got == want, (got, want)
print("ok")
