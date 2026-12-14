"""Compile the Snapmaker tag decoder and its key derivation and hold them
against Snapmaker's own reading of the same bytes
(src/snapmaker/snapmaker_tag.cpp, snapmaker_kdf.cpp).

Two kinds of tags. The synthetic ones are built here with struct.pack after
Snapmaker's parser (Snapmaker/u1-klipper, klippy/extras/filament_protocol.py,
m1_proto_data_parse) and cover what no real tag shows yet: the newer
materials and lines, a translucent and a clear colour, several colours, broken
counts, dates and limits. The real ones are tags read on a Snapmaker U1, in
test/fixtures/snapmaker/ (see the README there): each a JSON file with the
blocks and what the printer decoded from them (decoded_by_printer), checked
field by field. Without them the test reports them as skipped, except on
GitHub Actions, where their absence is an error.

The fixtures carry no sector trailers, at the contributor's request. The
original reads do: there the trailers are the printer's own, built from the
keys it derived, so they check the key derivation as well. Point
SNAPMAKER_DUMPS_ORIGINAL at a folder of them to run that check; it is
reported as skipped otherwise.

The key derivation is compiled against OpenSSL in place of mbedtls and held
against Python's hmac, which needs no tag at all.
"""
import hashlib
import hmac
import json
import os
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
fixtures = root / "test" / "fixtures" / "snapmaker"
# The original reads, trailers included, for the key check (see above).
originals = os.environ.get("SNAPMAKER_DUMPS_ORIGINAL", "")

SALT_A = b"Snapmaker_qwertyuiop[,.;]"
SALT_B = b"Snapmaker_qwertyuiop[,.;]_1q2w3e"

MBEDTLS_SHIM = r"""
#pragma once
#include <stddef.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#define MBEDTLS_MD_SHA256 6
typedef struct { int unused; } mbedtls_md_info_t;
static inline const mbedtls_md_info_t* mbedtls_md_info_from_type(int type) {
  static const mbedtls_md_info_t sha256 = {0};
  return type == MBEDTLS_MD_SHA256 ? &sha256 : nullptr;
}
static inline int mbedtls_md_hmac(const mbedtls_md_info_t* info, const unsigned char* key,
                                  size_t key_len, const unsigned char* in, size_t in_len,
                                  unsigned char* out) {
  unsigned int n = 0;
  if (!info) return -1;
  return HMAC(EVP_sha256(), key, (int)key_len, in, in_len, out, &n) ? 0 : -1;
}
"""

# Reads "UID MASK BLOCKS" per line: the UID as 8 hex digits, which of
# sectors 0-2 read ("111"), blocks 0-11 as 384 hex digits. Writes one JSON
# object per line: the decoded tag, the record it fills, the derived keys.
DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include "bambu/bambu_tag.h"
#include "snapmaker/snapmaker_kdf.h"
#include "snapmaker/snapmaker_tag.h"

static void hexBytes(const char* hex, uint8_t* out, size_t n) {
  for (size_t i = 0; i < n; i++) sscanf(hex + 2 * i, "%2hhx", &out[i]);
}

static void str(const char* key, const char* v) {
  printf("\"%s\":\"", key);
  for (; *v; v++) {
    if (*v == '"' || *v == '\\') putchar('\\');
    putchar(*v);
  }
  printf("\",");
}

static void keys(const char* name, uint8_t k[16][6]) {
  printf("\"%s\":[", name);
  for (int s = 0; s < 16; s++) {
    printf(s ? ",\"" : "\"");
    for (int i = 0; i < 6; i++) printf("%02X", k[s][i]);
    printf("\"");
  }
  printf("]");
}

