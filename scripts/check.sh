#!/usr/bin/env bash
# House rules of this project, checked by machine instead of by memory.
# Runs locally (scripts/check.sh) and in CI on every push and pull request.
# Exit 1 on any finding. Warnings are printed but do not fail the run.
set -u
cd "$(dirname "$0")/.."

fail=0
warn=0
ok()   { printf 'ok    %s\n' "$*"; }
bad()  { printf 'FAIL  %s\n' "$*"; fail=1; }
warnf(){ printf 'warn  %s\n' "$*"; warn=1; }

# Tracked text files. Notes/ and Handovers/ are not in git and stay out.
tracked() { git ls-files -z -- src platformio.ini partitions.csv copy_release.py README.md BUILDING.md .github scripts tools; }

# 1. No em-dash anywhere: it breaks Xtensa GCC 8.4.0 in comments with
#    misleading errors and renders as a box in LVGL strings.
hits=$(tracked | xargs -0 env LC_ALL=C grep -n $'\xe2\x80\x94' 2>/dev/null || true)
if [ -n "$hits" ]; then bad "em-dash (U+2014) found:"; echo "$hits" | sed 's/^/        /'; else ok "no em-dash in tracked files"; fi

# 2. T(id) is never copied with a bare strncpy: that form does not terminate.
hits=$(grep -rnE 'strncpy\s*\([^,]+,\s*T\(' src | grep -vE '^[^:]+:[0-9]+:\s*//' || true)
if [ -n "$hits" ]; then bad "strncpy(buf, T(...)) - use copyT() or snprintf():"; echo "$hits" | sed 's/^/        /'; else ok "no strncpy on T()"; fi

# 3. lv_scr_load() causes reboots; the overlay architecture replaces it.
hits=$(grep -rn 'lv_scr_load(' src | grep -vE '^[^:]+:[0-9]+:\s*//' || true)
if [ -n "$hits" ]; then bad "lv_scr_load() is banned:"; echo "$hits" | sed 's/^/        /'; else ok "no lv_scr_load()"; fi

# 4. setPassiveActivationRetries(0) locks the PN532 I2C bus (Error 263).
hits=$(grep -rnE 'setPassiveActivationRetries\s*\(\s*0(x0+)?\s*\)' src || true)
if [ -n "$hits" ]; then bad "setPassiveActivationRetries(0) is blacklisted:"; echo "$hits" | sed 's/^/        /'; else ok "no setPassiveActivationRetries(0)"; fi

# 5. The version lives in two places and they must agree. A public release
#    is never a bare "-beta": the CI guard and version_compare rank it at 0.
v_cfg=$(sed -nE 's/^#define[[:space:]]+FW_VERSION[[:space:]]+"([^"]+)".*/\1/p' src/app_config.h | head -1)
v_main=$(sed -nE 's|^//[[:space:]]+Version:[[:space:]]+(v[^[:space:]]+).*|\1|p' src/main.cpp | head -1)
if [ -z "$v_cfg" ]; then bad "FW_VERSION not found in src/app_config.h"; fi
if [ -z "$v_main" ]; then bad "Version line not found in the src/main.cpp header"; fi
if [ -n "$v_cfg" ] && [ -n "$v_main" ]; then
  if [ "$v_cfg" != "$v_main" ]; then bad "version mismatch: app_config.h says $v_cfg, main.cpp header says $v_main";
  elif ! echo "$v_cfg" | grep -qE '^v[0-9]+\.[0-9]+\.[0-9]+(-beta\.[0-9]+)?$'; then bad "version '$v_cfg' is not vX.Y.Z or vX.Y.Z-beta.N";
  else ok "version $v_cfg in both places"; fi
fi

