"""The pure decision behind the archive offer (issue #121): which kind of offer
a spool's stored state gets - services/spool_detail.h, spoolArchiveOfferKind()."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/spool_detail.h"
#include <cassert>

int main() {
  const float threshold = 10.0f;
  AmsSpoolDetail d = {};
  // Never weighed: the scale cannot judge it, no offer.
  d.remaining_g = SD_WEIGHT_NA; d.archived = false;
  assert(spoolArchiveOfferKind(d, threshold) == 0);
  // Already archived: no offer, however little filament it holds.
  d.remaining_g = 0.0f; d.archived = true;
  assert(spoolArchiveOfferKind(d, threshold) == 0);
  // At or below the threshold counts as empty, negative readings included.
  d.archived = false;
  d.remaining_g = threshold;        assert(spoolArchiveOfferKind(d, threshold) == 1);
  d.remaining_g = 0.0f;             assert(spoolArchiveOfferKind(d, threshold) == 1);
  d.remaining_g = -8.0f;            assert(spoolArchiveOfferKind(d, threshold) == 1);
  // Above the threshold: only the "also archive" choice, the spool still holds.
  d.remaining_g = threshold + 0.1f; assert(spoolArchiveOfferKind(d, threshold) == 2);
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "test.cpp"
    binary = Path(tmp) / "test"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-I", str(root / "src"), str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("spool archive offer kind ok")
