// Writing NFC tags from the browser. GATE_MAINT rather than GATE_CONFIG: a
// mistake here is written to a physical tag and cannot be taken back from the
// device.
//
// The two swatches show what is on the tag and what would replace it, both
// produced by the same formatter so they compare character for character.
#include "web/web_pages.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <esp_heap_caps.h>

#include "app/app_state.h"
#include "hardware/nfc.h"
#include "hardware/sd_logger.h"
#include "services/backend.h"
#include "services/backend_api.h"
#include "services/backend_job.h"
#include "services/prefs_store.h"
#include "services/tag_field.h"
#include "services/tag_link.h"
#include "services/tag_tiger.h"
#include "services/tag_write.h"
#include "services/user_options.h"
#include "web/web_access.h"
#include "web/web_bambu_catalog.h"
#include "web/web_jobs.h"
#include "web/web_shell.h"
#include "web/web_tag_cfs.h"
#include "web/web_tag_link.h"
#include "web/pages/page_tags_opts.h"
#include "ui/second_tag_popup.h"
#include "ui/tag_write_popup.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

// Defined locally in every .cpp that needs it, as everywhere else in this
// project: ArduinoJson's allocator interface is a template detail and there
// is no shared header for it.
namespace {
struct SpiRamAllocator : ArduinoJson::Allocator {
  void* allocate(size_t size) override {
    void* ptr = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    if (!ptr) ptr = malloc(size);
    return ptr;
  }
  void deallocate(void* pointer) override { heap_caps_free(pointer); }
  void* reallocate(void* ptr, size_t new_size) override {
    void* p = heap_caps_realloc(ptr, new_size, MALLOC_CAP_SPIRAM);
    if (!p) p = realloc(ptr, new_size);
    return p;
  }
};
}

static const char* label() { return T(STR_W_NAV_TAGS); }


