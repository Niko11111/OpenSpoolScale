#include "web/web_tag_cfs.h"

#include <string.h>

#include "hardware/sd_logger.h"
#include "services/cfs_offer.h"
#include "services/tag_link.h"
#include "services/tag_write.h"
#include "services/user_options.h"
#include "ui/tag_write_popup.h"
#include "web/web_shell.h"

// Last: T() is a macro, and ArduinoJson uses T as a template parameter.
#include "lang.h"

// The device's questions before a CFS write, by CfsAsk: title, hint, button.
static const int CFS_ASK_TITLE[] = {STR_TW_CFS_ASK_TITLE, STR_TW_CFS_UPD_TITLE, STR_TW_CFS_OVR_TITLE,
                                    STR_TW_CFS_SID_TITLE, STR_TW_CFS_DATA_TITLE};
static const int CFS_ASK_HINT[]  = {STR_TW_CFS_ASK_HINT, STR_TW_CFS_UPD_HINT, STR_TW_CFS_OVR_HINT,
                                    STR_TW_CFS_SID_HINT, STR_TW_CFS_DATA_HINT};
static const int CFS_ASK_BTN[]   = {STR_TW_BTN_WRITE, STR_TW_BTN_REWRITE, STR_TW_BTN_REWRITE,
                                    STR_TW_BTN_REWRITE, STR_TW_BTN_OVERWRITE};
static constexpr uint8_t CFS_ASK_COUNT = sizeof(CFS_ASK_TITLE) / sizeof(CFS_ASK_TITLE[0]);

static const char* jsBool(bool b) { return b ? "true" : "false"; }

// The question's texts in the words of the format the scale writes now: the
// QIDI Box asks the blank and the held question only, in its own words.
static int askTitle(uint8_t i) {
  if (mifareWriteFormat() == TAG_FMT_QIDI && i == CFS_ASK_BLANK) return STR_TW_QIDI_ASK_TITLE;
  return CFS_ASK_TITLE[i];
}
static int askHint(uint8_t i) {
  if (mifareWriteFormat() == TAG_FMT_QIDI && i == CFS_ASK_BLANK) return STR_TW_QIDI_ASK_HINT;
  if (mifareWriteFormat() == TAG_FMT_QIDI && i == CFS_ASK_HELD) return STR_TW_QIDI_DATA_HINT;
  return CFS_ASK_HINT[i];
}

// Only Creality tags being off stand between this MIFARE tag and the CFS
// write: it is no Bambu or Snapmaker tag. Off, the Creality key is never
// tried, so a CFS tag reads as nothing either.
static bool cfsOnlySwitchedOff() {
  if (mifareWritesOn() || tagCachedKindCode() != TAG_KIND_MIFARE) return false;
  const char* f = tagCachedInfo()->fmt;
  return strcmp(f, "Bambu") != 0 && strcmp(f, "Snapmaker") != 0;
}

String tagCfsPollJson() {
  // The question standing on the device, and what the tag holds for HELD.
  const int asked = tagWriteAskCfsVariant();
  // The page's last CFS write was turned down for its answer: the question
  // is asked again, or the next click would send the same stale answer.
  const uint8_t lc = tagLinkReportData()->code;
  const bool stale = lc == TL_CFS_CHANGED || lc == TL_CFS_REFUSED;
  return String("\"cfs\":{\"ok\":") + jsBool(cfsWritableOnReader()) +
         ",\"stale\":" + jsBool(stale) +
         ",\"rec\":"   + jsBool(cfsErasableOnReader()) +
         ",\"blank\":" + jsBool(cfsReaderShowsBlank()) +
         ",\"off\":"   + jsBool(cfsOnlySwitchedOff()) +
         ",\"ask\":"   + asked +
         ",\"askheld\":\"" + jsonEsc(asked == CFS_ASK_HELD ? tagWriteAskHeldText() : "") + "\"}";
}

