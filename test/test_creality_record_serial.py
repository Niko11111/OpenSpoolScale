"""Compile the rule that puts the spool id onto an original Creality tag and
check that it changes the serial and nothing else (creality/creality_tag.cpp):
CFSync links by the serial, and the maker's filament has to stay."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]

# The AES calls are not part of the rule; a stub lets the unit build on a host.
mbedtls_stub = r"""
#pragma once
#include <stddef.h>
#define MBEDTLS_AES_ENCRYPT 1
#define MBEDTLS_AES_DECRYPT 0
typedef struct { int unused; } mbedtls_aes_context;
static inline void mbedtls_aes_init(mbedtls_aes_context*) {}
static inline void mbedtls_aes_free(mbedtls_aes_context*) {}
static inline int mbedtls_aes_setkey_enc(mbedtls_aes_context*, const unsigned char*, unsigned) { return 0; }
static inline int mbedtls_aes_setkey_dec(mbedtls_aes_context*, const unsigned char*, unsigned) { return 0; }
static inline int mbedtls_aes_crypt_ecb(mbedtls_aes_context*, int, const unsigned char*, unsigned char*) { return 0; }
"""

source = r"""
#include "creality/creality_tag.h"
#include <cassert>
#include <cstring>

int main() {
  // An original Hyper PLA tag, serial 000001 as Creality writes it.
  const char* original = "AB1240276A21010010CC2200033000000100000" "0";
  assert(strlen(original) == 40);
  char out[41];
  assert(crealityRecordWithSerial(original, 13, out));
  assert(strcmp(out, "AB1240276A21010010CC2200033000001300000" "0") == 0);
  // Six digits at most, as a record the scale builds itself.
  assert(crealityRecordWithSerial(original, 1234567, out));
  assert(strncmp(out + 28, "234567", 6) == 0);
  assert(strncmp(out, original, 28) == 0 && strcmp(out + 34, "000000") == 0);
  // Nothing for a broken record or no spool.
  assert(!crealityRecordWithSerial("AB124", 13, out));
  assert(!crealityRecordWithSerial(nullptr, 13, out));
  assert(!crealityRecordWithSerial(original, 0, out));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    (Path(tmp) / "mbedtls").mkdir()
    (Path(tmp) / "mbedtls" / "aes.h").write_text(mbedtls_stub)
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source)
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
                    "-I", tmp, "-I", str(root / "src"),
                    str(cpp), str(root / "src" / "creality" / "creality_tag.cpp"), "-o", str(binary)],
                   check=True)
    subprocess.run([str(binary)], check=True)
print("creality spool id onto an original: ok")