static void printTag(const SnapmakerTag& t) {
  str("vendor", t.vendor); str("manufacturer", t.manufacturer); str("material", t.material);
  str("date", t.production_date);
  printf("\"version\":%u,\"main\":%u,\"sub\":%u,\"alpha\":%u,\"count\":%u,\"mode\":%u,",
         t.version, t.main_type, t.sub_type, t.alpha, t.color_count, t.multi_mode);
  printf("\"rgb\":[%u,%u,%u,%u,%u],\"sku\":%u,", t.rgb[0], t.rgb[1], t.rgb[2], t.rgb[3],
         t.rgb[4], t.sku);
  printf("\"dia\":%u,\"weight\":%u,\"length\":%u,\"dry_t\":%u,\"dry_h\":%u,\"nmax\":%u,"
         "\"nmin\":%u,\"bed_type\":%u,\"bed\":%u,\"l1\":%u,\"l2\":%u,\"rsa\":%u,",
         t.diameter_x100, t.weight_g, t.length_m, t.dry_temp_c, t.dry_hours, t.nozzle_max_c,
         t.nozzle_min_c, t.bed_type, t.bed_temp_c, t.first_layer_c, t.other_layer_c,
         t.rsa_key_version);
}

static void printFilled(const BambuTagData& g) {
  printf("\"g\":{");
  str("material", g.material); str("vendor", g.vendor); str("color_hex", g.color_hex);
  str("date", g.production_date);
  printf("\"color_valid\":%d,\"color_rgb\":%u,\"color_alpha\":%u,\"count\":%u,"
         "\"color2_valid\":%d,\"color2_rgb\":%u,\"color2_alpha\":%u,",
         g.color.valid, g.color.rgb, g.color.alpha, g.color_count, g.color2.valid,
         g.color2.rgb, g.color2.alpha);
  printf("\"dia\":%.2f,\"length\":%d,\"dry_t\":%d,\"dry_h\":%d,\"weight\":%.0f,"
         "\"tmin\":%d,\"tmax\":%d},", g.diameter_mm, g.length_m, g.dry_temp_c, g.dry_hours,
         g.spool_weight, g.temp_min, g.temp_max);
}

int main() {
  static char line[1024];
  while (fgets(line, sizeof(line), stdin)) {
    uint8_t uid[4];
    SnapmakerSector sec[3];
    hexBytes(line, uid, 4);
    hexBytes(line + 13, &sec[0][0][0], sizeof(sec));
    const char* mask = line + 9;
    SnapmakerTag t;
    snapmakerDecode(mask[0] == '1' ? &sec[0] : nullptr, mask[1] == '1' ? &sec[1] : nullptr,
                    mask[2] == '1' ? &sec[2] : nullptr, &t);
    BambuTagData g;
    memset(&g, 0, sizeof(g));
    snapmakerFillTagData(t, &g);
    uint8_t ka[16][6], kb[16][6];
    if (!deriveSnapmakerKeys(uid, ka, kb)) return 2;
    printf("{");
    printTag(t);
    printFilled(g);
    keys("key_a", ka);
    printf(",");
    keys("key_b", kb);
    printf("}\n");
  }
  return 0;
}
"""


def crypto_flags():
    """Compiler and linker flags for OpenSSL's libcrypto."""
    if shutil.which("pkg-config"):
        r = subprocess.run(["pkg-config", "--cflags", "--libs", "libcrypto"],
                           capture_output=True, text=True)
        if r.returncode == 0:
            return r.stdout.split()
    if shutil.which("brew"):
        prefix = subprocess.run(["brew", "--prefix", "openssl@3"], capture_output=True,
                                text=True).stdout.strip()
        if prefix:
            return [f"-I{prefix}/include", f"-L{prefix}/lib", "-lcrypto"]
    return ["-lcrypto"]


def build(tmp):
    shim = Path(tmp) / "shim"
    (shim / "mbedtls").mkdir(parents=True)
    (shim / "mbedtls" / "md.h").write_text(MBEDTLS_SHIM)
    (shim / "Arduino.h").write_text("#pragma once\n")
    driver = Path(tmp) / "driver.cpp"
    driver.write_text(DRIVER)
    binary = Path(tmp) / "driver"
    src = root / "src"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(shim),
                    "-I", str(src), str(driver), str(src / "snapmaker" / "snapmaker_tag.cpp"),
                    str(src / "snapmaker" / "snapmaker_kdf.cpp"),
                    str(src / "services" / "spool_color.cpp"), "-o", str(binary)]
                   + crypto_flags(), check=True)
    return binary