String tagCfsPreviewJson(int spool_id) {
  if (!cfsWritableOnReader()) return String("\"cfs\":{\"ok\":false}");
  const char* uid = tagCachedUid();
  char fmt[16];
  cfsShownFormat(uid, tagCachedKindCode(), tagCachedInfo()->fmt, fmt, sizeof(fmt));
  const uint8_t ask = cfsAskFor(spool_id, uid, fmt);
  // Data off the tag, so escaped here and set as text on the page.
  char held[96] = "";
  if (ask == CFS_ASK_HELD) cfsHeldText(uid, held, sizeof(held));
  return String("\"cfs\":{\"ok\":true,\"v\":") + ask +
         ",\"uid\":\"" + jsonEsc(uid) + "\",\"held\":\"" + jsonEsc(held) + "\"}";
}

const char* tagCfsKindText() {
  if (!cfsWritableOnReader()) return T(STR_W_TAG_KIND_MIFARE);
  return T(mifareWriteFormat() == TAG_FMT_QIDI ? STR_W_TAG_KIND_QIDI : STR_W_TAG_KIND_CFS);
}

bool tagCfsWrite(int spool_id, const String& uid, uint8_t asked) {
  if (asked >= CFS_ASK_COUNT || uid != tagCachedUid() || !cfsWritableOnReader()) {
    logSDf("Web: CFS write of %s refused, the tag on the reader is %s",
           uid.c_str(), tagCachedUid()[0] ? tagCachedUid() : "none");
    return false;
  }
  return tagLinkWriteRequest(spool_id, uid.c_str(), mifareWriteFormat(), asked);
}

bool tagCfsErase(const String& uid) {
  if (uid != tagCachedUid() || !cfsErasableOnReader()) {
    logSDf("Web: CFS erase of %s refused", uid.c_str());
    return false;
  }
  return tagWriteRequestCfsErase(uid.c_str());
}

// CF.q[ask] = [title, hint], as a JavaScript array.
static String askTextsJs() {
  String a = "[";
  for (uint8_t i = 0; i < CFS_ASK_COUNT; i++) {
    if (i) a += ',';
    a += '[';
    a += jsStr(T(askTitle(i)));
    a += ',';
    a += jsStr(T(askHint(i)));
    a += ']';
  }
  return a + "]";
}

// CF.b[ask], the button that answers yes.
static String askButtonsJs() {
  String a = "[";
  for (uint8_t i = 0; i < CFS_ASK_COUNT; i++) {
    if (i) a += ',';
    a += jsStr(T(CFS_ASK_BTN[i]));
  }
  return a + "]";
}

// The device's path to the setting, in its own names: Read tags > Creality
// CFS > On.
static String offTextJs() {
  char buf[256];
  snprintf(buf, sizeof(buf), T(STR_W_CFS_OFF), T(STR_TAGS_READ_TITLE), T(STR_TR_ROW_CREALITY),
           T(STR_W_TAGRD_ON));
  return jsStr(buf);
}