static String body() {
  String h;
  h.reserve(10000);

  h += F("<div class='grid'>"
         "<div class='card wide'>"
         "<div style='display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;margin-bottom:14px'>"
         "<h2 style='margin:0'>");
  h += T(STR_W_C_ONSCALE);
  h += F("</h2>"
         "<div id='tg-uid' class='hint' style='margin:0'></div>"
         "</div>"
         "<div style='display:flex;flex-wrap:wrap;gap:12px'>"
         "<div class='card' style='background:var(--surface-2);padding:14px;flex:1 1 280px;min-width:0' id='tg-cur'></div>"
         "<div class='card' style='background:var(--surface-2);padding:14px;flex:1 1 280px;min-width:0' id='tg-matched'></div>"
         "</div>"
         "</div>"
         "<div class='card wide'><h2>");
  h += T(STR_W_C_WRITETAG);
  h += F("</h2>"
         "<div style='margin-bottom:14px'>"
         "<div class='card' style='background:var(--surface-2);padding:14px' id='tg-new'></div>"
         "</div>"
         "<div class='field' style='margin-top:14px'><label>");
  h += T(STR_W_TAG_SPOOL);
  h += F("</label><div class='inrow'>"
         "<input id='tg-id' type='number' min='1' oninput='loadPreview()'>"
         "<select id='tg-pick' onchange='pickSpool()' style='min-width:210px'></select>");
  // Starts from the scale's own format (tag options on the settings page),
  // the one it would write after a link. A change here is for this write
  // only: that setting sits behind the settings gate, this page behind
  // maintenance.
  h += F("<select id='tg-fmt' style='flex:0 0 auto'>");
  tagFormatOptions(h, g_tagwrite_fmt);
  h += F("</select></div>");
  // The way to the lasting setting, in the names the settings page shows.
  h += F("<p class='hint' style='margin:6px 0 0'>");
  h += T(STR_W_TAG_FMT_ONCE);
  h += F(" <a href='/config#scale'>");
  h += htmlEsc(T(STR_W_NAV_SETTINGS)); h += F(" &gt; ");
  h += htmlEsc(T(STR_TILE_SCALE));     h += F(" &gt; ");
  h += htmlEsc(T(STR_TW_OPT_ASK));     h += F(" &gt; ");
  h += htmlEsc(T(STR_TW_OPT_FMT));
  h += F("</a>.</p></div>"
         "<label class='check' style='margin-top:14px'><span class='switch'>"
         "<input id='tg-link' type='checkbox' checked><i></i></span>");
  h += T(STR_W_TAG_LINK);
  h += F("</label>"
         "<div class='inrow' style='margin-top:16px'>"
         "<button id='tg-btn' onclick='writeTag()' data-ic='wr' disabled></button>"
         "<button id='tg-erase' class='danger' onclick='eraseTag()' data-ic='rm' disabled>");
  h += T(STR_W_TAG_ERASE);
  // Binds the tag without writing it: the one way in the browser for a tag
  // that can only be read, and for an NTAG whose contents should stay.
  h += F("</button><button id='tg-lnk' class='quiet' data-ic='ln' disabled>");
  h += T(STR_W_TAG_LINKONLY);
  // Takes the tag off whichever spool holds it (web_tag_link.cpp).
  h += F("</button><button id='tg-unl' class='quiet' data-ic='unl' disabled>");
  h += T(STR_W_TAG_UNLINK);
  h += F("</button></div>"
         // What a write or a link is doing, and then how it ended: a panel of
         // its own with a spinner or a mark, where a small green line beside
         // the buttons used to be easy to miss (Nikolai, 25.09.2026).
         "<div id='tg-st'></div>"
         // The second tag: the scale's own flow, shown and driven from here.
         "<div id='tg-t2'></div>"
         // Right under the buttons rather than above the fields: it is about
         // whether the write can happen at all, so it belongs where the write
         // is started.
         "<div id='tg-note' class='msg' style='color:var(--warn);margin-top:10px'></div>"
         "<p class='note'>");
  h += T(STR_W_TAG_NOTE);
  h += F("</p><p class='note' style='margin-top:8px'>");
  h += T(STR_W_TAG_SIZES);
  h += F("</p><p class='hint' style='margin-top:8px'>");
  h += T(STR_W_TAG_COMPARE);
  h += F("</p></div>");

  bambuCatalogCard(h);
  h += F("</div>"
         "<div id='tg-modal' style='display:none;position:fixed;inset:0;background:rgba(0,0,0,.75);z-index:9999;align-items:center;justify-content:center;padding:16px'>"
         "<div class='card' style='max-width:560px;width:100%;margin:auto;box-shadow:0 10px 30px rgba(0,0,0,.6);background:var(--surface);padding:18px'>"
         "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:12px'>"
         "<h3 style='margin:0;font-size:14px;color:var(--ink)'>");
  h += T(STR_W_TAG_RAW_TITLE);
  h += F("</h3></div>"
         "<pre id='tg-raw-text' style='background:var(--surface-2);border:1px solid var(--line);border-radius:6px;padding:12px;font-family:var(--mono);font-size:11.5px;color:var(--ink-2);max-height:300px;overflow-y:auto;white-space:pre-wrap;word-break:break-all;margin:0'></pre>"
         "<div style='display:flex;justify-content:flex-end;gap:10px;margin-top:14px'>"
         "<button type='button' id='tg-copy-btn' data-ic='cp'>");
  h += T(STR_W_COPY);
  h += F("</button><button type='button' class='quiet' id='tg-raw-close' data-ic='x'>");
  h += T(STR_BT_CLOSE);
  h += F("</button></div></div></div>");

  // Its own script. When the pages were split the shared block stayed behind
  // on the drying page, so every function this page calls was missing and the
  // whole page did nothing at all.
  h += F("<style>"
         ".tghead{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}"
         ".tgbadge{font-size:9.5px;font-weight:600;letter-spacing:.06em;text-transform:uppercase;padding:2px 6px;border-radius:4px;background:var(--surface-2);border:1px solid var(--line);color:var(--ink-soft)}"
         "#tg-cur h3,#tg-matched h3,#tg-new h3{font-size:10.5px;font-weight:650;"
         "letter-spacing:.1em;text-transform:uppercase;color:var(--ink-soft);margin:0}"
         ".tgline{display:flex;align-items:center;gap:9px;margin-bottom:8px}"
         // The edge from the palette: a white hairline vanished on the light
         // ones, and with it a chip that has no colour of its own.
         ".chip{width:26px;height:26px;border-radius:7px;border:1px solid var(--line);flex:none}"
         ".tgname{font-size:13.5px;color:var(--ink);line-height:1.3}"
         ".tglink{color:var(--accent)}"
         "#tg-cur table td,#tg-matched table td,#tg-new table td{font-size:11.5px;"
         "font-family:var(--mono);color:var(--ink-3);padding:3px 8px 3px 0;border:0;"
         "overflow-wrap:anywhere}"
         "#tg-matched table{width:auto}"
         "tr.diff td{color:var(--warn)}"
         ".stt{display:flex;align-items:center;gap:12px;margin-top:16px;padding:12px 14px;border-radius:10px;"
         "border:1px solid var(--line);background:var(--surface-2);font-size:13.5px;color:var(--ink)}"
         ".stt .ico{width:22px;height:22px;flex:none;display:grid;place-items:center;border-radius:50%;font-size:13px;font-weight:700}"
         ".stt.busy .ico{border:3px solid var(--line);border-top-color:var(--accent);animation:tgsp 1s linear infinite}"
         ".stt.ok{border-color:var(--accent);background:var(--accent-dim)}"
         ".stt.ok .ico{background:var(--accent);color:var(--ground)}"
         ".stt.bad{border-color:var(--bad)}"
         ".stt.bad .ico{background:var(--bad);color:var(--ground)}"
         ".stt .sub{display:block;color:var(--ink-soft);font-size:12px;margin-top:2px}"
         ".tgbar{position:relative;height:4px;border-radius:2px;background:var(--line);overflow:hidden;margin-top:8px}"
         ".tgbar i{position:absolute;top:0;bottom:0;left:0;width:35%;background:var(--accent);border-radius:2px;animation:tgind 1.3s ease-in-out infinite}"
         ".tgbar.drain i{animation:none;transition:width 1s linear}"
         "button.busy{display:inline-flex;align-items:center;gap:8px}"
         "button.busy::before{content:'';width:13px;height:13px;border-radius:50%;border:2px solid currentColor;"
         "border-top-color:transparent;animation:tgsp .9s linear infinite}"
         ".t2{margin-top:16px;padding:16px;border-radius:12px;border:1px solid var(--line);background:var(--surface-2)}"
         ".t2.warn{border-color:var(--warn)}"
         ".t2 h3{font-size:14.5px;color:var(--ink);margin:0 0 6px;text-transform:none;letter-spacing:0}"
         ".t2 p{color:var(--ink-soft);font-size:13px;margin:0 0 12px}"
         ".t2cnt{font-family:var(--mono);font-size:12px;color:var(--warn)}"
         "@keyframes tgsp{to{transform:rotate(360deg)}}"
         "@keyframes tgind{0%{left:-35%}100%{left:100%}}</style>");

  h += tagLinkScript();
  h += tagCfsScript();
  h += F("<script>const M={cur:");
  h += jsStr(T(STR_W_TAG_ONTAG));
  h += F(",will:");    h += jsStr(T(STR_W_TAG_WILLBE));
  h += F(",notag:");   h += jsStr(T(STR_W_TAG_NOTAG));
  h += F(",onread:");  h += jsStr(T(STR_W_TAG_ONREADER));
  h += F(",pick:");    h += jsStr(T(STR_W_TAG_PICK));
  h += F(",pickf:");   h += jsStr(T(STR_W_TAG_PICKFIRST));
  h += F(",blank:");   h += jsStr(T(STR_W_TAG_BLANK));
  h += F(",unk:");     h += jsStr(T(STR_W_TAG_UNKNOWN));
  h += F(",write:");   h += jsStr(T(STR_W_TAG_WRITE));
  h += F(",over:");    h += jsStr(T(STR_W_TAG_OVERWRITE));
  h += F(",match:");   h += jsStr(T(STR_W_TAG_MATCHES));
  h += F(",eraseq:");  h += jsStr(T(STR_W_TAG_ERASE_ASK));
  // The device's question before a maker's TigerTag loses its signature.
  h += F(",maker:");   h += jsStr(T(STR_TT_MAKER_HINT));
  h += F(",erase:");   h += jsStr(T(STR_W_TAG_ERASE));
  h += F(",lnk:");     h += jsStr(T(STR_REMOTE_LINK_CONFIRM));
  h += F(",relink:");  h += jsStr(T(STR_W_TAG_RELINK));
  h += F(",queued:");  h += jsStr(T(STR_W_TAG_QUEUED));
  h += F(",nolist:");  h += jsStr(T(STR_W_TAG_NOLIST));
  h += F(",sku:");     h += jsStr(T(STR_W_TAG_SKU));
  h += F(",nozzle:");  h += jsStr(T(STR_W_TAG_NOZZLE));
  h += F(",bed:");     h += jsStr(T(STR_W_TAG_BED));
  h += F(",weight:");  h += jsStr(T(STR_W_TAG_WEIGHT));
  h += F(",dia:");     h += jsStr(T(STR_W_TAG_DIA));
  h += F(",len:");     h += jsStr(T(STR_W_TAG_LENGTH));
  h += F(",dry:");     h += jsStr(T(STR_W_TAG_DRY));
  h += F(",code:");    h += jsStr(T(STR_W_TAG_CODE));
  h += F(",col2:");    h += jsStr(T(STR_W_TAG_COLOR2));
  h += F(",col3:");    h += jsStr(T(STR_W_TAG_COLOR3));
  h += F(",msg:");     h += jsStr(T(STR_TV_MESSAGE));
  h += F(",cname:");   h += jsStr(T(STR_LBL_L_COLOR));
  h += F(",toosmall:"); h += jsStr(T(STR_W_TAG_TOOSMALL));
  h += F(",norec:");   h += jsStr(T(STR_W_TAG_NOREC));
  h += F(",ro:");      h += jsStr(T(STR_TW_ERR_NOT_NTAG));
  h += F(",tray:");    h += jsStr(T(STR_W_TAG_TRAY));
  h += F(",ser:");     h += jsStr(T(STR_TV_SERIAL));
  h += F(",crcode:");  h += jsStr(T(STR_W_TAG_CODE_CR));
  h += F(",catn:");    h += jsStr(T(STR_W_TAG_CATALOG_NOTE));
  h += F(",prod:");    h += jsStr(T(STR_LBL_PRODUCTION_DATE));
  h += F(",onscale:"); h += jsStr(T(STR_W_TAG_ONSCALE));
  h += F(",nospool:"); h += jsStr(T(STR_W_TAG_NOSPOOL));
  h += F(",remain:");  h += jsStr(T(STR_AMSD_REMAINING));
  h += F(",total:");   h += jsStr(T(STR_LBL_TOTAL_CAP));
  h += F(",tare:");    h += jsStr(T(STR_LBL_SPOOL_WEIGHT_EMPTY));
  h += F(",loc:");     h += jsStr(T(STR_BTN_LOCATION));
  h += F(",art:");     h += jsStr(T(STR_LBL_ARTICLE_NO_SHORT));
  h += F(",used:");    h += jsStr(T(STR_LBL_LAST_USED));
  h += F(",dried:");   h += jsStr(T(STR_LBL_LAST_DRIED));
  h += F(",rolink:");  h += jsStr(T(STR_W_TAG_RO_LINK));
  h += F(",lask:");    h += jsStr(T(STR_W_TL_ASK_REPLACE));
  h += F(",ladd:");    h += jsStr(T(STR_W_TL_ASK_ADD));
  h += F(",lbusy:");   h += jsStr(T(STR_W_TL_REFUSED));
  h += F(",twref:");   h += jsStr(T(STR_W_TW_REFUSED));
  h += F(",badge:");   h += jsStr(T(STR_W_TAG_BADGE_TAG));
  h += F(",prev:");    h += jsStr(T(STR_W_TAG_PREVIEW));
  h += F(",notlinked:"); h += jsStr(T(STR_W_TAG_NOTLINKED));
  h += F(",sid:");     h += jsStr(T(STR_W_TAG_SPOOLID));
  h += F(",proto:");   h += jsStr(T(STR_W_TAG_PROTO));
  h += F(",raw:");     h += jsStr(T(STR_W_TAG_RAW));
  h += F(",copied:");  h += jsStr(T(STR_W_COPIED));
  h += F(",spool:");   h += jsStr(T(STR_W_TAG_SPOOL));
  h += F(",busybtn:"); h += jsStr(T(STR_W_TW_BUSY_BTN));
  h += F(",keep:");    h += jsStr(T(STR_W_TW_KEEP));
  h += F(",retry:");   h += jsStr(T(STR_W_TW_RETRY));
  h += F(",t2offer:"); h += jsStr(T(STR_W_T2_OFFER));
  h += F(",t2hint:");  h += jsStr(T(STR_W_T2_OFFER_HINT));
  h += F(",t2start:"); h += jsStr(T(STR_W_T2_START));
  h += F(",t2done:");  h += jsStr(T(STR_W_T2_DONE_BTN));
  h += F(",t2wait:");  h += jsStr(T(STR_W_T2_WAIT));
  h += F(",t2whint:"); h += jsStr(T(STR_W_T2_WAIT_HINT));
  h += F(",t2left:");  h += jsStr(T(STR_W_T2_LEFT));
  h += F(",t2link:");  h += jsStr(T(STR_W_T2_LINKING));
  h += F(",t2ok:");    h += jsStr(T(STR_W_T2_OK));
  h += F(",t2okh:");   h += jsStr(T(STR_W_T2_OK_HINT));
  h += F(",t2fail:");  h += jsStr(T(STR_W_T2_FAIL));
  h += F(",t2exp:");   h += jsStr(T(STR_W_T2_EXPIRED));
  h += F(",askw:");    h += jsStr(T(STR_W_ASK_WRITE));
  h += F(",askot:");   h += jsStr(T(STR_W_ASK_OVER_TITLE));
  h += F(",asko:");    h += jsStr(T(STR_W_ASK_OVER));
  h += F(",yeso:");    h += jsStr(T(STR_W_ASK_YES_OVER));
  h += F(",yesw:");    h += jsStr(T(STR_W_ASK_YES_WRITE));
  h += F(",cancel:");  h += jsStr(T(STR_CANCEL));
  h += F("};"
         "let tgMaker=false,tgCur='',tgRaw='',tgNew='',tgLinked='',tgUid='',tgBackend='',tgCurI=null,tgNewI=null,tgMatched=null,"
         "tgBytes=0,tgNeed=0,tgKindCode=0,tgAdds=false,tgState='idle',"
         // The question about a Bambu tag that does not match the spool, asked
         // once per answer the scale gives.
         "tgMisAsked='',"
         // The second tag: which spool this page wrote, when, and whether the
         // offer was turned down.
         "tgWroteId=0,tgWroteAt=0,tgT2Off=false,tgT2Tick=0;"
         "function showRawModal(){"
         "const m=document.getElementById('tg-modal');"
         "const t=document.getElementById('tg-raw-text');"
         "if(!m||!t)return;let txt=tgRaw||'';"
         "try{txt=JSON.stringify(JSON.parse(txt),null,2);}catch(e){}"
         "t.textContent=txt;m.style.display='flex';}"
         "function closeRawModal(){"
         "const m=document.getElementById('tg-modal');if(m)m.style.display='none';}"
         "function copyRawData(){"
         "const t=document.getElementById('tg-raw-text');if(!t)return;"
         "navigator.clipboard.writeText(t.textContent).then(()=>{"
         "const b=document.getElementById('tg-copy-btn');"
         "if(b){const o=b.textContent;b.textContent=M.copied;setTimeout(()=>{b.textContent=o;},2000);}"
         "}).catch(()=>{});}"
         // The quote as well: esc() also fills an href.
         "function esc(t){return String(t).replace(/[<>&\"]/g,c=>"
         "({'<':'&lt;','>':'&gt;','&':'&amp;','\"':'&quot;'}[c]));}"
         // A row is only drawn when the side it belongs to has the field, and
         // it is highlighted when the two sides disagree - that difference is
         // the whole reason both are shown.
         "function row(k,a,b){if(a===undefined&&b===undefined)return '';"
         "const d=(a!==undefined&&b!==undefined&&a!==b)?' class=\"diff\"':'';"
         "return '<tr'+d+'><td>'+k+'</td><td>'+esc(a===undefined?'-':a)+'</td></tr>';}"
         // The spool card has one side only, and an empty field is no row -
         // "-" included, which is how the device says "never" for a date.
         // Drying as a Bambu tag gives it: temperature and hours.
         "function dryT(x){return x.dry_c?x.dry_c+' C, '+x.dry_h+' h':undefined;}"
         "function one(k,v){return(v===undefined||v===null||v===''||v==='-')?'':row(k,v);}"
         "function cardHead(t,b){return '<div class=\"tghead\"><h3>'+t+'</h3><span class=\"tgbadge\">'+b+'</span></div>';}"
         "function head(c,n,x){return '<div class=\"tgline\"><div class=\"chip\" style=\"background:'"
         "+(c||'var(--surface-2)')+'\"></div><div><div class=\"tgname\">'+n+'</div>'"
         "+'<div class=\"hint\">'+x+'</div></div></div>';}"
         "function renderCurTag(el){if(!el)return;"
         "const h=cardHead(M.cur,M.badge);"
         "if(!tgUid){el.innerHTML=h+'<div class=\"hint\">'+M.notag+'</div>';return;}"
         // A class, not an onclick: the listener is bound once, below.
         "const rawBtn='<div style=\"margin-top:12px\"><button type=\"button\" class=\"quiet tgraw\" style=\"font-size:11px;padding:3px 8px\">'+M.raw+'</button></div>';"
         "const i=tgCurI;"
         "if(!i||!i.fmt||i.fmt==='blank'){"
         "el.innerHTML=h+'<div class=\"hint\">'+M.blank+'</div>'+rawBtn;return;}"
         "if(i.fmt==='unknown'){"
         "el.innerHTML=h+'<div class=\"hint\">'+M.unk+'</div>'+rawBtn;return;}"
         "if(i.fmt==='unsupported'){"
         "el.innerHTML=h+'<div class=\"hint\">'+M.norec+'</div>'+rawBtn;return;}"
         "const o=tgNewI||{};"
         "let rows='';"
         "if(i.spool_id||o.spool_id)rows+=row(M.sid,i.spool_id?'#'+i.spool_id:undefined,o.spool_id?'#'+o.spool_id:undefined);"
         "if(i.proto||o.proto){"
         "const pA=i.proto?(i.proto+(i.version?' v'+i.version:'')):undefined;"
         "const pB=o.proto?(o.proto+(o.version?' v'+o.version:'')):undefined;"
         "rows+=row(M.proto,pA,pB);}"
         "rows+=row(M.cname,i.cname,o.cname);"
         "rows+=row(M.art,i.article,o.article);"
         "rows+=row(M.sku,i.sku,o.sku);"
         "rows+=row(M.nozzle,i.nozzle?i.nozzle+' C':undefined,o.nozzle?o.nozzle+' C':undefined);"
         "rows+=row(M.bed,i.bed?i.bed+' C':undefined,o.bed?o.bed+' C':undefined);"
         "rows+=row(M.weight,i.weight?i.weight+' g':undefined,o.weight?o.weight+' g':undefined);"
         "rows+=row(M.dia,i.dia?i.dia+' mm':undefined,o.dia?o.dia+' mm':undefined);"
         "rows+=row(M.len,i.len?i.len+' m':undefined,o.len?o.len+' m':undefined);"
         "rows+=row(M.dry,dryT(i),dryT(o));"
         "rows+=row(i.fmt==='Creality'?M.crcode:M.code,i.code,o.code);"
         "rows+=row(M.ser,i.serial,o.serial);"
         "rows+=row(M.col2,i.color2,o.color2);"
         "rows+=row(M.col3,i.color3,o.color3);"
         "rows+=row(M.msg,i.msg,o.msg);"
         "rows+=row(M.prod,i.prod_date,o.prod_date);"
         "rows+=row(M.tray,i.tray_uuid,o.tray_uuid);"
         "const bm=[i.brand,i.material].filter(Boolean).map(esc).join(' ');"
         "el.innerHTML=h"
         "+head(i.color&&i.color2?'linear-gradient(135deg,'+i.color+','+i.color2+')':i.color,bm||M.spool,"
         "esc(i.fmt)+(i.color?' - '+esc(i.color):''))"
         "+'<table>'+rows+'</table>'+rawBtn;}"
         "function renderMatchedSpool(el){if(!el)return;"
         "const bName=tgBackend||'';"
         "const h=cardHead(M.onscale,esc(bName));"
         // The spool the scale shows, which is not necessarily the tag's: one
         // picked from the list stays after its tag is lifted.
         "const m=tgMatched;"
         "if(!m||!m.found){el.innerHTML=h+'<div class=\"hint\">'"
         "+(tgUid?M.notlinked.replace('%s',esc(bName)):M.nospool)+'</div>';return;}"
         "const id=m.url?'<a class=\"tglink\" href=\"'+esc(m.url)+'\" target=\"_blank\" rel=\"noopener\">#'"
         "+m.id+'</a>':'#'+m.id;"
         "const vm=[m.vendor,m.material].filter(Boolean).map(esc).join(' ');"
         "let fn=esc(m.name||'');"
         "if(vm&&fn.startsWith(vm))fn=fn.slice(vm.length).replace(/^[\\s\\-_:]+/,'');"
         "let sub=id;"
         "if(fn&&fn!==vm)sub+=' - '+fn;"
         "let b='';(m.binds||[]).forEach(x=>{b+=one(esc(x.k),x.v);});"
         "el.innerHTML=h"
         "+head(m.color,vm||fn||M.spool,sub)"
         "+'<table>'"
         "+one(M.remain,m.total?m.remaining+' / '+m.total+' g':undefined)"
         "+one(M.tare,m.tare?m.tare+' g':undefined)"
         "+one(M.loc,m.location)+one(M.art,m.article_nr)"
         "+one(M.used,m.last_used)+one(M.dried,m.last_dried)+b"
         "+'</table>';}"
         "function renderNewPreview(el){if(!el)return;"
         "const h=cardHead(M.will,M.prev);"
         "const i=tgNewI;"
         "if(!i||!i.fmt){el.innerHTML=h+'<div class=\"hint\">'+M.pickf+'</div>';return;}"
         "const o=tgCurI||{};"
         "let rows='';"
         "if(i.spool_id||o.spool_id)rows+=row(M.sid,i.spool_id?'#'+i.spool_id:undefined,o.spool_id?'#'+o.spool_id:undefined);"
         "if(i.proto||o.proto){"
         "const pA=i.proto?(i.proto+(i.version?' v'+i.version:'')):undefined;"
         "const pB=o.proto?(o.proto+(o.version?' v'+o.version:'')):undefined;"
         "rows+=row(M.proto,pA,pB);}"
         "rows+=row(M.cname,i.cname,o.cname);"
         "rows+=row(M.art,i.article,o.article);"
         "rows+=row(M.sku,i.sku,o.sku);"
         "rows+=row(M.nozzle,i.nozzle?i.nozzle+' C':undefined,o.nozzle?o.nozzle+' C':undefined);"
         "rows+=row(M.bed,i.bed?i.bed+' C':undefined,o.bed?o.bed+' C':undefined);"
         "rows+=row(M.weight,i.weight?i.weight+' g':undefined,o.weight?o.weight+' g':undefined);"
         "rows+=row(M.dia,i.dia?i.dia+' mm':undefined,o.dia?o.dia+' mm':undefined);"
         "rows+=row(M.len,i.len?i.len+' m':undefined,o.len?o.len+' m':undefined);"
         "rows+=row(M.dry,dryT(i),dryT(o));"
         "rows+=row(i.fmt==='Creality'?M.crcode:M.code,i.code,o.code);"
         "rows+=row(M.ser,i.serial,o.serial);"
         "rows+=row(M.col2,i.color2,o.color2);"
         "rows+=row(M.col3,i.color3,o.color3);"
         "rows+=row(M.msg,i.msg,o.msg);"
         "rows+=row(M.prod,i.prod_date,o.prod_date);"
         "rows+=row(M.tray,i.tray_uuid,o.tray_uuid);"
         "const bm=[i.brand,i.material].filter(Boolean).map(esc).join(' ');"
         "el.innerHTML=h"
         "+head(i.color,bm||M.spool,"
         "esc(i.fmt)+(i.color?' - '+esc(i.color):''))"
         "+'<table>'+rows+'</table>'"
         // A spool missing from the format's catalogue is written as a generic
         // entry, which reads like a wrong write unless the page says so.
         "+((i.fmt==='Creality'||i.fmt==='TigerTag')?'<div class=\"hint\" style=\"margin-top:10px\">'+esc(M.catn)+'</div>':'');}"
         "function tgDraw(){"
         "renderCurTag(document.getElementById('tg-cur'));"
         "renderMatchedSpool(document.getElementById('tg-matched'));"
         "renderNewPreview(document.getElementById('tg-new'));}"
         "function tgSync(){tgDraw();tlSync();cfsLink();const b=document.getElementById('tg-btn');if(!b)return;"
         // Said before the write, not after it. The capacity check inside the
         // firmware refuses the same tag, but only once the user has already
         // pressed the button and put the tag on the reader.
         "const small=tgNeed&&tgBytes&&tgNeed>tgBytes;"
         "const fs=document.getElementById('tg-fmt');"
         "const fn=fs&&fs.selectedOptions[0]?fs.selectedOptions[0].textContent:'';"
         "const n=document.getElementById('tg-note');"
         "const er=document.getElementById('tg-erase');"
         // The kind alone decides. An NTAG that reports no size is still
         // writable, and the write itself says so if it does not fit.
         // A MIFARE tag is written only as Creality CFS, and only when the
         // scale says this one can take it (services/cfs_offer).
         "const cf=tgKindCode===1&&!!tgCfs.ok,ro=tgKindCode===3||(tgKindCode===1&&!cf);"
         // Any tag can be linked, a read-only one included; it needs a spool.
         "const lk=document.getElementById('tg-lnk');"
         "if(lk)lk.disabled=!tgUid||!parseInt(document.getElementById('tg-id').value);"
         "if(n)n.textContent=ro?(tgKindCode===1&&tgCfs.off?CF.off:M.rolink):!tgNew?M.pickf:small"
         "?M.toosmall.replace('%s',fn).replace('%u',tgNeed).replace('%u',tgBytes)"
         // tgLinked is already "a different tag than the one on the reader" - the
         // comparison used to happen here and compared "047F3ABBD12A81" against
         // "04:7F:3A:BB:D1:2A:81", so the warning appeared for the very tag the
         // user was holding.
         ":(tgLinked?M.relink.replace('%s',tgLinked):(cfsOn()?CF.link:''));"
         "b.classList.toggle('busy',tgState==='pending');"
         "if(tgState==='pending'){b.disabled=true;b.textContent=M.busybtn;if(er)er.disabled=true;return;}"
         "if(ro){b.disabled=true;b.textContent=M.write;if(er)er.disabled=true;return;}"
         "if(er)er.disabled=tgKindCode===1?!tgCfs.rec:(!tgUid||tgCur=='blank');"
         "if(!tgNew){b.disabled=true;b.textContent=M.write;return;}"
         "if(small){b.disabled=true;b.textContent=M.write;return;}"
         // CFS: the preview's question names the button. Another format on a
         // MIFARE tag is never written.
         "if(tgKindCode===1){const p=cfsOn()?tgCfsPrev:null;b.disabled=!p;b.textContent=p&&p.v>0?M.over:M.write;return;}"
         "if(tgCur===tgNew){b.disabled=true;b.textContent=M.match;}"
         "else{b.disabled=false;b.textContent=tgCur&&tgCur!='blank'?M.over:M.write;}}"
         "function loadPreview(){const v=parseInt(document.getElementById('tg-id').value);"
         "const f=document.getElementById('tg-fmt').value;"
         "if(!v){document.getElementById('tg-pick').value='';tgNew='';tgNewI=null;tgCfsPrev=null;tgSync();return;}"
         "fetch('/api/tag/preview?id='+v+'&fmt='+f).then(r=>r.json()).then(d=>{"
         // An answer overtaken by the next keystroke is dropped: it would
         // stand for another spool than the one in the field.
         "if(d.id!==undefined&&d.id!==parseInt(document.getElementById('tg-id').value))return;"
         "cfsPreview(d,v);"
         "tgNew=d.ok?d.preview:'';tgLinked=d.ok?(d.linked||''):'';"
         "tgNeed=d.ok?(d.need||0):0;"
         "tgNewI=d.ok?d.info:null;tgSync();})"
         ".catch(()=>{tgNew='';tgNewI=null;tgNeed=0;tgCfsPrev=null;tgSync();});}"
         "function setOpt(p,t){p.innerHTML='';const o=document.createElement('option');"
         "o.value='';o.textContent=t;p.appendChild(o);}"
         // Back to "pick a spool" empties the number too, or the preview of
         // the spool picked before would stay standing.
         "function pickSpool(){const p=document.getElementById('tg-pick');"
         "document.getElementById('tg-id').value=p.value||'';loadPreview();}"
         // 202 means the device is still fetching; asked again until it is not.
         "function loadSpools(n){const p=document.getElementById('tg-pick');if(!p)return;"
         "if(!n)setOpt(p,M.pick);"
         "fetch('/api/spools',{cache:'no-store'}).then(r=>{"
         "if(r.status===202){if((n||0)<40)setTimeout(()=>loadSpools((n||0)+1),700);"
         "else setOpt(p,M.nolist);return null;}return r.json();}).then(d=>{"
         "if(!d)return;"
         "if(d.error){setOpt(p,d.error);return;}"
         "setOpt(p,M.pick);"
         "d.forEach(s=>{const o=document.createElement('option');o.value=s.id;"
         "o.textContent='#'+s.id+'  '+s.label;p.appendChild(o);});"
         "}).catch(()=>setOpt(p,M.nolist));}"
         "function tgPoll(){fetch('/api/tag').then(r=>r.json()).then(d=>{"
         "document.getElementById('tg-uid').textContent="
         "d.uid?(M.onread+' '+d.uid+' ('+d.kind+')'):M.notag;"
         "tgUid=d.uid||'';tgCurI=d.uid?d.info:null;tgBytes=d.bytes||0;tgKindCode=d.kindcode||0;"
         "tgBackend=d.backend||'';tgCur=d.content||'';tgRaw=d.raw||'';tgMatched=d.matched;tgAdds=!!d.linkadds;tgMaker=!!d.maker;"
         // A MIFARE tag known to be empty is blank here, as on the device.
         "if(d.cfs&&d.cfs.blank&&tgCurI)tgCurI.fmt='blank';cfsPoll(d.cfs);"
         "tgState=d.state||'idle';tgSync();tlNoWrite(d);"
         // A running write first. Then the link's answer: one stands only
         // after the last write, which the scale clears it for, while the
         // write's own state stays until the next write. A write that links
         // says both in its one sentence.
         "if(d.state=='pending')stat('busy',d.message,M.keep,true);"
         "else if(d.linkstate=='pending')stat('busy',d.linkmsg,'',true);"
         "else if(d.linkstate=='ok'){stat('ok',d.linkmsg,'');tlArchiveLeft(d);}"
         "else if(d.linkstate=='error')stat('bad',d.linkmsg,'');"
         // Another spool holds the tag: the page asks whether to move it.
         "else if(d.linkstate=='held'){stat('bad',d.linkmsg,'');tlHeld(d);}"
         // Nothing written yet: the scale asks back. Yes sends the same link
         // again with the mismatch accepted, no leaves it standing as refused.
         "else if(d.linkstate=='mismatch'){stat('bad',d.linkmsg,'');"
         "if(tgMisAsked!==d.linkmsg){tgMisAsked=d.linkmsg;"
         // The poll goes on while the question stands; tgMisAsked keeps it
         // from asking the same twice.
         "if(d.linkspool){const u=tgUid;ask(d.linkmsg,M.lnk,false,'ln').then(ok=>{if(!ok)return;"
         "tlForce(d,u);after();});}}}"
         "else if(d.state=='ok')stat('ok',d.message,'');"
         "else if(d.state=='error')stat('bad',d.message,M.retry);"
         "else stat('','','');"
         // The archive of a spool a move left behind, reported once it is done.
         "tlArc(d);"
         "second(d);}).catch(()=>{});}"
         // One panel for whatever runs: a spinner and a moving bar while it
         // does, a mark and a coloured frame once it is done.
         "function stat(k,t,sub,bar){const el=document.getElementById('tg-st');if(!el)return;"
         "if(!t){el.innerHTML='';return;}"
         "el.innerHTML='<div class=\"stt '+k+'\"><span class=\"ico\">'+(k=='ok'?'&#10003;':k=='bad'?'!':'')+'</span>'"
         "+'<div style=\"flex:1;min-width:0\">'+esc(t)+(sub?'<span class=\"sub\">'+esc(sub)+'</span>':'')"
         "+(bar?'<div class=\"tgbar\"><i></i></div>':'')+'</div></div>';}"
         // The second tag. The scale runs the flow; this card shows where it
         // stands and answers its questions. data-* and one listener below,
         // never a handler written into the markup.
         "function second(d){const el=document.getElementById('tg-t2');if(!el)return;"
         // An outcome from before the last write on this page is not shown:
         // it would stand where the offer for the new spool belongs.
         "const t=d.t2||{},a=d.ask||{},fresh=t.age<60000&&(!tgWroteAt||t.age<Date.now()-tgWroteAt);let h='';"
         "const c=d.cfs||{};if(a.spool&&c.ask>=0)h=cfsAskCard(c);"
         "else if(a.spool){const i=tgCurI,full=i&&i.fmt&&i.fmt!=='blank';"
         "h='<div class=\"t2'+(full?' warn':'')+'\"><h3>'+(full?M.askot:M.askw.replace('%d',a.spool))+'</h3>'"
         "+(full?head(i.color,[i.brand,i.material].filter(Boolean).map(esc).join(' '),esc(i.fmt)+(i.color?' - '+esc(i.color):''))"
         "+'<p>'+M.asko.replace('%d',a.spool)+'</p>':'')"
         "+'<div class=\"inrow\"><button type=\"button\" data-ans=\"1\" data-ic=\"wr\">'+(full?M.yeso:M.yesw)+'</button>'"
         "+'<button type=\"button\" class=\"quiet\" data-ans=\"0\" data-ic=\"x\">'+M.cancel+'</button></div></div>';}"
         "else if(t.st==1){const w=Math.round(100*t.left/30);"
         "h='<div class=\"t2\"><h3>'+M.t2wait+'</h3><p>'+M.t2whint+'</p>'"
         "+'<div class=\"t2cnt\">'+M.t2left.replace('%d',t.left)+'</div>'"
         "+'<div class=\"tgbar drain\"><i style=\"width:'+w+'%\"></i></div>'"
         "+'<div class=\"inrow\" style=\"margin-top:14px\"><button type=\"button\" class=\"quiet\" data-t2=\"cancel\" data-ic=\"x\">'+M.cancel+'</button></div></div>';}"
         "else if(t.st==2&&fresh)h='<div class=\"stt busy\"><span class=\"ico\"></span><div>'+M.t2link+'</div></div>';"
         "else if(t.st==3&&fresh)h='<div class=\"stt ok\"><span class=\"ico\">&#10003;</span><div>'+M.t2ok"
         "+'<span class=\"sub\">'+M.t2okh.replace('%d',t.spool)+'</span></div></div>';"
         "else if(t.st==4&&fresh)h='<div class=\"stt bad\"><span class=\"ico\">!</span><div>'+M.t2fail+'</div></div>';"
         "else if(t.st==5&&fresh)h='<p class=\"hint\" style=\"margin-top:12px\">'+M.t2exp+'</p>';"
         // The offer, after a write from this page, when the backend can hold
         // two tags and the scale did not already ask of its own accord.
         "else if(d.state=='ok'&&d.t2can&&tgWroteId&&!tgT2Off&&!(t.st&&t.age<Date.now()-tgWroteAt))"
         "h='<div class=\"t2\"><h3>'+M.t2offer+'</h3><p>'+M.t2hint+'</p>'"
         "+'<div class=\"inrow\"><button type=\"button\" data-t2=\"start\" data-ic=\"wr\">'+M.t2start+'</button>'"
         "+'<button type=\"button\" class=\"quiet\" data-t2=\"off\" data-ic=\"ok\">'+M.t2done+'</button></div></div>';"
         // The countdown in whole seconds while the scale waits, not in the
         // three-second steps of the page's own poll.
         "if(t.st==1&&!tgT2Tick)tgT2Tick=setTimeout(()=>{tgT2Tick=0;tgPoll();},1000);"
         "if(el.innerHTML!==h)el.innerHTML=h;}"
         "function after(){setTimeout(tgPoll,700);setTimeout(tgPoll,1500);setTimeout(tgPoll,4000);}"
         "function eraseTag(){if(tgKindCode===1){cfsErase();return;}"
         "ask(tgMaker?M.maker:M.eraseq,M.erase,true,'rm').then(ok=>{if(!ok)return;"
         "fetch('/api/tag/write',{method:'POST',body:'0,2,0'})"
         ".then(r=>r.json()).then(d=>{if(d.ok)stat('busy',M.queued,M.keep,true);else stat('bad',M.twref,'');})"
         ".catch(()=>{});after();});}"
         "async function writeTag(){if(cfsOn()){cfsWrite();return;}"
         "tlAsked='';const v=parseInt(document.getElementById('tg-id').value);"
         "if(!v){stat('bad',M.pickf,'');return;}"
         // Same question as the device: a maker's signature cannot be put back.
         "if(tgMaker&&!await ask(M.maker,M.over,true,'wr'))return;"
         "const f=document.getElementById('tg-fmt').value;"
         "const l=document.getElementById('tg-link').checked?1:0;"
         "tgWroteId=l?v:0;tgWroteAt=Date.now();tgT2Off=false;"
         // The tag goes along, so a write that links is checked against the
         // spool that may hold it before anything is written.
         "fetch('/api/tag/write',{method:'POST',body:v+','+f+','+l+','+tgUid})"
         ".then(r=>r.json()).then(d=>{if(d.ok)stat('busy',M.queued,M.keep,true);else stat('bad',M.twref,'');})"
         ".catch(()=>{});after();}"
         // The spool already carries a different tag: say what linking does to
         // it before doing it. tgLinked comes from the preview of the picked
         // spool and is empty when that tag is the one on the reader.
         "async function linkTag(){const v=parseInt(document.getElementById('tg-id').value);"
         "if(!v||!tgUid)return;const u=tgUid;tlAsked='';"
         "if(tgLinked&&!await ask((tgAdds?M.ladd:M.lask).replace('%d',v).replace('%s',tgLinked),M.lnk,false,'ln'))return;"
         "fetch('/api/tag/link',{method:'POST',body:v+','+u})"
         ".then(r=>r.json()).then(d=>{if(!d.ok)stat('bad',M.lbusy,'');})"
         ".catch(()=>{});after();}"
         "document.addEventListener('DOMContentLoaded',()=>{"
         "const lk=document.getElementById('tg-lnk');if(lk)lk.addEventListener('click',linkTag);"
         "document.getElementById('tg-copy-btn').addEventListener('click',copyRawData);"
         "document.getElementById('tg-raw-close').addEventListener('click',closeRawModal);"
         "document.getElementById('tg-modal').addEventListener('click',e=>{if(e.target.id==='tg-modal')closeRawModal();});"
         "document.addEventListener('click',e=>{const t=e.target.closest('button');if(!t)return;"
         "if(t.classList.contains('tgraw')){showRawModal();return;}"
         "if(t.dataset.ans){fetch('/api/tag/answer',{method:'POST',body:t.dataset.ans}).catch(()=>{});after();return;}"
         "if(t.dataset.t2=='off'){tgT2Off=true;tgPoll();return;}"
         "if(t.dataset.t2=='start'){fetch('/api/tag/second',{method:'POST',body:'start,'+tgWroteId}).catch(()=>{});after();return;}"
         "if(t.dataset.t2=='cancel'){fetch('/api/tag/second',{method:'POST',body:'cancel'}).catch(()=>{});after();}});"
         "document.getElementById('tg-fmt').addEventListener('change',loadPreview);"
         "tgPoll();setInterval(tgPoll,3000);loadSpools();tgSync();});"
         "</script>");
  return h;
}