def decode(binary, tags):
    """tags: (uid bytes, mask "111", 12 blocks of 16 bytes) each."""
    lines = "".join(f"{uid.hex().upper()} {mask} {b''.join(blocks).hex().upper()}\n"
                    for uid, mask, blocks in tags)
    out = subprocess.run([str(binary)], input=lines, capture_output=True, text=True, check=True)
    return [json.loads(line) for line in out.stdout.splitlines()]


def kdf(uid, salt, prefix):
    prk = hmac.new(salt, uid, hashlib.sha256).digest()
    return [hmac.new(prk, f"{prefix}{i}".encode() + b"\x01", hashlib.sha256).digest()[:6]
            .hex().upper() for i in range(16)]


# --- synthetic tags --------------------------------------------------------

def tag(vendor=b"Snapmaker", maker=b"Polymaker", main=1, sub=1, count=1, alpha_byte=0,
        mode=0, colours=(0xE72F1D,), sku=34138, dia=175, weight=1000, length=335,
        dry=(55, 6), nozzle=(240, 190), bed=(1, 65), layers=(230, 220), date=b"20260308",
        rsa=0):
    """Blocks 0-11 as Snapmaker's parser reads them; trailers left at zero."""
    z = bytes(16)
    rgb = b"".join(c.to_bytes(3, "big") for c in colours).ljust(16, b"\0")
    b4 = struct.pack("<HHHHBBB", 1, main, sub, 0, count, alpha_byte, mode).ljust(16, b"\0")
    b8 = struct.pack("<HHH", dia, weight, length).ljust(16, b"\0")
    b9 = struct.pack("<8H", dry[0], dry[1], nozzle[0], nozzle[1], bed[0], bed[1], *layers)
    b10 = date.ljust(8, b"\0")[:8] + struct.pack("<H", rsa) + bytes(6)
    return [bytes.fromhex("9068573F") + bytes(12), vendor.ljust(16, b"\0")[:16],
            maker.ljust(16, b"\0")[:16], z,
            b4, rgb, struct.pack("<I", sku).ljust(16, b"\0"), z,
            b8, b9, b10, z]


