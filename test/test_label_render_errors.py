"""Exercise the actual scale/web error consumers with a refused renderer boundary."""
from pathlib import Path
import json
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def function(path, name):
    text = (ROOT / path).read_text()
    start = text.index(name + '(')
    start = text.rfind('\n', 0, start) + 1
    end = text.index('\n}', start) + 2
    return text[start:end]


source = r'''
#include <cassert>
#include <string>
enum LabelPrintResult { LP_OK, LP_BAD_RASTER, LP_SERVER_LABEL, LP_QR_NO_FIT };
enum { STR_W_L_PREVIEW_FAIL, STR_PRN_ERR_NO_SPOOL, STR_PRN_ERR_QR_FIT };
enum LabelKind { LABEL_KIND_SPOOL, LABEL_KIND_FILAMENT };
enum { LO_PORTRAIT, PS_THUMB_MAX_W, PS_THUMB_MAX_H };
static bool hint = false, s_px = true;
void showQrHint(bool on) { hint = on; }
int thumbMaxW(bool) { return PS_THUMB_MAX_W; }
struct LabelPrinterConfig { int model=0; };
bool labelPrinterIsTape(int) { return false; }
struct SpoolLabelData { int id = 42; };
struct LabelLayout {};
struct LabelRaster { int content_width = 450; bool qr_left_off = true; };
struct LabelThumbSpec { int x, w; bool turned; int mw, mh; };
struct WebServer { int status = 0; std::string body;
  void send(int s, const char*, const char* b) { status = s; body = b; }
};
static LabelPrintResult failure = LP_BAD_RASTER;
static std::string message;
static bool picture = false, s_waiting = false, label_dates_pending = false;
static LabelKind s_kind = LABEL_KIND_SPOOL;
const char* T(int id) { return id == STR_PRN_ERR_QR_FIT ? "QR does not fit; try Standard or a shorter code" : "generic"; }
int labelPrintResultString(LabelPrintResult r) { return r == LP_QR_NO_FIT ? STR_PRN_ERR_QR_FIT : STR_W_L_PREVIEW_FAIL; }
void printCardTick() {}
int labelServerPrintRaster(const LabelPrinterConfig&, int, LabelRaster*, void (*)()) { return 200; }
void labelSpoolFetchDates(SpoolLabelData*) {}
LabelLayout labelLayoutLoad(LabelKind = LABEL_KIND_SPOOL) { return {}; }
LabelPrinterConfig labelPrinterLoadConfig() { return {}; }
bool labelServerInUse() { return false; }
bool serverLabel() { return false; }
bool labelSpoolLast(SpoolLabelData*) { return true; }
bool labelSpoolDatesKnown() { return true; }
void sampleSpool(SpoolLabelData*) {}
bool labelLayoutOption(const LabelLayout&, int) { return false; }
int labelPrinterContentX(const LabelPrinterConfig&) { return 0; }
void labelRasterFree(LabelRaster*) {}
void sendServerPreview(WebServer&, const LabelPrinterConfig&) {}
void previewFromServer(const LabelPrinterConfig&, int) {}
void sendRasterBmp(WebServer&, const LabelRaster&, int, bool) { picture = true; }
void showPicture(const LabelRaster&, const LabelThumbSpec&) { picture = true; }
void showMessage(const char* text) { message = text; }
bool labelRenderSpool(const LabelPrinterConfig&, const LabelLayout&, const SpoolLabelData&,
                      LabelRaster*) {
  return failure == LP_OK;
}
bool labelRenderFilament(const LabelPrinterConfig& c, const LabelLayout& l, const SpoolLabelData& s,
                         LabelRaster* r) {
  return labelRenderSpool(c, l, s, r);
}
'''
source += function('src/ui/printer_screen.cpp', 'spoolRaster')
source += function('src/ui/print_sheet.cpp', 'renderPreview')
source += function('src/web/pages/page_label.cpp', 'sendPreview')
source += r'''
int main() {
  for (LabelKind kind : {LABEL_KIND_SPOOL, LABEL_KIND_FILAMENT}) {
    s_kind = kind;
    LabelRaster r;
    SpoolLabelData spool;
    picture = false;
    assert(spoolRaster({}, spool, false, kind, &r) == LP_BAD_RASTER);
    renderPreview();
    assert(message == "generic" && !picture && !hint);
    WebServer web;
    sendPreview(web, kind);
    assert(web.status == 409 && web.body == "generic" && !picture);
    failure = LP_OK;
    assert(spoolRaster({}, spool, false, kind, &r) == LP_OK);
    renderPreview();
    assert(picture && hint);
    failure = LP_BAD_RASTER;
  }
}
'''


