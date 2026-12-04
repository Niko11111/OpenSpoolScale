"""Run the page's real JS and C++ print boundaries without a printer."""
from pathlib import Path
import json
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PAGE = (ROOT / 'src/web/pages/page_label.cpp').read_text()
SCREEN = (ROOT / 'src/ui/printer_screen.cpp').read_text()


def literals(text):
    text = re.sub(r'^\s*//[^\n]*', '', text, flags=re.M)
    return ''.join(json.loads(s) for s in re.findall(r'"(?:\\.|[^"\\])*"', text))


def function(text, name):
    start = text.index(name + '(')
    start = text.rfind('\n', 0, start) + 1
    return text[start:text.index('\n}', start) + 2]


def browser_script():
    shared = (ROOT / 'src/web/web_static.cpp').read_text()
    shared = literals(shared[shared.index('static const char APP_JS'):shared.index('// A yes/no question')])
    js = literals(PAGE[PAGE.index('static void scriptFunctions'):PAGE.index('static String body()')])
    js = js[js.index(';let S='):js.index('</script>')]
    return r'''
const elements = {};
function element(id) {
  return elements[id] ||= {textContent:'',value:'',dataset:{},style:{},disabled:false,
    classList:{toggle(){},add(){}},parentNode:{style:{}},handlers:{},
    querySelectorAll(){return [];},removeAttribute(){},appendChild(){},
    addEventListener(event, fn){this.handlers[event]=fn;}};
}
const kinds=[element('kind0'),element('kind1')];
kinds.forEach((b,k)=>b.dataset.k=String(k));
const document={hidden:true,activeElement:null,handlers:{},getElementById:element,
  createElement(){return {};},
  querySelectorAll(s){return s==='#lkind .btab'?kinds:[];},
  addEventListener(event,fn){this.handlers[event]=fn;}};
const localStorage={getItem(){return '0';},setItem(){}};
const L={fail:'preview failed',queued:'Queued'}, QRB=0, PB=0, DB=0, PPM=8;
function tiles(){} function capRow(){}
let nextTimer=0;
const timers=new Map(), requests=[];
function setTimeout(fn,ms){timers.set(++nextTimer,{fn,ms});return nextTimer;}
function clearTimeout(id){timers.delete(id);}
function fetch(url,options={}) {
  return new Promise((resolve,reject)=>requests.push({url,options,resolve,reject}));
}
function assert(ok,why){if(!ok)throw Error(why);}
async function flush(){for(let i=0;i<20;i++)await Promise.resolve();}
function state(lastPrint='old error',kind=0){return {kind,lastPrint,
  lastReason:lastPrint==='old error'?'old reason':'',
  spool:{id:4,text:'Spool',on:true},dates:true,fm:'absent',source:0,presets:[],
  preset:0,fields:0,options:0,text:'',dpi:300,modelId:13,mediaKey:'38x30',
  configured:true,canPrint:true,media:'38 x 30 mm',model:'M511'};}
async function answer(req,data){req.resolve({ok:true,json:async()=>data});await flush();}
async function reply(req,ok,text){req.resolve({ok,text:async()=>text});await flush();}
function gets(){return requests.filter(r=>r.options.method!=='POST');}
function posts(){return requests.filter(r=>r.options.method==='POST');}
function poll(){const item=[...timers].find(([,v])=>v.fn===load);
  assert(item,'poll must remain scheduled');timers.delete(item[0]);item[1].fn();}
''' + shared + js + r'''
const realPic=pic;
pic=()=>{};
async function initial(){document.hidden=false;load();await answer(gets().at(-1),state());}
'''


