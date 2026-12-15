"""Run real LVGL rendering without hardware or downloads.

python3 test/test_label_render_native.py
python3 test/test_label_render_native.py --old-height

The negative control changes only a temporary copy of label_printer.cpp.
It must exit nonzero with 354-row geometry failures. No production file changes.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LVGL = ROOT / '.pio/libdeps/wt32-sc01-plus/lvgl'


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--old-height', action='store_true')
    args = parser.parse_args()
    if not (LVGL / 'lvgl.h').is_file():
        raise SystemExit(f'Installed LVGL required at {LVGL}; this test never downloads dependencies')
    with tempfile.TemporaryDirectory(prefix='label-native-') as directory:
        tmp = Path(directory)
        (tmp / 'hardware').mkdir()
        (tmp / 'Arduino.h').write_text('''#pragma once
#include <stdint.h>
#include <stddef.h>
static inline uint32_t millis(void) { return 0; }
#ifdef __cplusplus
#include <string>
using String = std::string;
#endif
''')
        (tmp / 'esp_heap_caps.h').write_text('''#pragma once
#include <stdlib.h>
#define MALLOC_CAP_SPIRAM 0
inline void* heap_caps_malloc(size_t n, int) { return malloc(n); }
inline void* heap_caps_calloc(size_t n, size_t s, int) { return calloc(n,s); }
inline void heap_caps_free(void* p) { free(p); }
''')
        (tmp / 'hardware/sd_logger.h').write_text('''#pragma once
inline void logSD(const char*) {}
inline void logSDf(const char*, ...) {}
''')
        printer = ROOT / 'src/services/label_printer.cpp'
        if args.old_height:
            text = printer.read_text()
            start = text.index('uint16_t labelPrinterRasterHeight(')
            end = text.index('\nuint16_t labelPrinterRasterWidth(', start)
            text = text[:start] + '''uint16_t labelPrinterRasterHeight(LabelPrinterModel model, uint16_t mm) {
  return labelPrinterDotsForMm(model, mm);
}
''' + text[end:]
            printer = tmp / 'label_printer_old.cpp'
            printer.write_text(text)
        sources = sorted((LVGL / 'src').rglob('*.c'))
        sources += sorted((ROOT / 'src/fonts').glob('*.c'))
        sources += [ROOT / 'src/services' / (name + '.cpp') for name in
                    ('label_render', 'label_draw', 'label_layout', 'label_facts', 'text_util',
                     'label_media', 'label_capacity', 'label_big_id', 'label_digits', 'label_tape')]
        sources += [printer, ROOT / 'src/lang.cpp', ROOT / 'test/native_label_render.cpp']
        flags = ['-O1', '-ffunction-sections', '-fdata-sections', '-DLV_CONF_INCLUDE_SIMPLE',
                 '-I' + str(tmp), '-I' + str(ROOT / 'src'), '-I' + str(LVGL)]

        def compile_one(item):
            index, source = item
            obj = tmp / f'{index}.o'
            compiler = ['cc', '-std=c99'] if source.suffix == '.c' else ['c++', '-std=c++17']
            subprocess.run(compiler + flags + ['-c', str(source), '-o', str(obj)], check=True,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            return str(obj)

        try:
            with ThreadPoolExecutor(max_workers=min(os.cpu_count() or 2, 8)) as pool:
                objects = list(pool.map(compile_one, enumerate(sources)))
        except subprocess.CalledProcessError as error:
            print(error.stderr.decode(), end='')
            raise
        binary = tmp / 'render-test'
        subprocess.run(['c++', *objects, '-Wl,--gc-sections', '-lm', '-o', str(binary)], check=True)
        result = subprocess.run([str(binary)])
        raise SystemExit(result.returncode)


if __name__ == '__main__':
    run()
