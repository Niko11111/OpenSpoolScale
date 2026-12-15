// The settings page's section Spools & scale: the rows of the settings table's
// section SEC_SCALE (services/settings_registry.cpp) in the table's order, so
// the browser shows what the device's screen of that name shows, where it
// shows it. A switch writes through /api/settings like the backend options; a
// row with a screen of its own on the device gets what the browser can offer
// instead - the tag settings folded out, the bag as a number, the last used
// mode as a choice - or says that it is set at the scale. A row the device
// alone shows (SIDES_DEVICE: drying, which has a tab of its own) is left out.
#include "web/pages/page_config_scale.h"

#include <Arduino.h>
#include <WebServer.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "hardware/scale_state.h"
#include "hardware/sd_logger.h"
#include "services/backend.h"
#include "services/empty_spool.h"
#include "services/empty_spool_rules.h"
#include "services/prefs_store.h"
#include "services/settings_registry.h"
#include "services/tag_read_mode.h"
#include "services/user_options.h"
#include "web/pages/page_tags_opts.h"
#include "web/web_access.h"
#include "web/web_shell.h"
// Last on purpose: T() is a macro and ArduinoJson uses T as a template
// parameter, so lang.h has to come after anything that pulls it in.
#include "lang.h"

// ---- Row parts -----------------------------------------------------------

// Marks what belongs to one row, so the script can find it again after a save
// (scRows in configScaleScript): its id, and hidden while the row does not
// apply - a row the scale switch takes away comes back without a reload.
static void rowMark(String& h, const SettingDesc& s) {
  h += F(" data-row='");
  h += s.id;
  h += '\'';
  if (!settingVisible(s)) h += F(" hidden");
}

// The left half of a row - its name and the line under it - and the opening
// of the right half, where the control goes. `cls` adds .w, which lets a wide
// control take a line of its own on a phone. A summary is marked on its
// <details> (foldRow), which has to go with it. The line under the name is
// always there, hidden while empty, so a save can fill it.
static void rowStart(String& h, const char* tag, const char* cls, const SettingDesc& s, const char* sub) {
  h += '<'; h += tag; h += F(" class='orow");
  if (cls) { h += ' '; h += cls; }
  h += '\'';
  if (strcmp(tag, "summary") != 0) rowMark(h, s);
  h += F("><div class='ol'><span class='on'>");
  h += htmlEsc(T((StringID)s.str_name));
  h += F("</span><span class='os'");
  if (!sub || !sub[0]) h += F(" hidden");
  h += '>';
  if (sub) h += htmlEsc(sub);
  h += F("</span></div><div class='ov'>");
}

static void rowEnd(String& h, const char* tag) { h += F("</div></"); h += tag; h += '>'; }

// The device's help circle as a button; the text folds open under the row
// (helpText), the way the backend options do it.
static void helpButton(String& h, const SettingDesc& s) {
  if (!s.str_info) return;
  h += F("<button class='quiet oq' type='button' data-oi='oi-");
  h += s.id;
  h += F("'>?</button>");
}

static void helpText(String& h, const SettingDesc& s) {
  if (!s.str_info) return;
  h += F("<p class='oi' id='oi-");
  h += s.id;
  h += '\'';
  rowMark(h, s);
  h += '>';
  h += htmlEsc(T((StringID)s.str_info));
  h += F("</p>");
}

static void switchInput(String& h, const char* attr, bool on) {
  h += F("<label class='switch'><input type='checkbox' ");
  h += attr;
  if (on) h += F(" checked");
  h += F("><i></i></label>");
}

// ---- Rows ----------------------------------------------------------------

// A plain switch of the table, written through /api/settings. Row and help
// text sit side by side in the card, unwrapped, so .orow:last-child finds
// only the card's true last row and every other row keeps its rule.
static void boolRow(String& h, const SettingDesc& s, const char* sub) {
  rowStart(h, "div", nullptr, s, sub);
  helpButton(h, s);
  switchInput(h, (String("data-set='") + s.id + "'").c_str(), settingGet(s) != 0);
  rowEnd(h, "div");
  helpText(h, s);
}

// The scale switch keeps its own route and the restart button beside it: the
// home screen reads it once while it is built, so it takes a restart to show.
// Marked wide (.w): beside the switch and the button the long hint would
// shrink to a few words a line on a phone.
static void scaleFittedRow(String& h, const SettingDesc& s, const char* sub) {
  rowStart(h, "div", "w", s, sub);
  helpButton(h, s);
  switchInput(h, "id='sf'", g_scale_fitted);
  h += F("<button class='quiet' id='sf-rb' type='button' data-ic='pw'>");
  h += T(STR_W_RESTART);
  h += F("</button>");
  rowEnd(h, "div");
  // The answer line of the switch's own script (bindSwitch in page_config.cpp).
  h += F("<span class='msg' id='sf-s'></span>");
  helpText(h, s);
}

