"""Compile the production RS485 load cell frame rules and read the decisions
back: requests and checksums match the examples in the maker's Modbus
datasheet, its answers decode to the documented weights, a frame with a wrong
checksum, code or length never passes as a reading, and the driver's two
timing decisions hold (services/rs485_cell_rules.h)."""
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
  // Too short, not a read answer, or the wrong byte count, each with a
  // CRC that is right for what was sent.
  assert(!cellMbParseWeight(neg, sizeof(neg) - 1, &r));
  uint8_t other[sizeof(neg)];
  memcpy(other, neg, sizeof(neg));
  other[1] = 0x04;
  uint16_t crc = cellMbCrc(other, 7);
  other[7] = (uint8_t)(crc & 0xFF);
  other[8] = (uint8_t)(crc >> 8);
  assert(!cellMbParseWeight(other, sizeof(other), &r));
  memcpy(other, neg, sizeof(neg));
  other[2] = 0x02;
  crc = cellMbCrc(other, 7);
  other[7] = (uint8_t)(crc & 0xFF);
  other[8] = (uint8_t)(crc >> 8);
  assert(!cellMbParseWeight(other, sizeof(other), &r));

  // The first cell's own answer (12.12.2026): 01 03 04 11 40 01 3C FF 5A,
  // -0.0316 kg, stable, four decimals.
  const uint8_t first[] = { 0x01, 0x03, 0x04, 0x11, 0x40, 0x01, 0x3C, 0xFF, 0x5A };
  assert(cellMbParseWeight(first, sizeof(first), &r));
  assert(r.micro == -31600 && r.stable && r.decimals == 4);
  // Positive and moving: sign and standstill nibbles both zero.
  uint8_t moving[sizeof(first)];
  memcpy(moving, first, sizeof(first));
  moving[3] = 0x00;
  crc = cellMbCrc(moving, 7);
  moving[7] = (uint8_t)(crc & 0xFF);
  moving[8] = (uint8_t)(crc >> 8);
  assert(cellMbParseWeight(moving, sizeof(moving), &r));
  assert(r.micro == 31600 && !r.stable);
  // Seven decimals do not fit millionths and are refused.
  moving[4] = 0x71;
  crc = cellMbCrc(moving, 7);
  moving[7] = (uint8_t)(crc & 0xFF);
  moving[8] = (uint8_t)(crc >> 8);
  assert(!cellMbParseWeight(moving, sizeof(moving), &r));

  // Length of an answer from its head: reply or exception.
  assert(cellMbExpectedLen(neg, 3) == CELL_MB_REPLY_LEN);
  const uint8_t exc[] = { 0x01, 0x83, 0x02 };
  assert(cellMbExpectedLen(exc, 2) == CELL_MB_EXCEPTION_LEN);
  assert(cellMbExpectedLen(neg, 1) == 0);
  assert(cellMbExpectedLen(neg, 2) == 0);

  // Units: a kilogram cell gives milligrams one to one, a gram cell a
  // thousandth, and nothing overflows the raw count.
  assert(cellMicroToMg(1000000, true) == 1000000);
  assert(cellMicroToMg(1000000, false) == 1000);
  assert(cellMicroToMg(-334000, true) == -334000);
  assert(cellMicroToMg(1LL << 40, true) == INT32_MAX);
  assert(cellMicroToMg(-(1LL << 40), true) == INT32_MIN);

  // Loss after about a second of silence: ten misses at the 100 ms pace,
  // where the 100 ms reply timeout spaces them alike; at a 20 ms pace the
  // timeout still spaces them, and a slow pace keeps the floor of three.
  assert(cellMissesForLoss(100, 100, 1000, 3) == 10);
  assert(cellMissesForLoss(20, 100, 1000, 3) == 10);
  assert(cellMissesForLoss(1000, 100, 1000, 3) == 3);
  assert(cellMissesForLoss(0, 0, 1000, 3) == 3);

  // Fresh up to two intervals in the UART; after a 5 s stall it is not.
  assert(cellAnswerFresh(100, 100, 2));
  assert(cellAnswerFresh(200, 100, 2));
  assert(!cellAnswerFresh(201, 100, 2));
  assert(!cellAnswerFresh(5000, 100, 2));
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
