#!/usr/bin/env python3
"""Write test/fixtures/snapmaker/<UID>.json from Snapmaker tags read on a U1.

The reads came as one JSON file per tag with all 64 blocks of the MIFARE
Classic 1K and what the printer decoded from them. Only what
test/test_snapmaker_tag.py needs is kept: the UID, the blocks and
decoded_by_printer. The sector trailers (blocks 3, 7, ..., 63) are replaced
by null, at the contributor's request: not one byte of them is written.
null rather than a block of zeros, so a trailer cannot pass for data read
from the card, and the other blocks keep their numbers.

The input is someone else's file: every field is checked before anything is
written, and the output is named after the UID it holds, not after the input.

Usage: tools/gen_snapmaker_fixtures.py <folder with the reads>
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).parents[1]
OUTPUT = ROOT / "test" / "fixtures" / "snapmaker"
BLOCKS_PER_TAG = 64
BLOCKS_PER_SECTOR = 4
UID_HEX = re.compile(r"[0-9A-F]{8}")
BLOCK_HEX = re.compile(r"[0-9A-F]{32}")


def is_trailer(block):
    return block % BLOCKS_PER_SECTOR == BLOCKS_PER_SECTOR - 1


def fixture_from(read, where):
    uid = str(read.get("uid", "")).upper()
    if not UID_HEX.fullmatch(uid):
        sys.exit(f"{where}: uid is not 8 hex digits")
    blocks = read.get("blocks")
    if not isinstance(blocks, list) or len(blocks) != BLOCKS_PER_TAG:
        sys.exit(f"{where}: blocks is not a list of {BLOCKS_PER_TAG}")
    kept = []
    for n, block in enumerate(blocks):
        if is_trailer(n):
            kept.append(None)
            continue
        block = str(block).upper()
        if not BLOCK_HEX.fullmatch(block):
            sys.exit(f"{where}: block {n} is not 32 hex digits")
        kept.append(block)
    if not kept[0].startswith(uid):
        sys.exit(f"{where}: block 0 does not start with the uid")
    printer = read.get("decoded_by_printer")
    if not isinstance(printer, dict) or str(printer.get("CARD_UID", "")).upper() != uid:
        sys.exit(f"{where}: decoded_by_printer is missing or names another uid")
    return uid, {"uid": uid, "blocks": kept, "decoded_by_printer": printer}


def main():
    if len(sys.argv) != 2 or not Path(sys.argv[1]).is_dir():
        sys.exit(__doc__.strip().splitlines()[-1])
    reads = sorted(Path(sys.argv[1]).glob("*.json"))
    if not reads:
        sys.exit(f"{sys.argv[1]}: no .json files")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for path in reads:
        uid, fixture = fixture_from(json.loads(path.read_text()), path.name)
        assert all(fixture["blocks"][n] is None for n in range(BLOCKS_PER_TAG) if is_trailer(n))
        (OUTPUT / f"{uid}.json").write_text(json.dumps(fixture, indent=1) + "\n")
    print(f"{len(reads)} fixtures written to {OUTPUT.relative_to(ROOT)}, trailers replaced by null")


if __name__ == "__main__":
    main()
