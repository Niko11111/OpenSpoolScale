// Backend: where the inventory lives and, where one is needed, how to get in.
//
// The path is deliberately neutral. It used to be "/backend" named
// "/filaman", which was already wrong once BamBuddy arrived - the device
// screen linked BamBuddy users to a FilaMan URL and the tab that would have
// taken them there was hidden from them.
//
// The address field is the point of this page. On the device the address is
// typed on a twelve key numeric pad, so a host name cannot be entered there
// at all - which is exactly what someone running their services behind a
// reverse proxy needs, because a proxy tells its backends apart by the Host
// header and the proxy's own IP reaches none of them.
#include "web/web_pages.h"

#include "app/backend_switch.h"

#include <Arduino.h>
#include <WebServer.h>
#include <strings.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "app/setup_flow.h"
#include "hardware/sd_logger.h"
#include "services/ams_source.h"
#include "services/backend_http.h"
#include "services/backend.h"
#include "services/backend_profiles.h"
#include "services/backend_api.h"
#include "services/filaman_api.h"
#include "services/server_refusal.h"
#include "services/settings_registry.h"
#include "web/web_access.h"
#include "web/web_appsync.h"
#include "web/web_jobs.h"
#include "web/pages/page_backend_embed.h"
#include "web/pages/page_backend_marks.h"
#include "web/pages/page_backend_online.h"
#include "web/pages/page_backend_sets.h"
#include "web/web_shell.h"
#include "ui/theme.h"
#include "ui/ota_browser.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

// Spoolman has no credentials, but it does have an address, so the page
// exists in every mode now. It used to be skipped unless the backend was
// FilaMan.
static const char* label() { return T(STR_W_NAV_BACKEND); }

// The backend's own pages, in a new tab: where the spools are edited. A
// switch reloads this page, so the link always names the active one.
static String backendOpenLink() {
  char url[160];
  if (!backendWebUiUrl(url, sizeof(url))) return String();
  char open[64];
  snprintf(open, sizeof(open), T(STR_W_BACKEND_OPEN), backendName());
  String h = F("<p class='hint' style='margin-top:12px'><a class='go' href='");
  h += htmlEsc(url);
  h += F("' target='_blank' rel='noopener'>");
  h += htmlEsc(open);
  h += F(" &#8599;</a></p>");
  return h;
}