// One foreign tag family: automatic, on or off (services/tag_read_rules.h),
// and whether a tag of it has opened on this scale, which is what moves
// automatic to the full path. Its route is /api/creality or /api/snapmaker
// (page_config.cpp).
static void tagReadMode(String& h, const char* id, TagReadFamily family, int label, int hint) {
  static const int OPTION_LABELS[] = {STR_W_TAGRD_AUTO, STR_W_TAGRD_ON, STR_W_TAGRD_OFF};
  const TagReadMode mode = tagReadModeOf(family);
  h += F("<div class='field'><label for='");
  h += id;
  h += F("'>");
  h += T(label);
  h += F("</label><select id='");
  h += id;
  h += F("'>");
  for (uint8_t m = TAG_READ_AUTO; m <= TAG_READ_OFF; m++) {
    h += F("<option value='");
    h += String((unsigned)m);
    h += m == mode ? F("' selected>") : F("'>");
    h += T(OPTION_LABELS[m]);
    h += F("</option>");
  }
  h += F("</select><span class='hint'>");
  h += T(hint);
  h += ' ';
  h += T(tagReadSeen(family) ? STR_W_TAGRD_SEEN : STR_W_TAGRD_UNSEEN);
  h += F("</span><span class='msg' id='");
  h += id;
  h += F("-s'></span></div>");
}

// A row whose screen on the device the browser shows folded in: the summary
// row stays the row, the settings open under it. Closed at first, like the
// device's row, which shows the summary and leads on.
static void foldRow(String& h, const SettingDesc& s, const char* sub) {
  h += F("<details class='fold'");
  rowMark(h, s);
  h += '>';
  rowStart(h, "summary", nullptr, s, sub);
  rowEnd(h, "summary");
  h += F("<div class='foldb'>");
  if (s.opens == OPEN_TAG_WRITE) {
    tagOptsBody(h);
  } else {
    // The device's names and order (tag_settings_screen.cpp): Creality first.
    tagReadMode(h, "cr", TAG_READ_CREALITY, STR_TR_ROW_CREALITY, STR_W_CREALITY_HINT);
    tagReadMode(h, "sn", TAG_READ_SNAPMAKER, STR_TR_ROW_SNAPMAKER, STR_W_SNAPMAKER_HINT);
  }
  h += F("</div></details>");
}

// Two sources for the last used date; the first is named after what keeps it
// in this backend, as on the device (last_used_screen.cpp).
static void lastUsedRow(String& h, const SettingDesc& s, const char* sub) {
  const int first = backendIsFilaMan()  ? STR_LASTUSED_OPT_FILAMAN
                  : backendIsBamBuddy() ? STR_LASTUSED_OPT_BAMBUDDY
                                        : STR_LASTUSED_OPT_OSM;
  rowStart(h, "div", "w", s, sub);
  h += F("<select id='lu'><option value='0'");
  if (last_used_mode == 0) h += F(" selected");
  h += '>';
  h += T(first);
  h += F("</option><option value='1'");
  if (last_used_mode == 1) h += F(" selected");
  h += '>';
  h += T(STR_LASTUSED_OPT_WEIGHED);
  h += F("</option></select>");
  rowEnd(h, "div");
}

static void bagRow(String& h, const SettingDesc& s, const char* sub) {
  rowStart(h, "div", "w", s, sub);
  h += F("<input id='bg' type='number' min='0' max='");
  h += String((int)BAG_MAX_G - 1);
  h += F("' step='1' style='width:84px' value='");
  h += String((int)lroundf(bag_weight_g));
  h += F("'><span class='hint'>g</span><button class='quiet' id='bg-b' type='button' data-ic='ok'>");
  h += T(STR_W_SAVE);
  h += F("</button>");
  rowEnd(h, "div");
}

static void emptyThresholdRow(String& h, const SettingDesc& s, const char* sub) {
  rowStart(h, "div", "w", s, sub);
  h += F("<input id='et' type='number' min='0' max='");
  h += String((int)EMPTY_SPOOL_THRESHOLD_MAX_G);
  h += F("' step='1' style='width:84px' value='");
  h += String((int)lroundf(g_empty_spool_threshold_g));
  h += F("'><span class='hint'>g</span><button class='quiet' id='et-b' type='button' data-ic='ok'>");
  h += T(STR_W_SAVE);
  h += F("</button>");
  rowEnd(h, "div");
}