# 6. Every string has a German and an English text. The row count itself is a
#    static_assert in lang.cpp; this catches an empty cell, which compiles.
#    Whether every row has French is rule 10's coverage, which reads the
#    working file: the cell here holds the English for a row nobody has
#    translated, so it cannot tell. The table is
#    tokenized rather than matched by a regex, which skipped every row that
#    starts with an LV_SYMBOL macro or spans several literals and still said
#    "ok". The rows found are counted against the enum, so a parser that has
#    fallen out of step with the file fails instead of passing on nothing.
hits=$(python3 - <<'PY'
import re
TOK = re.compile(r'"(?:[^"\\]|\\.)*"|//[^\n]*|/\*.*?\*/|[A-Za-z_]\w*|[{},;]|\s+|.', re.S)
src = open("src/lang.cpp", encoding="utf-8").read()
body = src[src.index("{", src.index("STRINGS[]")) + 1:]
rows, ids, depth, cell, cells = [], [], 0, [], None
for t in TOK.findall(body):
    if t.startswith("//"):
        m = re.search(r"STR_\w+", t)
        if m and depth == 0 and len(ids) < len(rows): ids.append(m.group(0))
        continue
    if t.startswith("/*") or t.isspace(): continue
    if t == "{":
        depth += 1; cells, cell = [], []
        while len(ids) < len(rows): ids.append("?")
        continue
    if t == "}":
        if depth == 0: break
        depth -= 1; cells.append(cell); rows.append(cells); continue
    if depth == 0: continue
    if t == ",": cells.append(cell); cell = []
    else: cell.append(t)
while len(ids) < len(rows): ids.append("?")

def blank(c):
    return all(t.startswith('"') and not t[1:-1].strip() for t in c)

for sid, r in zip(ids, rows):
    if len(r) < 2 or blank(r[0]) or blank(r[1]):
        print(f"{sid}: a German or English cell is empty")
no_fr = sum(1 for r in rows if len(r) < 3 or blank(r[2]))

hdr = open("src/lang.h", encoding="utf-8").read()
enum = hdr[hdr.index("enum StringID"):]
enum = re.sub(r"//[^\n]*", "", enum[enum.index("{") + 1:enum.index("STR_COUNT")])
print(f"#rows={len(rows)}")
print(f"#enum={len(re.findall(r'STR_[A-Za-z0-9_]+', enum))}")
print(f"#nofr={no_fr}")
PY
)
rows=$(echo "$hits" | sed -n 's/^#rows=//p'); enum=$(echo "$hits" | sed -n 's/^#enum=//p'); nofr=$(echo "$hits" | sed -n 's/^#nofr=//p')
empties=$(echo "$hits" | grep -v '^#' || true)
if [ -z "$rows" ] || [ "$rows" -eq 0 ] || [ "$rows" != "$enum" ]; then bad "lang.cpp: parsed ${rows:-0} rows but the enum has ${enum:-?} - this check is out of step with the table";
elif [ -n "$empties" ]; then bad "lang.cpp has empty cells:"; echo "$empties" | sed 's/^/        /';
else ok "lang.cpp: $rows rows match the enum, no empty German or English cell, $nofr without French"; fi

# 7. Every fetch in a page has a catch: a closed gate answers 403 as text,
#    r.json() throws, and an uncaught rejection leaves an empty card.
for p in src/web/pages/*.cpp; do
  f=$(grep -o 'fetch(' "$p" | wc -l | tr -d ' '); c=$(grep -o '\.catch(' "$p" | wc -l | tr -d ' ')
  if [ "$c" -lt "$f" ]; then bad "$p: $f fetch( but only $c .catch("; else ok "$p: $f fetch, $c catch"; fi
done

# 8. Names are cut with utf8Cut(), never with %.Ns. Reported, not enforced:
#    the same form is fine on ASCII (hex colours, ISO dates, UIDs).
hits=$(grep -rnE '%\.[0-9]+s' src --include='*.cpp' | grep -vE 'iso|hex|uid|uuid|tag|rgba|color|prefix|raw \+|%\.6s|%\.2s|%\.4s' || true)
if [ -n "$hits" ]; then warnf "%.Ns on something that may carry UTF-8 (use utf8Cut for names):"; echo "$hits" | sed 's/^/        /'; else ok "no suspicious %.Ns"; fi

# 9. The JavaScript the pages emit parses. Two levels of escaping, and the
#    compiler checks only one.
if command -v node >/dev/null 2>&1; then
  if python3 scripts/check_web_js.py; then ok "web page scripts parse"; else bad "web page scripts: see above"; fi
else
  bad "node not found - needed to check the web page scripts"
fi

# 10. The French column: printf conversions in the same order as German,
#     browser placeholders, buffer sizes in bytes, glyphs the fonts carry, and
#     the hard width budgets. Both tools measure icons from LVGL's symbol
#     header, which only exists once the firmware has been built, so without
#     it this is skipped with a warning rather than failed. Rule 6 cannot say
#     how much is translated: an untranslated row is written with its English
#     text in the French cell, and only tools/lang_fr.jsonl knows the difference.
LVGL_SYMBOLS=.pio/libdeps/wt32-sc01-plus/lvgl/src/font/lv_symbol_def.h
# Coverage first and always: it needs no fonts. A new text comes with its
# French (lang_fr.py apply); left out, the gap grew to 71 rows without anyone
# noticing.
if [ -f tools/lang_fr.py ]; then
  out=$(python3 tools/lang_fr.py coverage 2>&1); rc=$?
  sum=$(echo "$out" | grep -E '^[[:space:]]*[0-9]+ rows, ' | tail -1 | sed 's/^[[:space:]]*//')
  if [ "$rc" -ne 0 ]; then bad "French coverage: ${sum:-failed} - add the French with tools/lang_fr.py apply"; echo "$out" | grep -E '^[[:space:]]+E ' | head -20 | sed 's/^/      /';
  else ok "French coverage: ${sum:-checked}"; fi