class BrowserStatusTests(unittest.TestCase):
    def run_js(self, scenario):
        script = browser_script() + '\n(async()=>{' + scenario + r'''
})().catch(e=>{console.error(e);process.exitCode=1;});
'''
        result = subprocess.run(['node', '-e', script], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_failed_get_keeps_polling_and_recovers(self):
        self.run_js(r'''
await initial();poll();gets().at(-1).reject(Error('offline'));await flush();
poll();await answer(gets().at(-1),state('Printed'));
assert($('ll').textContent.startsWith('Printed'),'recovery must replace stale error');
assert([...timers.values()].some(t=>t.fn===load&&t.ms===5000),'normal cadence');
''')

    def test_single_flight_and_kind_aba(self):
        self.run_js(r'''
await initial();poll();const old=gets().at(-1),count=gets().length;
kinds[1].handlers.click();kinds[0].handlers.click();load();
assert(gets().length===count,'state GETs must not overlap');
await answer(old,state('stale A'));
assert(!$('ll').textContent.includes('stale A'),'A-B-A must discard original A');
assert(gets().length===count+1,'coalesced refresh must run after old GET');
await answer(gets().at(-1),state('fresh A'));
assert($('ll').textContent.startsWith('fresh A'),'fresh response must paint');
''')

    def test_pending_survives_post_races_and_slow_print(self):
        self.run_js(r'''
await initial();poll();const old=gets().at(-1);
$('lpb').handlers.click();const post=posts().at(-1);
await reply(post,true,'Queued');
assert($('ll').textContent==='Queued','acceptance must clear old verdict and reason');
assert($('llr').style.display!=='none','pending must be visible');
await answer(old,state('stale before POST'));
assert($('ll').textContent==='Queued','pre-acceptance GET must not overwrite pending');
await answer(gets().at(-1),state('Queued'));
poll();gets().at(-1).reject(Error('temporary disconnect'));await flush();
assert($('ll').textContent==='Queued','failed poll must preserve pending');
for(let i=0;i<5;i++){poll();await answer(gets().at(-1),state('Queued'));}
assert($('ll').textContent.startsWith('Queued'),'no guessed print timeout');
poll();await answer(gets().at(-1),state('Printed'));
assert($('ll').textContent.startsWith('Printed'),'fresh verdict must replace pending');
assert(posts().length===1,'polling must never replay a print');
''')

    def test_get_completing_during_post_is_ignored(self):
        self.run_js(r'''
await initial();poll();const old=gets().at(-1);
$('lpb').handlers.click();const count=gets().length;
await answer(old,state('stale during POST'));load();
assert(!$('ll').textContent.includes('stale during POST'),'POST must invalidate older GET');
assert(gets().length===count,'no state fetch while POST acceptance is unknown');
await reply(posts().at(-1),true,'Queued');
assert($('ll').textContent==='Queued','pending after acceptance');
await answer(gets().at(-1),state('Printed'));
assert($('ll').textContent.startsWith('Printed'),'immediate completion is not lost');
''')

    def test_rejected_post_preserves_verdict_and_does_not_retry(self):
        self.run_js(r'''
await initial();$('lpb').handlers.click();
await reply(posts().at(-1),false,'Printer unavailable');
assert($('ll').textContent==='old error (old reason)','rejection must not erase last result');
assert($('lpb-s').textContent==='Printer unavailable','show rejection');
await answer(gets().at(-1),state());poll();await answer(gets().at(-1),state());
assert(posts().length===1,'rejected print must not be retried');
''')

    def test_kind_change_during_post_and_hidden_tab(self):
        self.run_js(r'''
await initial();$('lpb').handlers.click();kinds[1].handlers.click();
await reply(posts().at(-1),true,'Queued');
assert(gets().at(-1).url.endsWith('kind=1'),'refresh must use current kind');
await answer(gets().at(-1),state('Queued',1));
document.hidden=true;poll();const count=gets().length;
assert(![...timers.values()].some(t=>t.fn===load),'hidden tab must stop polling');
document.hidden=false;document.handlers.visibilitychange();
assert(gets().length===count+1,'visible tab must resume');
const busy=state('Queued',1);busy.dates=false;await answer(gets().at(-1),busy);
assert([...timers.values()].some(t=>t.fn===load&&t.ms===1500),'loading cadence');
''')


    def test_preview_refusal_stale_response_and_failure(self):
        self.run_js(r'''
await initial();
shown='first';preview('first');const first=requests.at(-1);
shown='second';preview('second');const second=requests.at(-1);
await reply(first,false,'stale refusal');
assert($('lp-s').textContent!=='stale refusal','stale preview must not overwrite');
second.resolve({ok:false,status:409,text:async()=> 'QR does not fit'});await flush();
assert($('lp-s').textContent==='QR does not fit','show exact server refusal');
assert(shown==='second','stable refusal must not repeatedly render');
shown='third';preview('third');requests.at(-1).reject(Error('offline'));await flush();
assert(shown===''&&$('lp-s').textContent===L.fail,'network failure permits retry');
''')


class ServerStatusTests(unittest.TestCase):
    def test_accepted_queue_clears_result_and_every_completion_replaces_it(self):
        route = PAGE[PAGE.index('srv.on("/api/label/print"'):]
        route = route[route.index('[&srv]() {') + len('[&srv]() {'):route.index('\n  });')]
        result_state = SCREEN[SCREEN.index('static int s_last_label'):SCREEN.index('// Where the back button')]
        source = r'''
#include <cassert>
#include <string>
enum LabelKind { LABEL_KIND_SPOOL, LABEL_KIND_FILAMENT };
enum LabelPrintResult { LP_OK, LP_NO_PRINTER, LP_BLE_OFF, LP_SERVER_LABEL };
enum { STR_PRN_ERR_NO_SPOOL=10, STR_PRN_ERR_NO_PRINTER, STR_PRN_ERR_BLE_OFF,
       STR_PRN_ERR_STUCK, STR_W_P_QUEUED, STR_W_NAV_LABEL, STR_PRN_TITLE, INFO_WARN, GATE_CONFIG };
struct LabelPrinterConfig {};
struct LabelRaster { bool qr_left_off = false; };
constexpr int LABEL_QR_NOTE_LEN = 128;
struct SpoolLabelData { int id=4; };
struct WebServer { int status=0; std::string body;
  void send(int code,const char*,const char* text){status=code;body=text;} };
bool allowed=true,have=true,configured=true,enabled=true,stuck=false;
bool omitted=false, note_shown=false;
bool print_last_label_pending=false,print_last_filament_label_pending=false;
LabelKind kind=LABEL_KIND_SPOOL;
LabelPrintResult outcome=LP_OK;
SpoolLabelData s_own_layout_spool;
const char* T(int id){return id==STR_W_P_QUEUED?"Queued":"error";}
bool webRequire(WebServer&,int,const char*){return allowed;}
bool labelSpoolLast(SpoolLabelData*){return have;}
LabelPrinterConfig labelPrinterLoadConfig(){return {};}
bool labelPrinterConfigured(const LabelPrinterConfig&){return configured;}
bool bleEnabled(){return enabled;}
bool bleStackStuck(){return stuck;}
LabelKind kindOf(WebServer&){return kind;}
template<class... Args> void logSDf(const char*,Args...){}
void printerOffsetFlush(){}
void showInfoPopup(int,int,int){}
bool labelServerInUse(){return false;}
void printCardShow(){}
void printCardTick(){}
LabelPrintResult spoolRaster(const LabelPrinterConfig&,SpoolLabelData&,bool,LabelKind,LabelRaster* r){r->qr_left_off=omitted;return LP_OK;}
LabelPrintResult labelPrinterPrint(const LabelPrinterConfig&,LabelRaster&,void(*)()){return outcome;}
void labelRasterFree(LabelRaster*){}
int labelPrintResultString(LabelPrintResult result){return 100+result;}
const char* labelServerLastReason(){return "server error";}
void noQrNote(const LabelPrinterConfig&,const SpoolLabelData&,LabelKind,char* note,size_t){note[0]='Q';note[1]=0;}
void printCardResult(LabelPrintResult,const char* = "",bool = false,const char* note = ""){note_shown=note && note[0];}
'''
        source += result_state
        source += '\nvoid request(WebServer& srv){' + route + '\n}\n'
        source += function(SCREEN, 'printSpoolLabel')
        source += function(SCREEN, 'printerPrintLastLabel')
        source += r'''
int main(){
  WebServer web;
  for(LabelKind k : {LABEL_KIND_SPOOL,LABEL_KIND_FILAMENT}){
    kind=k;s_last_label=100+LP_SERVER_LABEL;
    request(web);
    assert(web.status==200);
    assert(printerLastLabelResult()==STR_W_P_QUEUED);
    assert(k==LABEL_KIND_SPOOL?print_last_label_pending:print_last_filament_label_pending);
    printerPrintLastLabel(k);
    assert(printerLastLabelResult()==100+LP_OK);
    assert(!note_shown);
    omitted=true;request(web);printerPrintLastLabel(k);
    assert(printerLastLabelResult()==100+LP_OK && note_shown);
    omitted=false;
    request(web);outcome=LP_SERVER_LABEL;printerPrintLastLabel(k);
    assert(printerLastLabelResult()==100+LP_SERVER_LABEL);outcome=LP_OK;
  }
  for(bool* guard : {&allowed,&have,&configured,&enabled,&stuck}){
    s_last_label=100;*guard=guard==&stuck;
    request(web);
    assert(printerLastLabelResult()==100);
    *guard=guard!=&stuck;
  }
  request(web);have=false;printerPrintLastLabel(LABEL_KIND_SPOOL);
  assert(printerLastLabelResult()==STR_PRN_ERR_NO_SPOOL);
}
'''
        with tempfile.TemporaryDirectory(prefix='label-status-') as tmp:
            cpp = Path(tmp) / 'test.cpp'
            cpp.write_text(source)
            binary = Path(tmp) / 'test'
            subprocess.run(['c++', '-std=c++17', str(cpp), '-o', str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == '__main__':
    unittest.main()
