"""Compile the Creality CFS offer rules and check them: which MIFARE tag the
device's tag card and the browser's tag page may write or erase as CFS, and
which question comes before the write (services/cfs_offer_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/cfs_offer_rules.h"
#include <cassert>

int main() {
  // "unsupported" on a tag known to be empty is blank; on an NTAG, or with a
  // record, or not known to be empty, it stays what the cache said.
  assert(cfsShowsBlank(true, "unsupported", true));
  assert(!cfsShowsBlank(true, "unsupported", false));
  assert(!cfsShowsBlank(false, "unsupported", true));
  assert(!cfsShowsBlank(true, "Creality", true));
  assert(!cfsShowsBlank(true, nullptr, true));

  // Writable: only with Creality tags on, only MIFARE, and only a positive list.
  assert(cfsWritable(true, true, "Creality", false));
  assert(cfsWritable(true, true, "blank", false));
  assert(cfsWritable(true, true, "unsupported", true));
  assert(!cfsWritable(true, true, "unsupported", false));
  assert(!cfsWritable(false, true, "blank", false));
  assert(!cfsWritable(true, false, "blank", false));
  // Bambu and Snapmaker never, not even with a stale factory-key mark.
  assert(!cfsWritable(true, true, "Bambu", true));
  assert(!cfsWritable(true, true, "Snapmaker", true));
  assert(!cfsWritable(true, true, nullptr, true));

  // Erasable: a CFS record only.
  assert(cfsErasable(true, true, "Creality"));
  assert(!cfsErasable(true, true, "blank"));
  assert(!cfsErasable(true, true, "unsupported"));
  assert(!cfsErasable(true, true, "Bambu"));
  assert(!cfsErasable(false, true, "Creality"));
  assert(!cfsErasable(true, false, "Creality"));

  // The question. A CFS record decides over a stale factory-key mark.
  assert(cfsAskVariant(true, true, true, false, false) == CFS_ASK_OWN);
  assert(cfsAskVariant(true, true, false, true, false) == CFS_ASK_SERIAL);
  assert(cfsAskVariant(true, true, false, false, false) == CFS_ASK_FOREIGN);
  assert(cfsAskVariant(true, false, true, true, false) == CFS_ASK_FOREIGN);
  assert(cfsAskVariant(true, true, true, false, true) == CFS_ASK_OWN);
  assert(cfsAskVariant(false, false, false, false, true) == CFS_ASK_HELD);
  assert(cfsAskVariant(false, false, false, false, false) == CFS_ASK_BLANK);

  // Only the blank question writes without an overwrite.
  assert(!cfsAskOverwrites(CFS_ASK_BLANK));
  assert(cfsAskOverwrites(CFS_ASK_OWN) && cfsAskOverwrites(CFS_ASK_FOREIGN));
  assert(cfsAskOverwrites(CFS_ASK_SERIAL) && cfsAskOverwrites(CFS_ASK_HELD));
  // QIDI Box: its own tags, blank ones and held data; never Bambu, Snapmaker
  // or a CFS tag, which sits under Creality's key.
  assert(qidiWritable(true, true, "QIDI", false));
  assert(qidiWritable(true, true, "blank", false));
  assert(qidiWritable(true, true, "unsupported", true));
  assert(!qidiWritable(true, true, "unsupported", false));
  assert(!qidiWritable(true, true, "Creality", true));
  assert(!qidiWritable(true, true, "Bambu", true));
  assert(!qidiWritable(false, true, "blank", false));
  assert(!qidiWritable(true, false, "blank", false));
  assert(qidiErasable(true, true, "QIDI"));
  assert(!qidiErasable(true, true, "blank"));
  assert(!qidiErasable(false, true, "QIDI"));
  // QIDI on takes the write over from CFS; erasing follows each tag's switch.
  assert(mifareWritable(true, true, true, "QIDI", false));
  assert(!mifareWritable(true, true, true, "Creality", false));
  assert(mifareWritable(false, true, true, "Creality", false));
  assert(!mifareWritable(false, true, true, "QIDI", false));
  assert(!mifareWritable(false, false, true, "blank", false));
  assert(mifareErasable(true, true, true, "Creality"));
  assert(mifareErasable(true, false, true, "QIDI"));
  assert(!mifareErasable(false, true, true, "QIDI"));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", f"-I{root / 'src'}", str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("cfs offer rules: ok")