static String body() {
  const bool creds = backendIsFilaMan() || backendIsBamBuddy();
  const bool online = backendProfileIsOnline();

  String h;
  h.reserve(5900);
  h += F("<div class='grid'>");

  // During the setup the scale waits on its credentials step while this page
  // is open on a phone: which step it is, and that the setup goes on there.
  // Only while that step is on the display: from the address step the same
  // page is opened too, and there is no Next to tap on it.
  const bool on_key_step = setup_active && otaBrowserSetupStepShown();
  const int setup_step = on_key_step ? setupStepNumber(SETUP_STEP_CREDENTIALS) : 0;
  if (setup_step > 0) {
    char line[240];
    snprintf(line, sizeof(line), T(STR_W_SETUP_BANNER), setup_step, setupStepCount());
    h += F("<div class='card wide wr'>");
    h += htmlEsc(line);
    h += F("</div>");
  }

  // ---- which backend ----------------------------------------------------
  // Above the address, because the address only means something once it is
  // known which server it points at - the same order the device setup asks in.
  //
  // Each backend keeps its own address and its own credentials, so switching
  // loses nothing and switching back finds everything where it was.
  h += F("<div class='card wide'><h2>");
  h += T(STR_W_C_BACKEND);
  // Two rows, each under a caption: what runs on the user's own network, then
  // what runs on the internet. The captions say the difference once, so a
  // button stays a mark and a name.
  h += F("</h2><p class='brow'>");
  h += T(STR_W_BACKEND_ROW_LOCAL);
  h += F("</p><div class='btabs'>");
  for (uint8_t m = 0; m < 3; m++) {
    const bool on = !online && backendMode() == (BackendMode)m;
    h += F("<button class='btab");
    if (on) h += F(" on");
    h += F("' data-m='");
    h += String((int)m);
    h += F("'");
    if (on) h += F(" disabled");
    h += F(">");
    addModeMark(h, (BackendMode)m);
    h += backendModeName((BackendMode)m);
    h += F("</button>");
  }
  h += F("</div><p class='brow'>");
  h += T(STR_W_BACKEND_ROW_ONLINE);
  h += F("</p><div class='btabs'>");
  h += backendOnlineTabs();
  h += F("</div><span class='msg' id='bm-s'></span>"
         "<p class='note' id='bm-n'>");
  h += backendOnlineNote();
  h += F("</p>");
  h += backendOpenLink();
  // With the colours following the backend, a switch takes the panel to the
  // new backend's palette on the next boot. Said after the reload that
  // follows a switch, with the restart button when this browser may restart
  // the scale - the design page's rule.
  const bool palette_waits = uiThemeFollowWaits();
  const bool can_restart = palette_waits && webGateOpen(GATE_MAINT);
  if (palette_waits) {
    h += F("<p class='note'>");
    h += T(STR_W_BACKEND_THEME_NOTE);
    h += F("</p>");
    if (can_restart) {
      h += F("<div class='inrow' style='margin-top:10px'><button class='quiet' id='bm-rb' type='button' data-ic='pw'>");
      h += T(STR_W_RESTART);
      h += F("</button></div>");
    }
  }
  h += F("</div>");

  h += backendOnlineCards();

  // ---- address ----------------------------------------------------------
  // An online service's address belongs to its card above; what is left here
  // is how the connection is kept.
  h += F("<div class='card wide'><h2>");
  h += T(STR_W_C_BACKEND_ADDR);
  h += F("</h2>");
  if (online) {
    h += F("<span class='msg' id='hs-s'></span>");
  } else {
  h += F("<div class='field'><label>");
  h += T(STR_W_HOST_LABEL);
  h += F(" &middot; ");
  h += htmlEsc(backendName());
  h += F("</label><div class='inrow'>"
         "<input id='hs' type='text' maxlength='63' spellcheck='false' value='");
  h += htmlEsc(backendHost());
  h += F("' placeholder='spoolman.local:7912'>"
         "<button onclick='setHost()' data-ic='ok'>");
  h += T(STR_W_SAVE);
  h += F("</button></div><span class='msg' id='hs-s'></span>"
         "<span class='hint'>");
  h += T(STR_W_HOST_HINT);
  h += F(" ");
  h += T(STR_W_HOST_PORTHINT);
  h += F("</span></div>");
  }
  // Only means anything for an https address, and is shown with every one so
  // the way to a self-signed server is where the address is typed.
  h += F("<label class='check' style='margin-top:12px'><span class='switch'>"
         "<input id='ti' type='checkbox'");
  if (backendTlsInsecure()) h += F(" checked");
  h += F("><i></i></span>");
  h += T(STR_W_TLS_INSECURE);
  h += F("</label><span class='msg' id='ti-s'></span><span class='hint'>");
  h += T(STR_W_TLS_INSECURE_HINT);
  h += F("</span><div class='field' style='margin-top:14px'><label>");
  h += T(STR_W_TLS_KEEP);
  h += F("</label><div class='inrow'><select id='tk' style='min-width:140px'>");
  { static const uint8_t KEEP[] = { 1, 5, 30 };
    for (uint8_t m : KEEP) {
      h += F("<option value='"); h += m; h += F("'");
      if (m == backendKeepMinutes()) h += F(" selected");
      h += F(">"); h += m; h += F(" min</option>");
    } }
  h += F("</select><span class='msg' id='tk-s'></span></div><span class='hint'>");
  h += T(STR_W_TLS_KEEP_HINT);
  h += F("</span></div><div class='rows' style='margin-top:16px'><div class='row'>"
         "<span class='k'>URL</span><span class='v mono'>");
  h += htmlEsc(backendBaseUrl());
  h += F("</span></div><div class='row'><span class='k'>");
  h += T(STR_W_R_REACHABLE);
  h += F("</span><span class='v'><span class='pill ");
  h += sm_reachable ? F("ok'>") : F("bd'>");
  h += T(sm_reachable ? STR_W_S_YES : STR_W_S_NO);
  h += F("</span></span></div></div></div>");

  // ---- credentials, only where there are any ----------------------------
  if (!creds && !online) {
    // Spoolman needs none, and says so first. Below that the access for the
    // cases that do: Spoolman behind a proxy with a password, or a server
    // that speaks Spoolman's API and wants a key.
    const uint8_t am = spoolmanAuthMode();
    h += F("<div class='card wide'><h2>");
    h += T(STR_W_C_CREDS);
    h += F("</h2><p class='hint'>");
    h += T(STR_W_NO_CREDS);
    h += F(" ");
    h += T(STR_W_SM_AUTH_HINT);
    h += F("</p><div class='field'><label>");
    h += T(STR_W_SM_AUTH_KIND);
    h += F("</label><div class='inrow'><select id='sa' style='min-width:200px'>");
    { static const int KIND[] = { STR_W_SM_AUTH_NONE, STR_W_SM_AUTH_KEY,
                                  STR_W_SM_AUTH_BEARER, STR_W_SM_AUTH_BASIC };
      for (uint8_t m = 0; m < 4; m++) {
        h += F("<option value='"); h += m; h += F("'");
        if (m == am) h += F(" selected");
        h += F(">"); h += T(KIND[m]); h += F("</option>");
      } }
    h += F("</select></div></div><div class='field' id='su-f'");
    if (am != SM_AUTH_BASIC) h += F(" style='display:none'");
    h += F("><label>");
    h += T(STR_W_SM_USER);
    h += F("</label><div class='inrow'><input id='su' type='text' autocomplete='off' "
           "spellcheck='false' value='");
    h += htmlEsc(spoolmanAuthUser());
    h += F("'></div></div><div class='field' id='sk-f'");
    if (am == SM_AUTH_NONE) h += F(" style='display:none'");
    h += F("><label>");
    h += T(STR_W_SM_SECRET);
    h += F(" &middot; ");
    h += T(spoolmanAuthSecret()[0] ? STR_W_SET : STR_W_UNSET);
    h += F("</label><div class='inrow'><input id='sk' type='password' "
           "autocomplete='new-password' value='");
    h += spoolmanAuthSecret()[0] ? F("________________") : F("");
    h += F("'></div></div><div class='inrow'><button id='sa-b' data-ic='ok'>");
    h += T(STR_W_SAVE);
    h += F("</button><span class='msg' id='sa-s'></span></div>");
    // The address changed since the secret was entered: it stays stored, but
    // goes nowhere until it is entered again for this address.
    if (spoolmanAuthStored() && !spoolmanAuthActive()) {
      char line[320];
      snprintf(line, sizeof(line), T(STR_W_SM_AUTH_REBIND),
               spoolmanAuthBoundHost()[0] ? spoolmanAuthBoundHost() : "-");
      h += F("<p class='note' id='sa-r'>");
      h += htmlEsc(line);
      h += F("</p>");
    }
    // Over http the secret crosses the network as it is. Said where it is
    // set, not hidden in the manual.
    if (spoolmanAuthActive() && strncasecmp(backendBaseUrl(), "https://", 8) != 0) {
      h += F("<p class='note'>");
      h += T(STR_W_SM_AUTH_PLAIN);
      h += F("</p>");
    }
    h += F("</div>");

    // ---- AMS source, Spoolman only --------------------------------------
    // Spoolman has no printers. A service beside it that listens to the
    // printer answers for them, and the AMS view and the bay picker appear
    // once its address is set. The prose says first that it is a server of
    // its own.
    h += F("<div class='card wide'><h2>");
    h += T(STR_W_C_AMS_SOURCE);
    h += F("</h2><p class='hint'>");
    h += T(STR_W_AMS_SOURCE_HINT);
    h += F("</p>");
    // What the source said about itself, so a wrong address or a source that
    // only reads shows here rather than as a missing button on the device.
    if (amsSourceConfigured()) {
      h += F("<p class='note'>");
      if (amsSourceKnown()) {
        char line[96];
        snprintf(line, sizeof(line), T(STR_W_AMS_SOURCE_SEEN),
                 amsSourceServerName()[0] ? amsSourceServerName() : "?",
                 amsSourceServerVersion());
        h += htmlEsc(line);
        if (!amsSourceCanAssign()) {
          h += F(" - ");
          h += T(STR_W_AMS_SOURCE_RO);
        }
      } else {
        h += T(STR_W_AMS_SOURCE_UNSEEN);
      }
      h += F("</p>");
    }
    h += F("<div class='field'><label>");
    h += T(STR_W_AMS_SOURCE_ADDR);
    h += F("</label><div class='inrow'><input id='as' type='text' maxlength='95' "
           "spellcheck='false' placeholder='openspoolman.local:8001' value='");
    h += htmlEsc(amsSourceHost());
    h += F("'></div></div><div class='field'><label>");
    h += T(STR_W_APIKEY);
    h += F(" &middot; ");
    h += T(amsSourceHasKey() ? STR_W_SET : STR_W_UNSET);
    h += F("</label><div class='inrow'><input id='ak' type='password' "
           "autocomplete='new-password' value='");
    h += amsSourceHasKey() ? F("________________") : F("");
    h += F("'></div></div><div class='inrow'><button id='as-b' data-ic='ok'>");
    h += T(STR_W_SAVE);
    h += F("</button><span class='msg' id='as-s'></span></div></div>");
  } else if (online) {
    // Their key sits on the service's own card.
  } else if (backendIsBamBuddy()) {
    // One key rather than two, and it may legitimately stay empty: an
    // instance with authentication switched off answers without it.
    h += F("<div class='card wide'><h2>");
    h += T(STR_W_C_CREDS);
    h += F("</h2><div class='field'><label>");
    h += T(STR_W_APIKEY);
    h += F(" &middot; ");
    h += T(bambuddyApiKey()[0] ? STR_W_SET : STR_W_UNSET);
    h += F("</label><div class='inrow'>"
           "<input id='bk' type='password' placeholder='bb_...' value='");
    h += bambuddyApiKey()[0] ? F("________________") : F("");
    h += F("'><button onclick='setBb()' data-ic='ok'>");
    h += T(STR_W_SAVE);
    h += F("</button></div><span class='msg' id='bk-s'></span></div>"
           "<p class='note'>");
    h += T(STR_W_BB_SETUP);
    h += F("</p></div>");
  } else {
    h += F("<div class='card wide'><h2>");
    h += T(STR_W_C_CREDS);
    h += F("</h2><div class='field'><label>");
    h += T(STR_W_APIKEY);
    h += F(" &middot; ");
    h += T(filamanApiKey()[0] ? STR_W_SET : STR_W_UNSET);
    h += F("</label><div class='inrow'>"
           "<input id='fk' type='password' placeholder='fm_...' value='");
    h += filamanApiKey()[0] ? F("________________") : F("");
    h += F("'><button onclick='setKey()' data-ic='ok'>");
    h += T(STR_W_SAVE);
    h += F("</button></div><span class='msg' id='fk-s'></span></div>"
           "<div class='field'><label>");
    h += T(STR_W_DEVICE_CODE);
    h += F(" &middot; ");
    h += T(filamanDeviceToken()[0] ? STR_W_SET : STR_W_UNSET);
    h += F("</label><div class='inrow'>"
           "<input id='fc' type='text' maxlength='12' spellcheck='false' placeholder='ABC123'>"
           "<button onclick='reg()' data-ic='add'>");
    h += T(STR_W_REGISTER);
    h += F("</button></div><span class='msg' id='fc-s'></span></div>"
           "<p class='note'>");
    h += T(STR_W_FM_SETUP);
    h += F("</p></div>");
  }

  // ---- more options, filled from /api/settings --------------------------
  // Server rendered as an empty card with one line of prose, then filled by
  // the script. The rows themselves are not built here on purpose: there is
  // one renderer for every kind of option, so an option added to the registry
  // shows up in the browser without a line being written here.
  h += F("<div class='card wide'><h2>");
  h += T(STR_BTN_MORE_OPTIONS);
  h += F("</h2><div id='os'><p class='hint'>");
  h += T(STR_W_LOADING);
  h += F("</p></div></div>");

  // Near the end, because it is needed once while setting things up.
  h += backendEmbedCard();

  // ---- the second server set ---------------------------------------------
  // Last: most people have one server, and until a second one is set up this
  // is a single line.
  h += backendSetsCard();

  h += F("</div>");
  if (can_restart) h += webShellRestartUi();
  // $, flash and post come from /app.js. Only the one string this page has
  // beyond the shared pair stays here.
  h += F("<script>");
  h += webShellJsStrings();
  h += F("const M={test:");
  h += jsStr(T(STR_W_HOST_TESTING));
  h += F(",dev:");  h += jsStr(T(STR_W_ON_DEVICE));
  h += F(",none:"); h += jsStr(T(STR_W_NO_OPTIONS));
  h += F(",swap:"); h += jsStr(T(STR_W_BACKEND_ASK));
  h += F("};"
         // Where the answer of the address test goes. An online service's card
         // sets its own line.
         "let HM='hs-s';"
         // No ms: these answers stand. /api/host replies with the result of a
         // real health check and /api/filaman/register with the HTTP status of
         // the registration - neither is worth clearing after four seconds.
         "function setHost(){flash('hs-s',M.test,false);"
         "post('/api/host',$('hs').value).then(function(r){"
         "if(!r.ok){flash('hs-s',r.text||WS.err,true);return;}"
         "if(r.json&&r.json.queued===false){flash('hs-s',r.json.msg,false);return;}"
         "hostPoll(0);});}"
         // The test runs on the device's worker; this asks for its answer
         // twice a second for up to twenty seconds.
         "function hostPoll(n){getJson('/api/host').then(function(d){"
         "if(!d){flash(HM,WS.err,true);return;}"
         "if(d.state==='running'){if(n<40)setTimeout(function(){hostPoll(n+1);},500);"
         "else flash(HM,WS.err,true);return;}"
         // bad rather than !ok: a BamBuddy key that is not entered yet leaves
         // the test unfinished without being a fault.
         "if(d.state==='done')flash(HM,d.msg,d.bad);});}"
         // A stored key is shown as underscores so its length gives nothing
         // away. Sending those back would overwrite the real one with them.
         "function guard(v){return v.indexOf('_')!==0;}"
         // A new key changes what the address test can say. The device runs it
         // again on saving, and this picks up the answer for the line above.
         "function setBb(){const v=$('bk').value;"
         "if(!guard(v))return;postFlash('/api/bambuddy/key',v,'bk-s')"
         ".then(function(r){if(r.ok)hostPoll(0);});}"
         "$('ti').addEventListener('change',function(){"
         "postFlash('/api/tls',$('ti').checked?'1':'0','ti-s');});"
         "$('tk').addEventListener('change',function(){"
         "postFlash('/api/tlskeep',$('tk').value,'tk-s');});"
         // Spoolman's access. The secret field shows underscores for a stored
         // one; sending those would replace it with them, so "0" keeps it and
         // "1" puts a new one in front of what was typed.
         "if($('sa')){"
         "const smShow=function(){const m=$('sa').value;"
         "$('su-f').style.display=m==='3'?'':'none';"
         "$('sk-f').style.display=m==='0'?'none':'';};"
         "$('sa').addEventListener('change',smShow);"
         "$('sa-b').addEventListener('click',function(){"
         "const k=$('sk').value;"
         "postFlash('/api/spoolman/auth',$('sa').value+'\\n'+$('su').value+'\\n'+"
         "(guard(k)?'1'+k:'0'),'sa-s').then(function(r){if(!r.ok)return;hostPoll(0);"
         // A secret typed in now belongs to this address: the line asking
         // for it goes.
         "if(guard(k)&&$('sa-r'))$('sa-r').style.display='none';});});}"
         // The AMS source: address, then the key the same way as above.
         "if($('as-b'))$('as-b').addEventListener('click',function(){"
         "const k=$('ak').value;"
         "postFlash('/api/ams-source',$('as').value+'\\n'+(guard(k)?'1'+k:'0'),'as-s');});"
         "function setKey(){const v=$('fk').value;"
         "if(!guard(v))return;postFlash('/api/filaman/key',v,'fk-s');}"
         "function reg(){flash('fc-s',M.test,false);"
         "postFlash('/api/filaman/register',$('fc').value,'fc-s');}"

         // ---- the options, one renderer for every kind --------------------
         // Nothing here knows any individual setting. Adding one to the
         // registry puts it on this page with no change to this file, which is
         // the whole reason the table exists.
         //
         // Built with createElement rather than innerHTML: the names and the
         // help texts are translated prose that goes through no escaping on
         // the way here, and a quotation mark in one of them would end the
         // attribute it landed in.
         "function orow(d){"
         "const r=document.createElement('div');r.className='orow';"
         "const l=document.createElement('div');l.className='ol';"
         "const n=document.createElement('span');n.className='on';"
         "n.textContent=d.name;l.appendChild(n);"
         "if(d.sub){const sb=document.createElement('span');sb.className='os';"
         "sb.textContent=d.sub;l.appendChild(sb);}"
         "r.appendChild(l);"
         "const v=document.createElement('div');v.className='ov';"

         // A switch, the same shape the rest of the interface uses.
         "if(d.kind==='bool'){"
         "const w=document.createElement('label');w.className='switch';"
         "const c=document.createElement('input');c.type='checkbox';c.checked=!!d.v;"
         "c.addEventListener('change',()=>{"
         "const want=c.checked;"
         "post('/api/settings',d.id+'='+(want?1:0)).then(r2=>{"
         // The box already shows what the user asked for, so a failure has to
         // put it back. A switch claiming a state the scale is not in is worse
         // than no answer at all.
         "if(!r2.ok){c.checked=!want;flash('os-s',WS.err,true,4000);return;}"
         // A row other parts of the page are built from: the whole page,
         // or a card below keeps describing the old value.
         "if(d.reload){location.reload();return;}"
         "flash('os-s',WS.ok,false,4000);load();});});"
         "w.appendChild(c);w.appendChild(document.createElement('i'));"
         "v.appendChild(w);}"

         // A choice. An option the scale cannot reach right now is offered but
         // inert, the way the device screen leaves it visible and explains why.
         "else if(d.kind==='enum'){"
         "const sel=document.createElement('select');"
         "(d.opts||[]).forEach((o,i)=>{"
         "const op=document.createElement('option');"
         "op.value=i;op.textContent=o;"
         "if(d.na&&d.na.indexOf(i)>=0)op.disabled=true;"
         "if(i===d.v)op.selected=true;sel.appendChild(op);});"
         "sel.addEventListener('change',()=>{"
         "post('/api/settings',d.id+'='+sel.value).then(r2=>{"
         "if(r2.ok&&d.reload){location.reload();return;}"
         "flash('os-s',r2.ok?WS.ok:WS.err,!r2.ok,4000);load();});});"
         "v.appendChild(sel);}"

         // Everything else lives on the device: a create assistant, a numeric
         // window, a screen that reads the server as it opens. Saying so beats
         // showing a control that cannot work here.
         "else{const t=document.createElement('span');t.className='od';"
         "t.textContent=M.dev;v.appendChild(t);}"

         "r.appendChild(v);"
         "const wrap=document.createElement('div');wrap.appendChild(r);"
         "if(d.info){"
         "const q=document.createElement('button');"
         "q.className='quiet oq';q.textContent='?';q.title=M.dev;"
         "const p=document.createElement('p');p.className='oi';p.textContent=d.info;"
         "q.addEventListener('click',()=>p.classList.toggle('open'));"
         "v.insertBefore(q,v.firstChild);wrap.appendChild(p);}"
         "return wrap;}"

         // Switching moves the scale to a different inventory, so it asks
         // first - the action stays possible, the intent has to be deliberate.
         // The reload is what redraws address, credentials and options for the
         // backend now active; the device needs a moment to settle first.
         // doRestart() comes from webShellRestartUi(), on the page only
         // together with the button.
         "if($('bm-rb'))$('bm-rb').addEventListener('click',doRestart);"
         "document.querySelectorAll('.btab[data-m]').forEach(b=>{"
         "b.addEventListener('click',()=>{"
         "const n=b.textContent;"
         "ask(M.swap.replace('%s',n)).then(ok=>{if(!ok)return;"
         "flash('bm-s',M.test,false);"
         "post('/api/backend/mode',b.dataset.m).then(r=>{"
         "if(!r.ok){flash('bm-s',WS.err,true,4000);return;}"
         "setTimeout(()=>location.reload(),1200);});});});});"

         "function load(){getJson('/api/settings').then(d=>{"
         "const c=$('os');if(!c)return;c.textContent='';"
         "if(!d){const e=document.createElement('p');e.className='hint';"
         "e.textContent=WS.err;c.appendChild(e);return;}"
         "if(!d.length){const e=document.createElement('p');e.className='hint';"
         "e.textContent=M.none;c.appendChild(e);return;}"
         "d.forEach(x=>c.appendChild(orow(x)));"
         "const m=document.createElement('span');m.className='msg';m.id='os-s';"
         "c.appendChild(m);});}"
         "load();");
  h += backendOnlineScript();
  h += F("</script>");
  return h;
}

