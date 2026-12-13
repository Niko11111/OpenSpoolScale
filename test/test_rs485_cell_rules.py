"""Compile the production RS485 load cell frame rules and read the decisions
back: requests and checksums match the examples in the maker's datasheets,
both answer formats decode to the documented weights, and a frame with a
wrong checksum never passes as a reading (services/rs485_cell_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/rs485_cell_rules.h"
#include <cassert>
#include <cstring>

int main() {
  // Modbus protocol sheet: read weight at address 1 and as broadcast.
  uint8_t req[CELL_MB_REQUEST_LEN];
  cellMbBuildRead(1, CELL_MB_REG_WEIGHT, req);
  const uint8_t want1[] = { 0x01, 0x03, 0x00, 0x01, 0x00, 0x02, 0x95, 0xCB };
  assert(memcmp(req, want1, sizeof(want1)) == 0);
  cellMbBuildRead(CELL_MB_BROADCAST, CELL_MB_REG_WEIGHT, req);
  const uint8_t want_ff[] = { 0xFF, 0x03, 0x00, 0x01, 0x00, 0x02, 0x80, 0x15 };
  assert(memcmp(req, want_ff, sizeof(want_ff)) == 0);

  // The write examples' CRCs, checked as whole frames: same algorithm.
  const uint8_t zero_cmd[] = { 0x01, 0x10, 0x00, 0x01, 0x00, 0x02, 0x04,
                               0x00, 0x00, 0x00, 0x01, 0xF3, 0xA3 };
  assert(cellMbFrameOk(zero_cmd, sizeof(zero_cmd)));
  const uint8_t gravity_cmd[] = { 0x01, 0x10, 0x00, 0x09, 0x00, 0x02, 0x04,
                                  0x00, 0x01, 0x7E, 0x9A, 0xC3, 0xCE };
  assert(cellMbFrameOk(gravity_cmd, sizeof(gravity_cmd)));

  // Example 1: -1.000, stable.
  CellReading r{};
  const uint8_t neg[] = { 0x01, 0x03, 0x04, 0x11, 0x30, 0x03, 0xE8, 0xFF, 0xBE };
  assert(cellMbParseWeight(neg, sizeof(neg), &r));
  assert(r.micro == -1000000 && r.stable && r.decimals == 3);
  // Example 2: 120.000, stable, the amount reaching into the E nibble.
  const uint8_t big[] = { 0x01, 0x03, 0x04, 0x01, 0x31, 0xD4, 0xC0, 0xF5, 0x50 };
  assert(cellMbParseWeight(big, sizeof(big), &r));
  assert(r.micro == 120000000LL && r.stable);
  // One flipped bit and the CRC turns it away.
  uint8_t bad[sizeof(neg)];
  memcpy(bad, neg, sizeof(neg));
  bad[6] ^= 0x01;
  assert(!cellMbParseWeight(bad, sizeof(bad), &r));
  // Too short, or not a read answer.
  assert(!cellMbParseWeight(neg, sizeof(neg) - 1, &r));

  // Length of an answer from its head: reply or exception.
  assert(cellMbExpectedLen(neg, 3) == CELL_MB_REPLY_LEN);
  const uint8_t exc[] = { 0x01, 0x83, 0x02 };
  assert(cellMbExpectedLen(exc, 2) == CELL_MB_EXCEPTION_LEN);
  assert(cellMbExpectedLen(neg, 1) == 0);

  // Own protocol: read weight at address 1 and the broadcast "00 05 02 05 0C".
  uint8_t own[CELL_OWN_REQUEST_LEN];
  cellOwnBuildRead(1, CELL_OWN_REG_WEIGHT, own);
  const uint8_t own1[] = { 0x01, 0x05, 0x02, 0x05, 0x0D };
  assert(memcmp(own, own1, sizeof(own1)) == 0);
  cellOwnBuildRead(CELL_OWN_BROADCAST, CELL_OWN_REG_WEIGHT, own);
  const uint8_t own0[] = { 0x00, 0x05, 0x02, 0x05, 0x0C };
  assert(memcmp(own, own0, sizeof(own0)) == 0);
  // Its zero write example "00 63 06 03 6C" carries the same sum.
  const uint8_t own_zero[] = { 0x00, 0x63, 0x06, 0x03, 0x6C };
  assert(cellOwnFrameOk(own_zero, sizeof(own_zero)));

  // The datasheet prints "01 06 02 02 64 00 00 a7 36" and calls it negative.
  // Its sum only holds with 84 in place of 64: bit 7 set, the sign the text
  // names. Division code 4 = 0.002, 0xA7 = 167 divisions: -0.334.
  const uint8_t own_neg[] = { 0x01, 0x06, 0x02, 0x02, 0x84, 0x00, 0x00, 0xA7, 0x36 };
  assert(cellOwnParseWeight(own_neg, sizeof(own_neg), &r));
  assert(r.micro == -334000 && r.stable);
  const uint8_t own_typo[] = { 0x01, 0x06, 0x02, 0x02, 0x64, 0x00, 0x00, 0xA7, 0x36 };
  assert(!cellOwnParseWeight(own_typo, sizeof(own_typo), &r));
  // Second example, address 2: status 0x42 stable, code 6 = 0.01, 0x5F = 95.
  const uint8_t own_pos[] = { 0x02, 0x06, 0x02, 0x42, 0x06, 0x00, 0x00, 0x5F, 0xB1 };
  assert(cellOwnParseWeight(own_pos, sizeof(own_pos), &r));
  assert(r.micro == 950000 && r.stable);
  // Division code F is not in the table.
  uint8_t own_f[sizeof(own_pos)];
  memcpy(own_f, own_pos, sizeof(own_pos));
  own_f[4] = 0x0F;
  own_f[8] = cellOwnSum(own_f, 8);
  assert(!cellOwnParseWeight(own_f, sizeof(own_f), &r));

  // Units: a kilogram cell gives milligrams one to one, a gram cell a
  // thousandth, and nothing overflows the raw count.
  assert(cellMicroToMg(1000000, true) == 1000000);
  assert(cellMicroToMg(1000000, false) == 1000);
  assert(cellMicroToMg(-334000, true) == -334000);
  assert(cellMicroToMg(1LL << 40, true) == INT32_MAX);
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
print("rs485 cell rules ok")