// Calibrating needs a weight on the pad; its reset asks at the scale.
static void deviceRow(String& h, const SettingDesc& s, const char* sub) {
  rowStart(h, "div", nullptr, s, sub);
  h += F("<span class='od'>");
  h += T(STR_W_ON_DEVICE);
  h += F("</span>");
  rowEnd(h, "div");
}

// The line under a row's name: the device's subtitle, except on the two rows
// whose browser control needs a sentence of its own. `buf` holds the
// subtitle; a fixed sentence comes back as itself.
static const char* rowSub(const SettingDesc& s, char* buf, size_t n) {
  if (s.opens == OPEN_SCALE_FITTED) return T(STR_W_SCALE_FITTED_HINT);
  if (s.opens == OPEN_BAG)          return T(STR_BAG_DESC);
  settingSubtitle(s, buf, n);
  return buf;
}

static void scaleRow(String& h, const SettingDesc& s) {
  char buf[64];
  const char* sub = rowSub(s, buf, sizeof(buf));
  switch (s.opens) {
    case OPEN_SCALE_FITTED: scaleFittedRow(h, s, sub); return;
    case OPEN_TAG_WRITE:
    case OPEN_TAG_READ:     foldRow(h, s, sub); return;
    case OPEN_LAST_USED:    lastUsedRow(h, s, sub); return;
    case OPEN_BAG:          bagRow(h, s, sub); return;
    case OPEN_EMPTY_THRESHOLD: emptyThresholdRow(h, s, sub); return;
    default: break;
  }
  if (s.kind == SET_BOOL) boolRow(h, s, sub);
  else                    deviceRow(h, s, sub);
}

// Whether a row of the table belongs in this card at all. One that does not
// apply right now is still built, hidden (rowMark), so it can come back.
static bool inCard(const SettingDesc& s) {
  return s.section == SEC_SCALE && s.sides != SIDES_DEVICE;
}

void configScaleCard(String& h) {
  h += F("<div class='card wide'>");
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    if (inCard(SETTINGS[i])) scaleRow(h, SETTINGS[i]);
  }
  h += F("<span class='msg' id='sc-s'></span></div>");
}

// $, post, getJson and flash come from /app.js, WS from webShellJsStrings(),
// which the settings page's own script brings. The switch already shows what
// the user asked for, so a failure puts it back.
// scRows() reads every row's line and whether it applies after a save, here
// and from the tag settings and the scale switch (page_config.cpp,
// page_tags_opts.cpp): a fold's summary and the load cell rows follow without
// a reload. Global for that reason.
void configScaleScript(String& h) {
  h += F("<script>window.scRows=function(){getJson('/api/scalerows').then(rs=>{if(!rs)return;"
         "rs.forEach(r=>{document.querySelectorAll('[data-row='+r.id+']').forEach(e=>{e.hidden=!r.on;});"
         "const os=document.querySelector('[data-row='+r.id+'] .os');"
         "if(os){os.textContent=r.sub;os.hidden=!r.sub;}});});};"
         "(function(){"
         "document.querySelectorAll('[data-set]').forEach(c=>{c.addEventListener('change',()=>{"
         "const want=c.checked;"
         "post('/api/settings',c.dataset.set+'='+(want?1:0)).then(r=>{if(!r.ok)c.checked=!want;else scRows();"
         "flash('sc-s',r.ok?WS.ok:WS.err,!r.ok,4000);});});});"
         "document.querySelectorAll('.oq[data-oi]').forEach(b=>{b.addEventListener('click',()=>{"
         "const p=$(b.dataset.oi);if(p)p.classList.toggle('open');});});"
         "const lu=$('lu');if(lu){let was=lu.value;lu.addEventListener('change',()=>{"
         "const want=lu.value;post('/api/lumode',want).then(r=>{if(r.ok){was=want;scRows();}else lu.value=was;"
         "flash('sc-s',r.ok?WS.ok:WS.err,!r.ok,4000);});});}"
         // The scale answers with the grams it kept, which is what the field
         // shows afterwards; a refusal says why.
         "const bb=$('bg-b');if(bb)bb.addEventListener('click',()=>{"
         "post('/api/bag',$('bg').value).then(r=>{if(r.ok&&r.json)$('bg').value=r.json.g;if(r.ok)scRows();"
         "flash('sc-s',r.ok?WS.ok:(r.text||WS.err),!r.ok,4000);});});"
         // The empty threshold is the same shape as the bag: whole grams, and
         // the scale answers with the grams it kept.
         "const et=$('et-b');if(et)et.addEventListener('click',()=>{"
         "post('/api/empty_threshold',$('et').value).then(r=>{if(r.ok&&r.json)$('et').value=r.json.g;if(r.ok)scRows();"
         "flash('sc-s',r.ok?WS.ok:(r.text||WS.err),!r.ok,4000);});});"
         "})();</script>");
}

