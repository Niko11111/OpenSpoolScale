"""Compile the production pacing of the AMS presence check and check how the
wait grows while an AMS source does not answer, how soon the first check comes,
and that a spool being read goes first (services/ams_presence.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/ams_presence.h"
#include <cassert>
#include <cstdint>

int main() {
  // Answered: the plain five minutes.
  assert(amsPresenceWaitMs(0) == AMS_PRESENCE_INTERVAL_MS);
  // Each pass in a row without an answer doubles the wait.
  assert(amsPresenceWaitMs(1) == 2 * AMS_PRESENCE_INTERVAL_MS);
  assert(amsPresenceWaitMs(2) == 4 * AMS_PRESENCE_INTERVAL_MS);
  assert(amsPresenceWaitMs(3) == 8 * AMS_PRESENCE_INTERVAL_MS);
  // Never longer than an hour, also for a count that would overflow a shift.
  assert(amsPresenceWaitMs(4) == AMS_PRESENCE_MAX_WAIT_MS);
  assert(amsPresenceWaitMs(40) == AMS_PRESENCE_MAX_WAIT_MS);
  assert(amsPresenceWaitMs(255) == AMS_PRESENCE_MAX_WAIT_MS);

  // Nothing going on, no tag shown since boot: the check may ask.
  AmsPresenceBusy idle{false, false, false, UINT32_MAX};
  assert(!amsPresenceYields(idle));
  // A spool being read and looked up goes first, and so does the spool list.
  AmsPresenceBusy b = idle; b.tag_waiting = true;    assert(amsPresenceYields(b));
  b = idle; b.lookup_running = true;                 assert(amsPresenceYields(b));
  b = idle; b.list_loading = true;                   assert(amsPresenceYields(b));
  // A tag just shown keeps the check off while its lookup, weight and AMS
  // question run, and not a moment longer.
  b = idle; b.since_tag_shown_ms = 0;                assert(amsPresenceYields(b));
  b.since_tag_shown_ms = AMS_PRESENCE_AFTER_TAG_MS - 1;  assert(amsPresenceYields(b));
  b.since_tag_shown_ms = AMS_PRESENCE_AFTER_TAG_MS;      assert(!amsPresenceYields(b));
  // The first check comes within seconds of the network, not twenty.
  static_assert(AMS_PRESENCE_FIRST_MS <= 5000, "first AMS check too late");
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", f"-I{root / 'src'}", str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("AMS presence pace: ok")