SYNTHETIC = [
    # name, tag kwargs, mask, checks on the decoded tag (top) and on g_tag (g)
    ("a plain PLA spool", {}, "111",
     {"material": "PLA Basic", "alpha": 255, "sku": 34138, "dia": 175, "date": "20260308",
      "g": {"material": "PLA Basic", "vendor": "Snapmaker", "color_hex": "#E72F1D",
            "color_alpha": 255, "count": 1, "color2_valid": 0, "dia": 1.75, "length": 335,
            "dry_t": 55, "dry_h": 6, "weight": 1000, "tmin": 190, "tmax": 240,
            "date": "20260308"}}),
    ("the longest name, 21 characters, whole", dict(main=17, sub=13), "111",
     {"material": "PETG-CF Full Spectrum", "g": {"material": "PETG-CF Full Spectrum"}}),
    ("cut to 16 before 0.9.3", dict(main=1, sub=13), "111",
     {"g": {"material": "PLA Full Spectrum"}}),
    ("the newer materials", dict(main=24, sub=0), "111", {"material": "PAHT-CF"}),
    ("PA6-CF", dict(main=25, sub=14), "111", {"material": "PA6-CF Glow"}),
    ("PA6-GF", dict(main=26, sub=15), "111", {"material": "PA6-GF Rainbow"}),
    ("ASA-CF", dict(main=27, sub=16), "111", {"material": "ASA-CF Marble"}),
    ("Starlight", dict(main=1, sub=17), "111", {"material": "PLA Starlight"}),
    ("Aero", dict(main=1, sub=18), "111", {"material": "PLA Aero"}),
    ("a material id nobody knows", dict(main=99, sub=2), "111", {"material": "Unknown Matte"}),
    ("a line id nobody knows", dict(main=6, sub=99), "111", {"material": "ASA"}),
    ("translucent: the alpha byte is stored inverted", dict(alpha_byte=0x7F), "111",
     {"alpha": 0x80, "g": {"color_alpha": 0x80, "color_hex": "#E72F1D"}}),
    ("clear: no hue, no hex", dict(alpha_byte=0xFF, colours=(0,)), "111",
     {"alpha": 0, "g": {"color_valid": 1, "color_alpha": 0, "color_hex": ""}}),
    ("three colours: the second one goes to color2",
     dict(count=3, mode=1, colours=(0xFF0000, 0x00FF00, 0x0000FF)), "111",
     {"count": 3, "mode": 1, "rgb": [0xFF0000, 0x00FF00, 0x0000FF, 0, 0],
      "g": {"count": 3, "color2_valid": 1, "color2_rgb": 0x00FF00, "color2_alpha": 255}}),
    ("five colours, all of block 5",
     dict(count=5, colours=(0x111111, 0x222222, 0x333333, 0x444444, 0x555555)), "111",
     {"rgb": [0x111111, 0x222222, 0x333333, 0x444444, 0x555555], "g": {"count": 5}}),
    ("count 0 still shows the first colour", dict(count=0), "111",
     {"count": 0, "g": {"count": 1, "color_hex": "#E72F1D", "color2_valid": 0}}),
    ("count past five is Snapmaker's error: first colour only", dict(count=6), "111",
     {"count": 6, "g": {"count": 1, "color2_valid": 0}}),
    ("implausible diameter, length and drying stay 0",
     dict(dia=0, length=5, dry=(200, 6)), "111",
     {"dia": 0, "length": 5, "dry_t": 200, "g": {"dia": 0.0, "length": 0, "dry_t": 0,
                                                  "dry_h": 0}}),
    ("drying without hours", dict(dry=(55, 0)), "111", {"g": {"dry_t": 0, "dry_h": 0}}),
    ("a date that is not eight digits", dict(date=b"2026AB08"), "111",
     {"date": "", "g": {"date": ""}}),
    ("no date at all", dict(date=b""), "111", {"date": "", "g": {"date": ""}}),
    ("a full vendor block stops at 16", dict(vendor=b"ABCDEFGHIJKLMNOP"), "111",
     {"vendor": "ABCDEFGHIJKLMNOP", "manufacturer": "Polymaker",
      "g": {"vendor": "ABCDEFGHIJKLMNOP"}}),
    ("no vendor: Snapmaker's keys opened it", dict(vendor=b""), "111",
     {"vendor": "", "g": {"vendor": "Snapmaker"}}),
    ("sector 1 unread: no material, no colour", {}, "101",
     {"material": "", "g": {"material": "", "color_valid": 0, "color_hex": "", "count": 0,
                            "weight": 1000}}),
    ("sector 2 unread: no weight, no limits", {}, "110",
     {"g": {"material": "PLA Basic", "weight": 0, "tmin": 0, "tmax": 0, "dia": 0.0,
            "date": ""}}),
    ("RSA key version and the layer temperatures", dict(rsa=3, layers=(235, 225)), "111",
     {"rsa": 3, "l1": 235, "l2": 225, "bed_type": 1, "bed": 65}),
]


def check(actual, expected, where):
    for key, value in expected.items():
        if isinstance(value, dict):
            check(actual[key], value, f"{where}.{key}")
        else:
            assert actual[key] == value, f"{where}.{key}: {actual[key]!r}, expected {value!r}"


# --- real tags read on a Snapmaker U1 --------------------------------------