def test_consumers():
    with tempfile.TemporaryDirectory(prefix='label-errors-') as tmp:
        cpp = Path(tmp) / 'test.cpp'
        cpp.write_text(source)
        binary = Path(tmp) / 'test'
        subprocess.run(['c++', '-std=c++17', str(cpp), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


def test_browser():
    text = (ROOT / 'src/web/pages/page_label.cpp').read_text()
    start = text.index('static void scriptFunctions(')
    end = text.index('static void scriptBindings(', start)
    body = re.sub(r'^\s*//[^\n]*', '', text[start:end], flags=re.M)
    js = ''.join(json.loads(s) for s in re.findall(r'"(?:\\.|[^"\\])*"', body))
    start = js.index('function preview(') if 'function preview(' in js else js.index('function pic(d)')
    js = js[start:js.index('function srcRow(d)', start)]
    script = r'''
const elements = {
 'lp': {src:'old',parentNode:{style:{}},removeAttribute(){this.src='';}},
 'lp-s': {textContent:'',classList:{add(){}}}
};
const $ = k => elements[k], L={fail:'generic'};
let shown='', previewUrl='', previewRequest=0, calls=0;
function q(){return '?kind=0';}
function srv(){return false;}
function assert(ok, msg){if(!ok)throw Error(msg);}
let respond = async () => ({ok:false,text:async()=> 'QR does not fit; try Standard or a shorter code'});
const fetch = () => {calls++; return respond();};
const URL = {createObjectURL(){return 'blob:new';},revokeObjectURL(){}};
'''
    script += js
    script += r'''
(async()=>{
 await pic({kind:0,preset:3});
 assert(calls===1,'preview must read HTTP error body, not discard it as an image failure');
 assert($('lp-s').textContent.includes('Standard'),'translated no-fit reason must be visible');
 assert(!$('lp').src,'old image must not survive a refusal');
 respond=async()=>({ok:true,blob:async()=>({})});
 await pic({kind:0,preset:0});
 assert($('lp').src==='blob:new','successful preview must recover');
 assert($('lp-s').textContent==='','previous refusal must clear');
 // The old request completing last must not replace the current preview.
 let release;
 respond=()=>new Promise(r=>{release=r;});
 const old=pic({kind:0,preset:1});
 respond=async()=>({ok:true,blob:async()=>({})});
 await pic({kind:0,preset:2});
 release({ok:false,text:async()=> 'stale refusal'});
 await old;
 assert($('lp-s').textContent==='','stale error must be ignored');
 respond=async()=>({ok:false,status:503,text:async()=> 'temporary'});
 await pic({kind:0,preset:3});
 respond=async()=>({ok:true,blob:async()=>({})});
 await pic({kind:0,preset:3});
 assert($('lp').src==='blob:new'&&$('lp-s').textContent==='', 'transient HTTP errors must retry');
 respond=()=>new Promise(r=>{release=r;});
 const firstA=pic({kind:0,preset:0});
 respond=async()=>({ok:true,blob:async()=>({})});
 await pic({kind:0,preset:1});
 await pic({kind:0,preset:0});
 release({ok:false,status:409,text:async()=> 'old A refusal'});
 await firstA;
 assert($('lp-s').textContent==='','A-B-A must ignore the original A response');
})().catch(e=>{console.error(e);process.exitCode=1;});
'''
    subprocess.run(['node', '-e', script], check=True)


if __name__ == '__main__':
    test_consumers()
    test_browser()
    print('Scale and web render-error consumers passed')