fi
if [ ! -f tools/lang_fr.py ]; then
  ok "no French tooling in this tree - nothing to check"
elif [ ! -f "$LVGL_SYMBOLS" ]; then
  warnf "French checks skipped: $LVGL_SYMBOLS is missing, build the firmware once"
else
  out=$(python3 tools/lang_fr.py check 2>&1); rc=$?
  sum=$(echo "$out" | grep -E '^[[:space:]]*[0-9]+ rows, ' | tail -1 | sed 's/^[[:space:]]*//')
  if [ "$rc" -ne 0 ]; then bad "tools/lang_fr.py check: ${sum:-failed}"; echo "$out" | grep -E '^[[:space:]]+E ' | sed 's/^/      /';
  else ok "French column: ${sum:-checked}"; fi
  out=$(python3 tools/fit_check.py --gate 2>&1); rc=$?
  sum=$(echo "$out" | grep -E 'budget\(s\) measured' | tail -1 | sed 's/^[[:space:]]*//')
  if [ "$rc" -ne 0 ]; then bad "tools/fit_check.py --gate: ${sum:-failed}"; echo "$out" | tail -12 | sed 's/^/        /';
  else ok "French widths: ${sum:-checked}"; fi
fi

# 11. The countable conventions, held against a committed baseline: what an
#     LVGL handler does, colours written as numbers, captions past the string
#     table, German comments. A number may stay or fall, never rise. A file
#     already over 1000 lines may grow, which is reported and does not fail
#     the run; a file that crosses the limit does. The scanners are tested
#     first, so that a broken one cannot report a clean tree.
if ! python3 scripts/check_conventions.py --selftest >/dev/null 2>&1; then
  bad "conventions: the ratchet fails its own self-test (run it with --selftest)"
else
  out=$(python3 scripts/check_conventions.py 2>&1); rc=$?
  sum=$(echo "$out" | grep -E '^ratchet: ' | tail -1)
  if [ "$rc" -ne 0 ]; then
    bad "conventions ${sum:-ratchet: failed}"
    echo "$out" | grep -E '^(fail|warn): ' | sed 's/^/        /'
    echo "        python3 scripts/check_conventions.py --verbose lists every finding"
  else
    ok "conventions ${sum:-ratchet: checked}"
    grown=$(echo "$out" | grep -E '^warn: ' || true)
    if [ -n "$grown" ]; then warnf "files already over 1000 lines grew:"; echo "$grown" | sed 's/^warn: /        /'; fi
  fi
fi

# 12. The binary fits the 6 MB app slot of partitions.csv. Since v0.8.3 it
#     may outgrow the 3 MB slots of devices flashed before September 2026:
#     OTA never rewrites the partition table, so such a device reads the size
#     from version.json and offers the web flasher instead of the update
#     (partition_layout.h). Only checkable once the firmware has been built.
FW_BIN=.pio/build/wt32-sc01-plus/firmware.bin
OTA_MAX_APP_BYTES=6291456
if [ ! -f "$FW_BIN" ]; then
  warnf "binary size skipped: $FW_BIN is missing, build the firmware once"
else
  size=$(wc -c < "$FW_BIN" | tr -d ' ')
  if [ "$size" -gt "$OTA_MAX_APP_BYTES" ]; then
    bad "firmware.bin is $size bytes, more than the $OTA_MAX_APP_BYTES byte app slot"
  else
    ok "firmware.bin: $size of $OTA_MAX_APP_BYTES bytes ($(( size * 100 / OTA_MAX_APP_BYTES )) %)"
  fi