// The dropdown's values, in one place. Two call sites used to spell the same
// ternary out by hand, and a third format would have had to be added to both.
static TagFormat fmtFromInt(int f) {
  switch (f) {
    case 0:  return TAG_FMT_ACE;
    case 2:  return TAG_FMT_ERASE;
    case 3:  return TAG_FMT_FILAMAN;
    case 4:  return TAG_FMT_CREALITY;
    case 5:  return TAG_FMT_TIGERTAG;
    default: return TAG_FMT_OPENSPOOL;
  }
}

// What tag_write.cpp reports, said in the user's language. That file builds
// English prose because it cannot reach lang.h (T() collides with ArduinoJson's
// template parameter), so it hands out the parts - see TagWriteReport - and the
// sentence is put together here, where T() is available.
static String tagWriteMessageLocal() {
  const char *st = tagWriteState();
  if (!strcmp(st, "idle")) return String("");

  const TagWriteReport *r = tagWriteReportData();
  char buf[256];

  if (!strcmp(st, "pending")) {
    if (r->erase) return String(T(STR_W_TW_ERASING));
    snprintf(buf, sizeof(buf), T(STR_W_TW_WRITING), r->spool_id);
    return String(buf);
  }

  if (r->erase)
    return String(r->code == TW_OK ? T(STR_W_TW_ERASED) : T(STR_W_TW_ERASE_FAIL));

  String out;
  if (r->code == TW_OK) {
    snprintf(buf, sizeof(buf), T(STR_W_TW_WROTE), r->spool_id, r->name,
             tagFormatLabel(r->fmt));
    out = buf;
  } else {
    // A CFS write from the page waits for no tag: a weak placement ends as
    // "not blank" too, and the page says both.
    const bool cfs_closed = r->code == TW_ERR_NOT_BLANK && r->fmt == TAG_FMT_CREALITY;
    out = T(cfs_closed ? (int)STR_W_CFS_WEAK : (int)tagWriteResultString(r->code));
  }

  // The link is its own sentence half: a tag can be written and still not be
  // bound, which is exactly the case that has to be readable.
  if (r->link == TAG_LINK_OK) {
    if (r->link_note[0]) {
      snprintf(buf, sizeof(buf), T(STR_W_TW_LINKED_NOTE), r->link_note);
      out += buf;
    } else {
      out += T(STR_W_TW_LINKED);
    }
  } else if (r->link == TAG_LINK_FAIL) {
    snprintf(buf, sizeof(buf), T(STR_W_TW_LINK_FAIL), r->link_http);
    out += buf;
  }
  return out;
}

