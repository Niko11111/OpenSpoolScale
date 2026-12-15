"""Compile the production empty-spool rules and read the decisions back
(services/empty_spool_rules.h). The threshold is inclusive and negative
remaining values count, because a real reel is easily 10-20 g off the catalog
empty weight (issue #120)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/empty_spool_rules.h"
#include <cassert>

int main() {
  // The remaining is gross minus the empty spool, minus the bag when set.
  assert(emptySpoolRemainingG(250.0f, 207.0f, 0.0f) == 43.0f);
  assert(emptySpoolRemainingG(250.0f, 207.0f, 30.0f) == 13.0f);

  // At or below the threshold asks, negative included.
  assert(emptySpoolShouldAsk(10.0f, 10.0f, true));
  assert(emptySpoolShouldAsk(0.0f, 10.0f, true));
  assert(emptySpoolShouldAsk(-8.0f, 10.0f, true));
  // Above the threshold does not.
  assert(!emptySpoolShouldAsk(11.0f, 10.0f, true));
  // Without an empty spool weight the scale cannot tell and must not ask.
  assert(!emptySpoolShouldAsk(-8.0f, 10.0f, false));

  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "test.cpp"
    binary = Path(tmp) / "test"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("empty spool rules ok")