// The registry as JSON, filtered to what belongs on screen right now: this
// backend, and applies(). Built by hand rather than with ArduinoJson - it is a
// flat list of short fields, and a document big enough to hold every info text
// would come off the same internal heap the rest of the firmware needs.
static String settingsJson() {
  String j;
  j.reserve(2400);
  j += '[';
  bool first = true;
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDesc &s = SETTINGS[i];
    // The backend options only: Spools & scale has a section of its own.
    if (s.section != SEC_BACKEND) continue;
    if (!settingVisible(s)) continue;
    if (!first) j += ',';
    first = false;

    // A row with a screen behind it that is not a plain choice is the device's
    // business: the screens carry create assistants and numeric pads.
    const bool device_only = (s.kind == SET_SUBMENU);

    char sub[64];
    settingSubtitle(s, sub, sizeof(sub));

    j += F("{\"id\":\"");   j += s.id;
    j += F("\",\"kind\":\"");
    j += device_only ? F("submenu") : (s.kind == SET_BOOL ? F("bool") : F("enum"));
    j += F("\",\"v\":");    j += String(settingGet(s));
    j += F(",\"name\":\"");  j += jsonEsc(T((StringID)s.str_name));
    j += F("\",\"sub\":\"");  j += jsonEsc(sub);
    j += F("\"");
    if (s.str_info) {
      j += F(",\"info\":\""); j += jsonEsc(T((StringID)s.str_info)); j += F("\"");
    }
    if (s.reload_page) j += F(",\"reload\":1");
    if (!device_only && s.opt_str && s.opt_count) {
      j += F(",\"opts\":[");
      for (uint8_t v = 0; v < s.opt_count; v++) {
        if (v) j += ',';
        j += F("\""); j += jsonEsc(T((StringID)s.opt_str[v])); j += F("\"");
      }
      j += ']';
      // Which of them cannot be picked right now, so the browser can offer the
      // choice and still refuse it - the same thing the device screen does by
      // leaving the row visible and inert.
      if (s.opt_ok) {
        j += F(",\"na\":[");
        bool f2 = true;
        for (uint8_t v = 0; v < s.opt_count; v++) {
          if (s.opt_ok(v)) continue;
          if (!f2) j += ',';
          f2 = false;
          j += String(v);
        }
        j += ']';
      }
    }
    j += '}';
  }
  j += ']';
  return j;
}