fi

# 13. The web pages' palettes against the panel's. The stylesheet in
#     web/web_static.cpp is written by hand, not generated from
#     ui/theme_palette.h, so a colour changed on one side stays as it was on
#     the other. Paired tokens may differ only by a recorded difference
#     (scripts/palette_baseline.json); every palette needs its web block, and
#     every block every colour.
out=$(python3 scripts/check_palettes.py 2>&1); rc=$?
sum=$(echo "$out" | grep -E '^palettes: ' | tail -1)
sum=${sum:-palettes: the tables could not be read}
if [ "$rc" -ne 0 ]; then
  bad "web palettes: ${sum#palettes: }"
  echo "$out" | grep -E '^fail: ' | sed 's/^/        /'
  echo "        python3 scripts/check_palettes.py --write-baseline records a difference once it is decided"
else
  ok "web palettes: ${sum#palettes: }"
fi

# 14. A MIFARE Classic block is written in one place: services/mifare_write.cpp
#     holds the rules that keep sector 0, the trailers and other people's
#     tags (Bambu's above all) whole. A write anywhere else would go around
#     them. The reader layer that defines the call is the only other mention.
hits=$(grep -rn 'nfcWriteMifareBlock' src | grep -vE '^src/(services/mifare_write\.cpp|hardware/nfc\.(cpp|h)):' || true)
if [ -n "$hits" ]; then bad "nfcWriteMifareBlock outside services/mifare_write.cpp:"; echo "$hits" | sed 's/^/        /'; else ok "MIFARE blocks written only through services/mifare_write.cpp"; fi
#     The same for an NTAG page: services/ntag_pages.cpp keeps pages 0-3 (UID,
#     lock bytes, capability container) whole and marks the tag unfinished
#     before the first page; every record goes through it.
hits=$(grep -rn 'nfcWriteNtagPage' src | grep -vE '^src/(services/ntag_pages\.cpp|hardware/nfc\.(cpp|h)):' || true)
if [ -n "$hits" ]; then bad "nfcWriteNtagPage outside services/ntag_pages.cpp:"; echo "$hits" | sed 's/^/        /'; else ok "NTAG pages written only through services/ntag_pages.cpp"; fi
#     And for an ISO 15693 block: openprinttag/opt_write.cpp writes only an
#     OpenPrintTag's aux region, the blocks that change, each read back.
hits=$(grep -rn 'nfcWriteVicinityBlock' src | grep -vE '^src/(openprinttag/opt_write\.cpp|hardware/nfc\.(cpp|h)):' || true)
if [ -n "$hits" ]; then bad "nfcWriteVicinityBlock outside openprinttag/opt_write.cpp:"; echo "$hits" | sed 's/^/        /'; else ok "ISO 15693 blocks written only through openprinttag/opt_write.cpp"; fi
#     Below that call sit the chip drivers. Reaching them directly would skip
#     the guards above, so their write calls stay inside the reader layer.
hits=$(grep -rnE 'pn532Write(NtagPage|MifareBlock)|pn7160Write(NtagPage|MifareBlock|VicinityBlock)|ntag2xx_WritePage|mifareclassic_WriteDataBlock' src | grep -vE '^src/hardware/nfc(_pn532|_pn7160)?\.(cpp|h):' || true)
if [ -n "$hits" ]; then bad "chip write call outside hardware/nfc*:"; echo "$hits" | sed 's/^/        /'; else ok "chip write calls only inside hardware/nfc*"; fi
#     The page and record helpers have external linkage only so the tag files
#     can share them; the header that declares them belongs to those files.
hits=$(grep -rln 'tag_write_internal\.h' src | grep -vE '^src/services/(tag_write|ntag_pages|tag_format_ace|tag_format_openspool|tag_format_tigertag|tag_tiger_weight|tag_inspect)\.cpp$|^src/services/tag_write_internal\.h$' || true)
if [ -n "$hits" ]; then bad "tag_write_internal.h included outside the tag files:"; echo "$hits" | sed 's/^/        /'; else ok "tag_write_internal.h only in the tag files"; fi
#     The same for the scan: the state the loop shares with it, and the state
#     its three files share, have external linkage for them alone.
hits=$(grep -rln 'app_loop_shared\.h' src | grep -vE '^src/app/(app_loop|tag_scan|tag_scan_mifare|tag_scan_ntag)\.cpp$|^src/app/app_loop_shared\.h$' || true)
if [ -n "$hits" ]; then bad "app_loop_shared.h included outside the loop and the scan:"; echo "$hits" | sed 's/^/        /'; else ok "app_loop_shared.h only in the loop and the scan"; fi
hits=$(grep -rln 'tag_scan_internal\.h' src | grep -vE '^src/app/(tag_scan|tag_scan_mifare|tag_scan_ntag)\.cpp$|^src/app/tag_scan_internal\.h$' || true)
if [ -n "$hits" ]; then bad "tag_scan_internal.h included outside the scan files:"; echo "$hits" | sed 's/^/        /'; else ok "tag_scan_internal.h only in the scan files"; fi