def printer_view(d):
    """What the decoder must give for Snapmaker's own reading of the tag."""
    p = d["decoded_by_printer"]
    material = p["MAIN_TYPE"] + (" " + p["SUB_TYPE"] if p["SUB_TYPE"] else "")
    rgb = [p[f"RGB_{i}"] for i in range(1, 6)]
    assert p["ARGB_COLOR"] == (p["ALPHA"] << 24) | p["RGB_1"], d["uid"]
    return {"vendor": p["VENDOR"], "manufacturer": p["MANUFACTURER"], "version": p["VERSION"],
            "material": material, "alpha": p["ALPHA"], "count": p["COLOR_NUMS"],
            "mode": p["MULTI_MODE"], "rgb": rgb, "sku": p["SKU"], "dia": p["DIAMETER"],
            "weight": p["WEIGHT"], "length": p["LENGTH"], "dry_t": p["DRYING_TEMP"],
            "dry_h": p["DRYING_TIME"], "nmax": p["HOTEND_MAX_TEMP"],
            "nmin": p["HOTEND_MIN_TEMP"], "bed_type": p["BED_TYPE"], "bed": p["BED_TEMP"],
            "l1": p["FIRST_LAYER_TEMP"], "l2": p["OTHER_LAYER_TEMP"],
            "rsa": p["RSA_KEY_VERSION"],
            "g": {"material": material, "vendor": p["VENDOR"],
                  "color_hex": f"#{p['RGB_1']:06X}", "color_alpha": p["ALPHA"],
                  "weight": p["WEIGHT"], "tmin": p["HOTEND_MIN_TEMP"],
                  "tmax": p["HOTEND_MAX_TEMP"], "dia": p["DIAMETER"] / 100,
                  "length": p["LENGTH"], "dry_t": p["DRYING_TEMP"],
                  "dry_h": p["DRYING_TIME"]}}


def check_real(binary):
    files = sorted(fixtures.glob("*.json")) if fixtures.is_dir() else []
    if not files:
        assert not os.environ.get("GITHUB_ACTIONS"), "test/fixtures/snapmaker/ holds no U1 reads"
        print("snapmaker tag: real U1 dumps skipped, test/fixtures/snapmaker/ holds none")
        return
    dumps = [json.loads(f.read_text()) for f in files]
    # A trailer is null in the fixtures; the decoder never reads it, and the
    # synthetic tags leave it at zero as well.
    tags = [(bytes.fromhex(d["uid"]), "111",
             [bytes.fromhex(b) if b else bytes(16) for b in d["blocks"][:12]])
            for d in dumps]
    decoded = decode(binary, tags)
    for d, out in zip(dumps, decoded):
        check(out, printer_view(d), d["uid"])
        # The U1 never reads the date (it shows 1970-01-01); block 10 holds it.
        date = bytes.fromhex(d["blocks"][10])[:8].decode()
        assert out["date"] == date and out["g"]["date"] == date, (d["uid"], out["date"])
    print(f"snapmaker tag: {len(dumps)} real U1 dumps decode as the printer does")
    check_keys(dumps, decoded)


def check_keys(dumps, decoded):
    """The derived keys against the trailers of the original reads."""
    if not originals:
        print("snapmaker tag: keys against the trailers skipped, SNAPMAKER_DUMPS_ORIGINAL not set")
        return
    trailers = {}
    for f in Path(originals).glob("*.json"):
        d = json.loads(f.read_text())
        trailers[d["uid"].upper()] = [d["blocks"][4 * s + 3].upper() for s in range(16)]
    for d, out in zip(dumps, decoded):
        assert d["uid"] in trailers, (d["uid"], "not among the original reads")
        # The trailers are the printer's: key A in bytes 0-5, key B in 10-15.
        for s, trailer in enumerate(trailers[d["uid"]]):
            assert out["key_a"][s] == trailer[0:12], (d["uid"], s, "key A")
            assert out["key_b"][s] == trailer[20:32], (d["uid"], s, "key B")
    print(f"snapmaker tag: keys A and B match all {16 * len(dumps)} trailers of the original reads")


with tempfile.TemporaryDirectory() as tmp:
    binary = build(tmp)
    synthetic = decode(binary, [(bytes.fromhex("9068573F"), mask, tag(**kw))
                                for _, kw, mask, _ in SYNTHETIC])
    for (name, _, _, expected), out in zip(SYNTHETIC, synthetic):
        check(out, expected, name)
    for uid in ("9068573F", "00000000", "FFFFFFFF", "D08FD7DF"):
        out = decode(binary, [(bytes.fromhex(uid), "111", tag())])[0]
        assert out["key_a"] == kdf(bytes.fromhex(uid), SALT_A, "key_a_"), uid
        assert out["key_b"] == kdf(bytes.fromhex(uid), SALT_B, "key_b_"), uid
    print(f"snapmaker tag: {len(SYNTHETIC)} synthetic tags, key derivation for 4 UIDs: ok")
    check_real(binary)