static void routes(WebServer &srv) {
  backendSetsRoutes(srv);
  backendOnlineRoutes(srv);

  webAppSyncRoutes(srv);
  // Switching the backend. Only the intent is recorded: this runs in the loop
  // task, already deep in the WebServer stack, and backendApplyMode() rebuilds
  // screens and makes requests of its own. appLoop() carries it out.
  srv.on("/api/backend/mode", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    const long m = srv.arg("plain").toInt();
    if (m < 0 || m > 2) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
    // On an online service the mode is Spoolman already; the local one is a change.
    if ((BackendMode)m == backendMode() && !backendProfileIsOnline()) {
      srv.send(200, "text/plain", backendName());
      return;
    }
    pending_backend_mode = (uint8_t)m;
    backend_mode_change_pending = true;
    logSDf("Web: backend -> %s", backendModeName((BackendMode)m));
    srv.send(200, "text/plain", backendModeName((BackendMode)m));
  });

  srv.on("/api/settings", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    srv.send(200, "application/json", settingsJson());
  });

  // "<id>=<value>", the same plain text body every other setting route on this
  // page takes. settingSet() is the only thing that writes an option, so this
  // cannot forget what a device callback does - it runs the same code.
  // Named after the settings page: the switches of its Spools & scale section
  // (page_config_scale.cpp) write here as well as the backend's own options.
  srv.on("/api/settings", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_SETTINGS))) return;
    String body = srv.arg("plain");
    const int eq = body.indexOf('=');
    if (eq <= 0) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }

    String id = body.substring(0, eq);
    id.trim();
    const SettingDesc *s = settingById(id.c_str());
    // Not visible means not settable: a value the scale is not offering right
    // now must not be reachable by guessing its id.
    if (!s || !settingVisible(*s) || s->kind == SET_SUBMENU) {
      srv.send(404, "text/plain", T(STR_W_ERROR));
      return;
    }
    const long v = body.substring(eq + 1).toInt();
    if (v < 0 || v > 255) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
    if (s->opt_ok && !s->opt_ok((uint8_t)v)) {
      srv.send(400, "text/plain", T(STR_W_ERROR));
      return;
    }

    settingSet(*s, (uint8_t)v);
    // The scale menu or More options, if open on the scale, shows it at once.
    web_settings_refresh_pending = true;
    logSDf("Web: %s -> %ld", s->id, v);
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // Whether an https backend's certificate is checked. Changes behaviour, so
  // the settings gate.
  srv.on("/api/tls", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    const bool on = srv.arg("plain") == "1";
    backendSetTlsInsecure(on);
    logSDf("Web: backend certificate check %s", on ? "off" : "on");
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // How long an https connection is kept open. Changes behaviour: settings.
  srv.on("/api/tlskeep", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    backendSetKeepMinutes((uint8_t)srv.arg("plain").toInt());
    logSDf("Web: https keep-alive %u min", (unsigned)backendKeepMinutes());
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // Address. Sanitised in backendSetHost(), which keeps an "https://" in
  // front: the request then goes out over TLS (services/backend_http.h).
  srv.on("/api/host", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    String host = srv.arg("plain");
    host.trim();
    char clean[64];
    if (backendCleanHost(host.c_str(), clean, sizeof(clean)) == 0) {
      srv.send(400, "text/plain", T(STR_W_HOST_EMPTY));
      return;
    }
    backendApplyHost(clean);
    logSDf("Web: %s host -> %s", backendName(), clean);

    // Answered with the result of an actual request rather than a bare
    // "saved": a typo here is only visible when something tries to use it.
    // The request runs on the web worker; the page asks GET /api/host for
    // the answer. Held in this handler it stood the loop still for four
    // seconds.
    if (webJobState() == WJS_DONE) webJobTake();   // somebody else's leftover
    if (webJobStart(WJ_HOST_TEST, nullptr, false)) {
      srv.send(202, "application/json", "{\"queued\":true}");
    } else {
      srv.send(200, "application/json",
               String("{\"queued\":false,\"msg\":\"") + jsonEsc(T(STR_W_HOST_SAVED_ONLY)) + "\"}");
    }
  });
  srv.on("/api/host", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    if (webJobState() == WJS_RUNNING && webJobKind() == WJ_HOST_TEST) {
      srv.send(202, "application/json", "{\"state\":\"running\"}");
      return;
    }
    if (webJobState() == WJS_DONE && webJobKind() == WJ_HOST_TEST) {
      const WebJobResult& r = webJobResult();
      // The reachability flag belongs to the loop task; the worker left it
      // alone and only brought the code.
      sm_reachable = r.ok;
      // BamBuddy with authentication answers the credential half of the test
      // with 401 or 403 while the key is missing or wrong. The server is there
      // then, and "not reachable" sent people looking for a network fault.
      const bool bb_auth = !r.ok && backendIsBamBuddy() && (r.code == 401 || r.code == 403);
      const bool no_key  = bb_auth && !bambuddyApiKey()[0];
      // The same for Spoolman behind a password, or a server speaking its API
      // with a key. Shown in red either way: nothing works until it is right.
      const bool sm_auth = !r.ok && backendMode() == BACKEND_SPOOLMAN &&
                           (r.code == 401 || r.code == 403);
      String msg = String((r.ok || bb_auth || sm_auth) ? T(STR_W_HOST_OK) : T(STR_W_HOST_FAIL))
                 + " - " + backendBaseUrl();
      if (no_key)       msg += String(" (") + T(STR_BB_KEY_MISSING) + ")";
      else if (bb_auth) msg += String(" (") + T(STR_BB_KEY_REJECTED) + ", HTTP " + String(r.code) + ")";
      else if (sm_auth) msg += String(" (") + T(spoolmanAuthActive() ? STR_SM_AUTH_REJECTED
                                                                      : STR_SM_AUTH_MISSING)
                             + ", HTTP " + String(r.code) + ")";
      else if (!r.ok)   msg += " (HTTP " + String(r.code) + ")";
      else if (r.refused) msg += String(" (") + T(serverRefusalTitleId(serverRefusalOf(r.refused)))
                               + ", HTTP " + String(r.refused) + ")";
      // A key that is simply not entered yet is the normal state halfway
      // through the setup, not a fault, so it is not shown in red.
      const bool bad = (!r.ok && !no_key) || r.refused;
      String j = String("{\"state\":\"done\",\"ok\":") + (r.ok ? "true" : "false") +
                 ",\"bad\":" + (bad ? "true" : "false") +
                 ",\"msg\":\"" + jsonEsc(msg.c_str()) + "\"}";
      webJobTake();
      srv.send(200, "application/json", j);
      return;
    }
    srv.send(200, "application/json", "{\"state\":\"idle\"}");
  });

  srv.on("/api/filaman/key", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    String key = srv.arg("plain");
    key.trim();
    if (key.length() < 8) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
    filamanSetApiKey(key.c_str());
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // An empty value is accepted and clears it, because an instance without
  // authentication needs none - unlike FilaMan, where a missing credential
  // is always a mistake.
  srv.on("/api/bambuddy/key", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    String key = srv.arg("plain");
    key.trim();
    if (key.length() > 0 && key.length() < 8) {
      srv.send(400, "text/plain", T(STR_W_ERROR));
      return;
    }
    bambuddySetApiKey(key.c_str());
    // Tested again right away, so the address line can stop saying the key is
    // missing. The page asks GET /api/host for the answer; if the worker is
    // busy there is simply no new one, and nothing to test without an address.
    if (strlen(backendBaseUrl()) > 7) {   // longer than "http://"
      if (webJobState() == WJS_DONE) webJobTake();
      webJobStart(WJ_HOST_TEST, nullptr, false);
    }
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // Body: kind, user and secret on three lines. The secret line starts with
  // "1" when a new one follows and is "0" to keep the stored one.
  srv.on("/api/spoolman/auth", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    const String body = srv.arg("plain");
    const int a = body.indexOf('\n');
    const int b = a < 0 ? -1 : body.indexOf('\n', a + 1);
    if (a < 0 || b < 0) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
    const int mode = body.substring(0, a).toInt();
    String user = body.substring(a + 1, b);
    String rest = body.substring(b + 1);
    user.trim();
    if (mode < SM_AUTH_NONE || mode > SM_AUTH_BASIC || rest.length() == 0) {
      srv.send(400, "text/plain", T(STR_W_ERROR));
      return;
    }
    String secret = rest.substring(1);
    secret.trim();
    // Refused whole rather than cut: a cut token fails at the server later,
    // with nothing to say why.
    if (!backendApplyAuth((uint8_t)mode, user.c_str(), rest[0] == '1' ? secret.c_str() : nullptr)) {
      char msg[160];
      snprintf(msg, sizeof(msg), T(STR_W_SM_SECRET_LONG), (unsigned)SM_SECRET_MAX_LEN);
      srv.send(400, "text/plain", msg);
      return;
    }
    // What the server can do may look different with access than without.
    backendInvalidateExtraFieldCache();
    if (strlen(backendBaseUrl()) > 7) {   // longer than "http://"
      if (webJobState() == WJS_DONE) webJobTake();
      webJobStart(WJ_HOST_TEST, nullptr, false);
    }
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  // Body: the address, then the key on a second line - "1" and a new one, or
  // "0" to keep the stored one. An empty address switches the source off.
  srv.on("/api/ams-source", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    const String body = srv.arg("plain");
    const int nl = body.indexOf('\n');
    if (nl < 0 || nl + 1 >= (int)body.length()) {
      srv.send(400, "text/plain", T(STR_W_ERROR));
      return;
    }
    String host = body.substring(0, nl);
    host.trim();
    const bool new_key = body[nl + 1] == '1';
    String key = body.substring(nl + 2);
    key.trim();
    // Same rule as the online cards: a key goes only to the address it was
    // entered for, so a new address asks for it again instead of saving.
    if (!new_key && amsSourceHostNeedsKey(host.c_str())) {
      srv.send(400, "text/plain", T(STR_W_ONLINE_REKEY));
      return;
    }
    if (!backendApplyAmsSource(host.c_str(), new_key ? key.c_str() : nullptr)) {
      srv.send(400, "text/plain", T(STR_W_ERROR));
      return;
    }
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });

  srv.on("/api/filaman/register", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_BACKEND))) return;
    String code = srv.arg("plain");
    code.trim();
    code.toUpperCase();   // codes are shown uppercase in the FilaMan admin
    if (code.length() < 4) { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
    if (strlen(backendBaseUrl()) <= 7) {
      srv.send(400, "text/plain", T(STR_W_HOST_EMPTY));
      return;
    }

    char token[80] = "";
    char errmsg[96] = "";
    int rc = filamanRegisterDevice(backendBaseUrl(), code.c_str(),
                                   token, sizeof(token), errmsg, sizeof(errmsg));
    if (rc != 200 || !token[0]) {
      // Always name the URL that was actually contacted. A missing port
      // silently sends the request to whatever runs on port 80, and the
      // answer then looks like a FilaMan problem when it is not.
      String msg = String("HTTP ") + rc + " - " + backendBaseUrl()
                 + "/api/v1/devices/register";
      if (errmsg[0]) msg += String(" - ") + errmsg;
      srv.send(200, "text/plain", msg);
      return;
    }
    filamanSetDeviceToken(token);
    srv.send(200, "text/plain", T(STR_W_SAVED));
  });
}

extern const WebPage PAGE_BACKEND;
const WebPage PAGE_BACKEND = {
  "/backend", label, GATE_CONFIG, nullptr,
  body, routes
};