# 15. Raw flash in the data partition is written only by the owners of the
#     regions in services/data_layout.h. A new writer that sums its offset
#     from the sizes before it lands on a region nobody rebuilds (the climate
#     days); its region gets a line in data_layout.h first, then its file a
#     place in this list.
hits=$(grep -rlE 'esp_partition_(write|write_raw|erase_range)\b' src | grep -vE '^src/(hardware/flash_log|bambu/bambu_catalog|services/tag_family|services/filament_db_store|services/climate_days)\.cpp$' || true)
if [ -n "$hits" ]; then bad "raw flash written outside the regions of services/data_layout.h:"; echo "$hits" | sed 's/^/        /'; else ok "raw flash written only by the owners in services/data_layout.h"; fi

# 16. Every stored setting is classified in tools/settings_sides.tsv: on the
#     scale, in the browser, both, or internal state, with a reason when it is
#     one side only. A setting added on one side has to say where the other is
#     or why there is none, and the places named have to exist. The scanner is
#     tested first, like rule 11's.
if ! python3 scripts/check_settings_sides.py --selftest >/dev/null 2>&1; then
  bad "settings sides: the scanner's selftest fails (python3 scripts/check_settings_sides.py --selftest)"
elif out=$(python3 scripts/check_settings_sides.py 2>&1); then
  ok "settings classified: $(echo "$out" | tail -1)"
else
  bad "settings sides, see tools/settings_sides.tsv:"; echo "$out" | sed 's/^/        /'
fi

# 17. The ESP-IDF components the build used are the ones dependencies.lock
#     names, and every pin in idf_constraints.txt agrees with the lock. A
#     rebuild of the IDF libraries resolves anew and used to drift silently:
#     every release since v0.8.3 carried a newer mdns than the lock said.
out=$(python3 scripts/check_component_versions.py 2>&1); rc=$?
if [ "$rc" -eq 0 ]; then ok "IDF components: $out"
elif [ "$rc" -eq 2 ] || [ "$rc" -eq 3 ]; then warnf "IDF components: $out"
else bad "IDF components differ from dependencies.lock:"; echo "$out" | sed 's/^/        /'; fi

# 18. AmsSlotState (9.5 kB, services/ams_slots.h) never lands on a task
#     stack: the loop task has 16 kB. Since its job fields got starting
#     values, `s = AmsSlotState{}` builds the whole value as a stack copy
#     first; two nested ones restarted every scale with an AMS printer 30 s
#     after boot (beta.211). amsSlotStateClear() empties one in place. Also
#     caught: a local of the type; a static one or one behind psramNew() is
#     fine, references and pointers are not matched.
hits=$(grep -rnE 'AmsSlotState\s*(\{\s*\}|\(\s*\))|^\s+AmsSlotState\s+\w+\s*(;|=|\{)' src | grep -vE '^src/services/ams_slots\.h:|^[^:]+:[0-9]+:\s*//' || true)
if [ -n "$hits" ]; then bad "AmsSlotState built on the stack - use amsSlotStateClear() or psramNew():"; echo "$hits" | sed 's/^/        /'; else ok "no AmsSlotState on a task stack"; fi

echo
if [ "$fail" -ne 0 ]; then echo "check.sh: FAILED"; exit 1; fi
if [ "$warn" -ne 0 ]; then echo "check.sh: passed with warnings"; else echo "check.sh: all checks passed"; fi
exit 0