// "NTAG, beschreibbar, 496 Byte". Same reason as above: tagCachedKind() is
// English, tagCachedKindCode() is the part that translates.
static String tagKindLocal() {
  const uint8_t k = tagCachedKindCode();
  if (k == TAG_KIND_NONE) return String("");
  if (k == TAG_KIND_MIFARE) return String(tagCfsKindText());
  if (k == TAG_KIND_VICINITY) return String(T(STR_W_TAG_KIND_VICINITY));

  String out = T(STR_W_TAG_KIND_NTAG);
  const uint16_t b = tagCachedBytes();
  if (b) {
    char buf[24];
    snprintf(buf, sizeof(buf), T(STR_W_TAG_KIND_BYTES), (unsigned)b);
    out += buf;
  }
  return out;
}

// The spool the scale shows, for the card between the two tag cards. All of
// it is in RAM already: the page asks every three seconds and must not cost
// the backend a request each time.
static String spoolJson() {
  if (!sm_found || sm_id <= 0) return String("{\"found\":false}");

  char url[160];
  // The server's own link where it names one, it knows its pages best.
  if (sm_page_url[0]) snprintf(url, sizeof(url), "%s", sm_page_url);
  else                backendSpoolPageUrl(sm_id, url, sizeof(url));

  // Only six plain hex digits reach the style attribute the card puts this
  // in. A spool with several colours, or anything odd, shows no chip.
  char col[8] = "";
  const char *c = sm_color_global[0] == '#' ? sm_color_global + 1 : sm_color_global;
  bool hex = true;
  for (int i = 0; i < 6 && hex; i++) hex = isxdigit((unsigned char)c[i]) != 0;
  if (hex) snprintf(col, sizeof(col), "#%.6s", c);

  // Every tag field that holds something, captioned the way the settings
  // name it, so the card shows which one binds this spool.
  String binds = "[";
  auto add = [&binds](const char *k, const char *v) {
    if (!v || !v[0]) return;
    if (binds.length() > 1) binds += ',';
    binds += String("{\"k\":\"") + jsonEsc(k) + "\",\"v\":\"" + jsonEsc(v) + "\"}";
  };
  for (uint8_t i = 0; i < TAG_FIELD_COUNT; i++)
    add(T(tagFieldSpec(i).str_name), sm_tag_values[i]);
  add("extra." RFID_TAG_FIELD, sm_hw_uid_value);
  binds += ']';

  return String("{\"found\":true,\"id\":") + sm_id +
         ",\"url\":\""        + jsonEsc(url) +
         "\",\"name\":\""     + jsonEsc(sm_filament_name) +
         "\",\"vendor\":\""   + jsonEsc(sm_vendor_g) +
         "\",\"material\":\"" + jsonEsc(sm_material_global) +
         "\",\"color\":\""    + col +
         "\",\"remaining\":"  + String(lroundf(sm_remaining)) +
         ",\"total\":"        + String(lroundf(sm_total)) +
         ",\"tare\":"         + String(lroundf(sm_spool_weight)) +
         ",\"location\":\""   + jsonEsc(sm_location_name) +
         "\",\"article_nr\":\"" + jsonEsc(sm_article_nr) +
         "\",\"last_used\":\""  + jsonEsc(sm_last_used) +
         "\",\"last_dried\":\"" + jsonEsc(sm_last_dried) +
         "\",\"binds\":" + binds + "}";
}