String tagCfsScript() {
  String h = F("<script>const CF={q:");
  h += askTextsJs();
  h += F(",b:");    h += askButtonsJs();
  h += F(",off:");  h += offTextJs();
  h += F(",link:"); h += jsStr(T(STR_W_CFS_LINK_NOTE));
  h += F(",chg:");  h += jsStr(T(STR_W_CFS_CHANGED));
  // The MIFARE format the list offers: its number in the dropdown and its name.
  h += F(",f:'");   h += String((unsigned)mifareWriteFormat());
  h += F("',n:");   h += jsStr(tagFormatLabel(mifareWriteFormat()));
  h += F("};"
         "let tgCfs={},tgCfsPrev=null,tgCfsKey='',tgCfsFmt='';"
         "function cfsOn(){const s=document.getElementById('tg-fmt');return !!s&&s.value===CF.f;}"
         // The list offers CFS only while the tag on the reader can take it,
         // and starts on it then; the format chosen before comes back after.
         "function cfsOpt(){const s=document.getElementById('tg-fmt');if(!s)return false;"
         "let o=s.querySelector('option[value=\"'+CF.f+'\"]');"
         "if(tgCfs.ok&&!o){o=document.createElement('option');o.value=CF.f;o.textContent=CF.n;"
         "s.appendChild(o);tgCfsFmt=s.value;s.value=CF.f;return true;}"
         "if(!tgCfs.ok&&o){const was=s.value===CF.f;o.remove();"
         "if(was){s.value=tgCfsFmt||s.options[0].value;return true;}}return false;}"
         // A CFS write binds the tag first, as on the device: the switch is on
         // and fixed while CFS is chosen, and back as it was afterwards.
         "function cfsLink(){const l=document.getElementById('tg-link');if(!l)return;const c=cfsOn();"
         "if(c&&!l.disabled){l.dataset.was=l.checked?'1':'';l.checked=true;}"
         "else if(!c&&l.disabled)l.checked=l.dataset.was==='1';l.disabled=c;}"
         // From the poll. The question depends on the tag, so another tag, or
         // the same one read differently, asks the preview again.
         "function cfsPoll(c){tgCfs=c||{};const ch=cfsOpt();cfsLink();"
         "const i=tgCurI||{},k=[tgUid,i.fmt||'',i.serial||'',tgCfs.blank?1:0,tgCfs.stale?1:0].join('|');"
         "const again=ch||(cfsOn()&&k!==tgCfsKey);tgCfsKey=k;if(again)loadPreview();}"
         // From the preview's answer, kept with the spool and the tag it is for.
         "function cfsPreview(d,v){tgCfsPrev=(d&&d.cfs&&d.cfs.ok)"
         "?{id:v,uid:d.cfs.uid,v:d.cfs.v,held:d.cfs.held||''}:null;}"
         "function cfsQ(v,held){const q=CF.q[v]||CF.q[0];return q[0]+' '+q[1].replace('%s',()=>held||'');}"
         // The spool, the tag and the answer are taken before the question and
         // sent as they were; the scale asks again before it binds and writes.
         "async function cfsWrite(){const v=parseInt(document.getElementById('tg-id').value),u=tgUid,p=tgCfsPrev;"
         "if(!v){stat('bad',M.pickf,'');return;}"
         "if(!p||p.id!==v||p.uid!==u){stat('bad',CF.chg,'');loadPreview();return;}"
         "if(!await ask(cfsQ(p.v,p.held),CF.b[p.v]||CF.b[0],p.v>0,'wr'))return;"
         "tlAsked='';tgWroteId=v;tgWroteAt=Date.now();tgT2Off=false;"
         "fetch('/api/tag/write',{method:'POST',body:[v,CF.f,1,u,p.v].join(',')})"
         ".then(r=>r.json()).then(d=>{if(d.ok)stat('busy',M.queued,M.keep,true);else stat('bad',M.twref,'');})"
         ".catch(()=>{});after();}"
         "function cfsErase(){const u=tgUid;ask(M.eraseq,M.erase,true,'rm').then(ok=>{if(!ok)return;"
         "fetch('/api/tag/write',{method:'POST',body:'0,2,0,'+u})"
         ".then(r=>r.json()).then(d=>{if(d.ok)stat('busy',M.queued,M.keep,true);else stat('bad',M.twref,'');})"
         ".catch(()=>{});after();});}"
         // The CFS question standing on the device, in its words, answered from
         // here the way the page answers the device's other write question.
         "function cfsAskCard(c){const q=CF.q[c.ask]||CF.q[0];"
         "return '<div class=\"t2'+(c.ask>0?' warn':'')+'\"><h3>'+esc(q[0])+'</h3>'"
         "+'<p>'+esc(q[1].replace('%s',()=>c.askheld||''))+'</p>'"
         "+'<div class=\"inrow\"><button type=\"button\" data-ans=\"1\" data-ic=\"wr\">'+esc(CF.b[c.ask]||CF.b[0])+'</button>'"
         "+'<button type=\"button\" class=\"quiet\" data-ans=\"0\" data-ic=\"x\">'+esc(M.cancel)+'</button></div></div>';}"
         "</script>");
  return h;
}