// ---- Routes --------------------------------------------------------------

// Whole grams below BAG_MAX_G, 0 for no bag, as on the device's pad
// (ui/bag_screen.cpp). A value that crosses 0 swaps the main screen's weight
// zone between its layouts, from the loop, and an open scale menu or Last
// used screen shows the new value (web_settings_refresh_pending).
// Only a number the whole body is counts: toFloat() would read "abc" as 0,
// which clears the bag, and "nan" as NaN, which passes both bounds and
// would reach NVS and every net weight.
static void postBag(WebServer& srv) {
  const String arg = srv.arg("plain");
  char* end = nullptr;
  const float w = roundf(strtof(arg.c_str(), &end));
  const bool whole = arg.length() > 0 && end && *end == '\0';
  if (!whole || !isfinite(w) || w < 0.0f || w >= BAG_MAX_G) {
    srv.send(400, "text/plain", T(STR_BAG_INVALID));
    return;
  }
  const bool had_bag = bagInUse();
  saveBagWeight(w);
  if (had_bag != bagInUse()) live_zone_rebuild_pending = true;
  web_settings_refresh_pending = true;
  logSDf("Web: bag weight -> %.0f g", w);
  srv.send(200, "application/json", String("{\"g\":") + String((int)w) + "}");
}

// The empty threshold, whole grams below EMPTY_SPOOL_THRESHOLD_MAX_G, as on
// the device's pad (ui/empty_threshold_screen.cpp). Same whole-body check as
// the bag: toFloat() would read "abc" as 0 and "nan" as NaN, which passes the
// bounds.
static void postEmptyThreshold(WebServer& srv) {
  const String arg = srv.arg("plain");
  char* end = nullptr;
  const float w = roundf(strtof(arg.c_str(), &end));
  const bool whole = arg.length() > 0 && end && *end == '\0';
  if (!whole || !isfinite(w) || w < 0.0f || w > EMPTY_SPOOL_THRESHOLD_MAX_G) {
    srv.send(400, "text/plain", T(STR_BAG_INVALID));
    return;
  }
  emptySpoolThresholdSet(w);
  web_settings_refresh_pending = true;
  logSDf("Web: empty threshold -> %.0f g", w);
  srv.send(200, "application/json", String("{\"g\":") + String((int)w) + "}");
}

// 0 the backend's own date (or OpenSpoolMan's), 1 the last weighing. The main
// screen's caption follows from the loop.
static void postLastUsed(WebServer& srv) {
  const String arg = srv.arg("plain");
  if (arg != "0" && arg != "1") { srv.send(400, "text/plain", T(STR_W_ERROR)); return; }
  last_used_mode = (uint8_t)arg.toInt();
  prefsPutUChar("lu_mode", last_used_mode);
  lu_caption_pending = true;
  web_settings_refresh_pending = true;
  logSDf("Web: last used mode -> %u", (unsigned)last_used_mode);
  srv.send(200, "text/plain", T(STR_W_SAVED));
}

// Every row of the card: its id, whether it applies right now and the line
// under its name, read by scRows() after a save. Built by hand like
// settingsJson() (page_backend.cpp): a dozen short fields.
static String scaleRowsJson() {
  String j;
  j.reserve(1024);
  j += '[';
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDesc& s = SETTINGS[i];
    if (!inCard(s)) continue;
    char buf[64];
    if (j.length() > 1) j += ',';
    j += F("{\"id\":\"");  j += s.id;
    j += F("\",\"on\":");   j += settingVisible(s) ? '1' : '0';
    j += F(",\"sub\":\""); j += jsonEsc(rowSub(s, buf, sizeof(buf)));
    j += F("\"}");
  }
  j += ']';
  return j;
}

// The settings gate, like every other route of this page: they change what
// the scale does or read it back, none writes a tag or firmware.
void configScaleRoutes(WebServer& srv) {
  srv.on("/api/scalerows", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_SETTINGS))) return;
    srv.send(200, "application/json", scaleRowsJson());
  });
  srv.on("/api/bag", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_SETTINGS))) return;
    postBag(srv);
  });
  srv.on("/api/empty_threshold", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_SETTINGS))) return;
    postEmptyThreshold(srv);
  });
  srv.on("/api/lumode", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, T(STR_W_NAV_SETTINGS))) return;
    postLastUsed(srv);
  });
}