// Where the scale's second tag question stands, for the page's card.
static String secondTagJson() {
  const SecondTagReport r = secondTagReport();
  return String("{\"st\":") + (int)r.state + ",\"spool\":" + r.spool_id +
         ",\"left\":" + r.seconds_left + ",\"age\":" + (unsigned long)r.age_ms + "}";
}

static void routes(WebServer &srv) {
  bambuCatalogRoutes(srv);
  srv.on("/api/tag/preview", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    int id  = srv.arg("id").toInt();
    int fmt = srv.arg("fmt").toInt();
    char prev[128] = "", linked[40] = "";
    TagInfo ti;
    uint16_t need = 0;
    bool ok = tagPreview(id, fmtFromInt(fmt),
                         prev, sizeof(prev), linked, sizeof(linked), &ti, &need);
    char info[TAG_INFO_JSON_MAX];
    tagInfoJson(&ti, info, sizeof(info));
    // jsonEsc on both: prev carries the backend's vendor and filament names,
    // and a quotation mark in a brand made the reply malformed. r.json() then
    // throws and the preview silently stops updating - the same fault the
    // sibling route was fixed for.
    // The id goes back so the page can drop an answer it no longer waits for;
    // a CFS preview carries the question the write will ask for this tag.
    const String cfs = (ok && fmtFromInt(fmt) == TAG_FMT_CREALITY) ? "," + tagCfsPreviewJson(id) : String("");
    srv.send(200, "application/json",
      String("{\"ok\":") + (ok ? "true" : "false") + ",\"id\":" + id + ",\"info\":" + info +
      ",\"need\":" + String((unsigned)need) +
      ",\"preview\":\"" + jsonEsc(prev) + "\",\"linked\":\"" + jsonEsc(linked) + "\"" + cfs + "}");
  });

  srv.on("/api/spools", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    // Start or collect. The list takes up to eight seconds to come in and
    // used to be fetched inside this handler, holding the loop task for
    // that long; it runs on the web worker now and the page asks again
    // until the answer is ready - 202 says "not yet".
    if (webJobState() == WJS_DONE && webJobKind() == WJ_SPOOLS) {
      const WebJobResult& r = webJobResult();
      if (!r.ok) {
        srv.send(200, "application/json",
                 String("{\"error\":\"backend HTTP ") + r.code + "\"}");
      } else {
        srv.send(200, "application/json", r.body);
      }
      webJobTake();
      return;
    }
    if (webJobState() == WJS_RUNNING || backendJobState() == BJS_RUNNING) {
      // Ours, another job's, or the lookup's inventory on the backend
      // worker: the page asks again either way.
      srv.send(202, "application/json", "{\"pending\":true}");
      return;
    }
    if (webJobState() == WJS_DONE) webJobTake();   // somebody else's leftover
    if (!webJobStart(WJ_SPOOLS, nullptr, false)) {
      srv.send(200, "application/json", "{\"error\":\"busy\"}");
      return;
    }
    srv.send(202, "application/json", "{\"pending\":true}");
  });

  srv.on("/api/tag", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    // Reader state comes from the loop task; touching the reader here would
    // race the main NFC poll.
    char info[TAG_INFO_JSON_MAX];
    tagInfoJson(tagCachedInfo(), info, sizeof(info));
    String j = String("{\"info\":") + info +
               ",\"bytes\":"    + String((unsigned)tagCachedBytes()) +
               ",\"kindcode\":" + String((int)tagCachedKindCode()) +
               ",\"uid\":\""     + jsonEsc(tagCachedUid()) +
               "\",\"kind\":\""    + jsonEsc(tagKindLocal().c_str()) +
               "\",\"backend\":\"" + jsonEsc(backendName()) +
               "\",\"state\":\""   + jsonEsc(tagWriteState()) +
               "\",\"message\":\"" + jsonEsc(tagWriteMessageLocal().c_str()) +
               "\",\"content\":\"" + jsonEsc(tagCachedContent()) +
               "\",\"raw\":\""     + jsonEsc(tagCachedRaw()) +
               "\"," + tagLinkPollJson() +
               ",\"linkadds\":" + (tagLinkKeepsOtherTags() ? "true" : "false") +
               ",\"maker\":" + (tagOnReaderIsMakersTiger() ? "true" : "false") +
               ",\"matched\":" + spoolJson() +
               ",\"t2can\":" + (backendSecondTagKnown() == 1 ? "true" : "false") +
               ",\"t2\":" + secondTagJson() +
               "," + tagCfsPollJson() +
               ",\"ask\":{\"spool\":" + String(tagWriteAskSpool()) + "}}";
    srv.send(200, "application/json", j);
  });

  // Link, move and unlink.
  tagLinkRoutes(srv);

  // "start,<spool>" or "cancel". Parked; the scale opens or closes its own
  // question on the next loop pass, the same one it asks after a link.
  srv.on("/api/tag/second", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    const String body = srv.arg("plain");
    if (body.startsWith("start,")) secondTagWebStart(body.substring(6).toInt());
    else if (body == "cancel")     secondTagWebCancel();
    else { srv.send(400, "application/json", "{\"ok\":false}"); return; }
    srv.send(200, "application/json", "{\"ok\":true}");
  });

  // "1" or "0": the answer to the write question standing on the scale,
  // taken exactly as its two buttons take theirs.
  srv.on("/api/tag/answer", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    tagWriteAskAnswer(srv.arg("plain") == "1");
    srv.send(200, "application/json", "{\"ok\":true}");
  });

  srv.on("/api/tag/write", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_MAINT, T(STR_W_NAV_TAGS))) return;
    if (!srv.hasArg("plain")) { srv.send(400, "application/json", "{\"error\":\"no body\"}"); return; }
    String body = srv.arg("plain");
    int c1 = body.indexOf(',');
    int c2 = c1 < 0 ? -1 : body.indexOf(',', c1 + 1);
    int id  = body.substring(0, c1 < 0 ? body.length() : c1).toInt();
    int fmt = c1 < 0 ? 0 : body.substring(c1 + 1, c2 < 0 ? body.length() : c2).toInt();
    bool link = c2 >= 0 && body.substring(c2 + 1).toInt() == 1;
    // "id,fmt,link,uid": a write that links names the tag, and the server is
    // asked who holds it before it is written (tag_link.cpp). Without the uid
    // - a page from before, or an erase - it is parked straight away.
    // A fifth field, "id,fmt,link,uid,ask", is the CFS question the page
    // answered (web_tag_cfs.cpp).
    const int c3 = c2 < 0 ? -1 : body.indexOf(',', c2 + 1);
    const int c4 = c3 < 0 ? -1 : body.indexOf(',', c3 + 1);
    String uid = c3 < 0 ? String("") : body.substring(c3 + 1, c4 < 0 ? body.length() : c4);
    uid.trim();
    const int asked = c4 < 0 ? -1 : body.substring(c4 + 1).toInt();
    const TagFormat tf = fmtFromInt(fmt);
    tagLinkReportClear();
    // A MIFARE tag goes its own way: written only as CFS and always bound, and
    // erased only with its uid, which an NTAG erase does not send.
    if (tf == TAG_FMT_CREALITY || (tf == TAG_FMT_ERASE && uid.length() == TAG_UID_STR_LEN_MIFARE)) {
      const bool cfs_ok = (tf == TAG_FMT_ERASE) ? tagCfsErase(uid)
                        : (asked >= 0 && tagCfsWrite(id, uid, (uint8_t)asked));
      srv.send(200, "application/json", cfs_ok ? "{\"ok\":true}" : "{\"ok\":false}");
      return;
    }
    // The page knows the tag only from its last poll; clicked before that, it
    // sends none. The check then goes by the tag on the reader instead of
    // being skipped.
    if (link && !uid.length()) uid = tagCachedUid();
    bool ok = (link && uid.length())
      ? tagLinkWriteRequest(id, uid.c_str(), (uint8_t)fmtFromInt(fmt))
      : tagWriteRequest(id, fmtFromInt(fmt), link);
    srv.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });
}

extern const WebPage PAGE_TAGS;
const WebPage PAGE_TAGS = {
  "/tags", label, GATE_MAINT, nullptr,
  body, routes
};
