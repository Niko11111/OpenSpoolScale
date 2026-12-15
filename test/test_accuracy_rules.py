"""Compile the production accuracy rules and pin the repeatability verdict:
the spread boundaries (<= 1 g good, <= 3 g slight, above large) and the peak
to peak spread itself, including negative readings (services/accuracy_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/accuracy_rules.h"
#include <cassert>
#include <cstdio>

int main() {
  // Verdict boundaries, exactly at the thresholds.
  assert(accuracyVerdict(0.0f) == ACCURACY_GOOD);
  assert(accuracyVerdict(1.0f) == ACCURACY_GOOD);
  assert(accuracyVerdict(1.01f) == ACCURACY_SLIGHT);
  assert(accuracyVerdict(3.0f) == ACCURACY_SLIGHT);
  assert(accuracyVerdict(3.01f) == ACCURACY_LARGE);
  assert(accuracyVerdict(120.0f) == ACCURACY_LARGE);

  // Spread: max - min, negative readings count as themselves.
  const float five[5] = { 100.0f, 100.6f, 100.2f, 100.8f, 100.1f };
  const float spread = accuracySpreadG(five, 5);
  assert(spread > 0.79f && spread < 0.81f);   // 100.8 - 100.0
  const float negatives[3] = { -2.0f, 1.0f, -1.0f };
  assert(accuracySpreadG(negatives, 3) == 3.0f);
  assert(accuracySpreadG(five, 0) == 0.0f);
  assert(accuracySpreadG(five, 1) == 0.0f);

  // A single steady reading: zero spread, verdict good.
  const float same[ACCURACY_CYCLES] = { 42.0f, 42.0f, 42.0f, 42.0f, 42.0f };
  assert(accuracyVerdict(accuracySpreadG(same, ACCURACY_CYCLES)) == ACCURACY_GOOD);
  std::printf("accuracy rules ok\n");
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
print("accuracy rules ok")
