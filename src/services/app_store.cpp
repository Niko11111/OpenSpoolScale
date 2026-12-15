#include "services/app_store.h"

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <algorithm>
#include <map>
#include <vector>
#include <string.h>
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "hardware/sd_logger.h"

// ============================================================
//  Layout in flash (the label "spiffs" partition, mounted by LittleFS)
//
//    /inv/s<id>   one Spoolman-shaped spool, as the app sent it, plus "_rev"
//    /inv/meta    {"seq":N,"rev":N,"loc":[...],"dirty":{"<id>":seq,...}}
//
//  One file per spool keeps a weighing at one small write, and a list is
//  assembled the way the other backends deliver theirs: as one document.
// ============================================================

#define INV_DIR   "/inv"
#define INV_META  "/inv/meta"

static SemaphoreHandle_t s_mux       = nullptr;
static bool              s_ready     = false;
static uint32_t          s_seq       = 0;   // counts changes made on the scale
static uint32_t          s_rev       = 0;   // counts snapshots; marks files of the current one
static uint32_t          s_synced_ms = 0;
static std::map<int, uint32_t> s_dirty;     // spool id -> seq of its last change
static std::vector<String>     s_loc;       // location names, as the app listed them

bool appStoreUrl(const char* url) {
  return url && strncmp(url, "app://", 6) == 0;
}

// ---- locking -------------------------------------------------

namespace {
struct Guard {
  bool held = false;
  Guard() {
    if (!s_mux) return;
    held = xSemaphoreTake(s_mux, pdMS_TO_TICKS(4000)) == pdTRUE;
  }
  ~Guard() { if (held) xSemaphoreGive(s_mux); }
};
}  // namespace

// ---- files ---------------------------------------------------

static String spoolPath(int id) { return String(INV_DIR "/s") + id; }

static bool loadSpool(int id, JsonDocument& d, JsonVariantConst filter = JsonVariantConst()) {
  File f = LittleFS.open(spoolPath(id), "r");
  if (!f) return false;
  DeserializationError err = filter.isNull()
      ? deserializeJson(d, f)
      : deserializeJson(d, f, DeserializationOption::Filter(filter));
  f.close();
  return !err;
}

static bool saveSpool(int id, JsonDocument& d) {
  File f = LittleFS.open(spoolPath(id), "w");
  if (!f) return false;
  const size_t n = serializeJson(d, f);
  f.close();
  return n > 0;
}

static void listIds(std::vector<int>& ids) {
  ids.clear();
  File dir = LittleFS.open(INV_DIR);
  if (!dir || !dir.isDirectory()) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    const char* n = f.name();
    const char* slash = strrchr(n, '/');
    if (slash) n = slash + 1;
    if (n[0] != 's') continue;
    const int id = atoi(n + 1);
    if (id > 0) ids.push_back(id);
  }
}

static void saveMeta() {
  JsonDocument d;
  d["seq"] = s_seq;
  d["rev"] = s_rev;
  JsonArray loc = d["loc"].to<JsonArray>();
  for (const String& l : s_loc) loc.add(l);
  JsonObject dirty = d["dirty"].to<JsonObject>();
  for (const auto& kv : s_dirty) dirty[String(kv.first)] = kv.second;
  File f = LittleFS.open(INV_META, "w");
  if (!f) return;
  serializeJson(d, f);
  f.close();
}

static void loadMeta() {
  s_seq = 0; s_rev = 0;
  s_dirty.clear();
  s_loc.clear();
  File f = LittleFS.open(INV_META, "r");
  if (!f) return;
  JsonDocument d;
  const DeserializationError err = deserializeJson(d, f);
  f.close();
  if (err) return;
  s_seq = d["seq"] | 0u;
  s_rev = d["rev"] | 0u;
  for (JsonVariantConst l : d["loc"].as<JsonArrayConst>())
    if (l.is<const char*>()) s_loc.push_back(String(l.as<const char*>()));
  for (JsonPairConst kv : d["dirty"].as<JsonObjectConst>())
    s_dirty[atoi(kv.key().c_str())] = kv.value().as<uint32_t>();
}

bool appStoreInit() {
  if (s_ready) return true;
  if (!s_mux) s_mux = xSemaphoreCreateMutex();
  // formatOnFail: the partition is unused until now, so a first mount has
  // nothing to lose and has to be formatted anyway.
  if (!LittleFS.begin(true, "/lfs", 8, "spiffs")) {
    logSDf("AppStore: mounting the data partition failed");
    return false;
  }
  if (!LittleFS.exists(INV_DIR)) LittleFS.mkdir(INV_DIR);
  loadMeta();
  s_ready = true;
  logSDf("AppStore: ready, %u unconfirmed changes", (unsigned)s_dirty.size());
  return true;
}

// ---- small helpers -------------------------------------------

// Uppercase hex only: "04:a1-b2" and "04A1B2" are the same tag.
static String normUid(const char* in) {
  String out;
  for (; in && *in; in++) {
    const char c = *in;
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) out += c;
    else if (c >= 'a' && c <= 'f') out += (char)(c - 32);
  }
  return out;
}

static String percentDecode(const String& s) {
  String out;
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '%' && i + 2 < s.length() && isxdigit(s[i + 1]) && isxdigit(s[i + 2])) {
      char hex[3] = { s[i + 1], s[i + 2], 0 };
      out += (char)strtol(hex, nullptr, 16);
      i += 2;
    } else if (c == '+') {
      out += ' ';
    } else {
      out += c;
    }
  }
  return out;
}

static bool queryParam(const String& query, const char* key, String* out) {
  const String k = String(key) + "=";
  int pos = 0;
  while (pos <= (int)query.length()) {
    int amp = query.indexOf('&', pos);
    if (amp < 0) amp = query.length();
    const String pair = query.substring(pos, amp);
    if (pair.startsWith(k)) {
      if (out) *out = percentDecode(pair.substring(k.length()));
      return true;
    }
    pos = amp + 1;
  }
  return false;
}

static bool nowIso(char* out, size_t n) {
  const time_t t = time(nullptr);
  if (t < 1700000000) return false;   // the clock has not been set yet
  struct tm tmv;
  gmtime_r(&t, &tmv);
  strftime(out, n, "%Y-%m-%dT%H:%M:%SZ", &tmv);
  return true;
}

static void markDirty(int id) {
  s_dirty[id] = ++s_seq;
  saveMeta();
}

static void addLocation(const char* name) {
  if (!name || !name[0]) return;
  for (const String& l : s_loc) if (l == name) return;
  s_loc.push_back(String(name));
}

// What a spool's empty weight is: its own, else the filament's, else the
// vendor's, else nothing.
static float emptyWeightOf(JsonVariantConst sp) {
  float w = sp["spool_weight"] | -1.0f;
  if (w >= 0) return w;
  w = sp["filament"]["spool_weight"] | -1.0f;
  if (w >= 0) return w;
  w = sp["filament"]["vendor"]["empty_spool_weight"] | -1.0f;
  return w >= 0 ? w : 0.0f;
}

static bool spoolHasTag(JsonVariantConst sp, const String& norm) {
  for (JsonVariantConst t : sp["tags"].as<JsonArrayConst>())
    if (normUid(t["uid"] | "") == norm) return true;
  return false;
}

// Which spool holds this tag; 0 for none. `except` is left out of the search.
static int tagOwner(const String& norm, int except) {
  std::vector<int> ids;
  listIds(ids);
  JsonDocument filter;
  filter["tags"][0]["uid"] = true;
  for (int id : ids) {
    if (id == except) continue;
    JsonDocument d;
    if (loadSpool(id, d, filter) && spoolHasTag(d, norm)) return id;
  }
  return 0;
}

static void stripPrivate(JsonDocument& d) { d.remove("_rev"); }

// ---- the emulated routes -------------------------------------

static int answerSpool(int id, JsonDocument* answer, JsonDocument* filter) {
  JsonDocument d;
  if (!loadSpool(id, d, filter ? JsonVariantConst(*filter) : JsonVariantConst())) return 404;
  stripPrivate(d);
  if (answer) answer->set(d);
  return 200;
}

static int listSpools(const String& query, JsonDocument* answer, int* total,
                      JsonDocument* filter) {
  String v;
  const bool allow_archived = queryParam(query, "allow_archived", &v) && v == "true";
  int limit = 0;
  if (queryParam(query, "limit", &v)) limit = v.toInt();
  const bool newest_first = queryParam(query, "sort", &v) && v.startsWith("id:desc");
  String tag;
  const bool by_tag = queryParam(query, "tag", &tag);
  const String norm = by_tag ? normUid(tag.c_str()) : String();
  if (by_tag && norm.length() == 0) { if (answer) answer->to<JsonArray>(); if (total) *total = 0; return 200; }

  std::vector<int> ids;
  listIds(ids);
  std::sort(ids.begin(), ids.end());
  if (newest_first) std::reverse(ids.begin(), ids.end());

  // The filter a caller gives for a list describes one element of it.
  JsonVariantConst element;
  if (filter) element = filter->is<JsonArray>() ? JsonVariantConst((*filter)[0]) : JsonVariantConst(*filter);

  // Archived and tag tests need their own fields even when the caller's
  // filter leaves them out, so they are read with a small filter of their own.
  JsonDocument gate;
  gate["archived"] = true;
  gate["tags"][0]["uid"] = true;

  JsonArray out = answer ? answer->to<JsonArray>() : JsonArray();
  int matched = 0;
  for (int id : ids) {
    JsonDocument g;
    if (!loadSpool(id, g, gate)) continue;
    if (!allow_archived && (g["archived"] | false)) continue;
    if (by_tag && !spoolHasTag(g, norm)) continue;
    matched++;
    if (limit > 0 && (int)out.size() >= limit) continue;   // still counted
    if (!answer) continue;
    JsonDocument d;
    if (!loadSpool(id, d, element)) continue;
    d.remove("_rev");
    out.add(d.as<JsonVariantConst>());
  }
  if (total) *total = matched;
  return 200;
}

// PATCH /spool/{id}: the fields the scale and the app agree on.
static int patchSpool(int id, JsonVariantConst in, JsonDocument* answer) {
  JsonDocument d;
  if (!loadSpool(id, d)) return 404;

  if (in["remaining_weight"].is<float>() || in["remaining_weight"].is<int>()) {
    const float r = in["remaining_weight"].as<float>();
    d["remaining_weight"] = r;
    const float init = d["initial_weight"] | 0.0f;
    if (init > 0) d["used_weight"] = init > r ? init - r : 0.0f;
  }
  if (in["initial_weight"].is<float>() || in["initial_weight"].is<int>())
    d["initial_weight"] = in["initial_weight"].as<float>();
  if (in["spool_weight"].is<float>() || in["spool_weight"].is<int>())
    d["spool_weight"] = in["spool_weight"].as<float>();
  if (in["price"].is<float>() || in["price"].is<int>())
    d["price"] = in["price"].as<float>();
  if (in["archived"].is<bool>())
    d["archived"] = in["archived"].as<bool>();
  if (in["last_used"].is<const char*>()) {
    d["last_used"] = in["last_used"].as<const char*>();
    if (!d["first_used"].is<const char*>()) d["first_used"] = in["last_used"].as<const char*>();
  }
  if (in["location"].is<const char*>()) {
    d["location"] = in["location"].as<const char*>();
    addLocation(in["location"].as<const char*>());
  } else if (in["location"].isNull() && in.as<JsonObjectConst>().containsKey("location")) {
    d.remove("location");
  }
  // Spoolman merges extra per key, and so does this.
  for (JsonPairConst kv : in["extra"].as<JsonObjectConst>())
    d["extra"][kv.key().c_str()] = kv.value();

  if (!saveSpool(id, d)) return 507;
  markDirty(id);
  stripPrivate(d);
  if (answer) answer->set(d);
  return 200;
}

// PUT /spool/{id}/measure: the gross weight on the pad becomes the remaining
// weight. Clamped at empty; a reading above the initial weight raises it.
static int measureSpool(int id, JsonVariantConst in, JsonDocument* answer) {
  if (!in["weight"].is<float>() && !in["weight"].is<int>()) return 422;
  JsonDocument d;
  if (!loadSpool(id, d)) return 404;

  const float gross = in["weight"].as<float>();
  float remaining = gross - emptyWeightOf(d);
  if (remaining < 0) remaining = 0;
  d["remaining_weight"] = remaining;
  float init = d["initial_weight"] | 0.0f;
  if (remaining > init) { init = remaining; d["initial_weight"] = init; }
  d["used_weight"] = init - remaining;

  char iso[24];
  if (nowIso(iso, sizeof(iso))) {
    d["last_used"] = iso;
    if (!d["first_used"].is<const char*>()) d["first_used"] = iso;
  }
  if (!saveSpool(id, d)) return 507;
  markDirty(id);
  stripPrivate(d);
  if (answer) answer->set(d);
  return 200;
}

static int linkTag(int id, JsonVariantConst in, JsonDocument* answer) {
  const String norm = normUid(in["uid"] | "");
  if (norm.length() == 0) return 422;
  JsonDocument d;
  if (!loadSpool(id, d)) return 404;
  if (spoolHasTag(d, norm)) { if (answer) answer->set(d); return 200; }

  const int owner = tagOwner(norm, id);
  if (owner) {
    if (answer) (*answer)["spool_id"] = owner;
    return 409;
  }
  JsonObject t = d["tags"].add<JsonObject>();
  t["uid"] = norm;
  if (in["format"].is<const char*>()) t["format"] = in["format"].as<const char*>();
  if (!saveSpool(id, d)) return 507;
  markDirty(id);
  stripPrivate(d);
  if (answer) answer->set(d);
  return 201;
}

static int unlinkTag(int id, const String& uid_raw) {
  const String norm = normUid(uid_raw.c_str());
  JsonDocument d;
  if (!loadSpool(id, d)) return 404;
  JsonArray tags = d["tags"].as<JsonArray>();
  bool found = false;
  for (size_t i = 0; i < tags.size(); i++) {
    if (normUid(tags[i]["uid"] | "") == norm) { tags.remove(i); found = true; break; }
  }
  if (!found) return 404;
  if (!saveSpool(id, d)) return 507;
  markDirty(id);
  return 204;
}

// POST /tag/scan: answers like the real thing - the spool that holds the tag,
// whole, or a null match. The scale has no browser to tell, so nothing is
// announced anywhere.
static int scanTag(JsonVariantConst in, JsonDocument* answer) {
  const String norm = normUid(in["uid"] | "");
  if (norm.length() == 0) return 422;
  const int id = tagOwner(norm, 0);
  if (!answer) return 200;
  (*answer)["uid"] = norm;
  if (!id) { (*answer)["matched_spool_id"] = nullptr; return 200; }
  (*answer)["matched_spool_id"] = id;
  JsonDocument d;
  if (loadSpool(id, d)) { stripPrivate(d); (*answer)["spool"] = d; }
  return 200;
}

int appStoreRequest(const char* method, const char* path_in, const char* body,
                    JsonDocument* answer, JsonDocument* filter) {
  if (!appStoreInit()) return 503;
  Guard g;
  if (!g.held) return 503;

  String path = path_in ? path_in : "";
  String query;
  const int q = path.indexOf('?');
  if (q >= 0) { query = path.substring(q + 1); path = path.substring(0, q); }
  if (!path.startsWith("/api/v1/")) return 404;
  path = path.substring(8);   // after "/api/v1/"

  const String m = method ? method : "GET";
  JsonDocument in;
  if (body && body[0]) {
    if (deserializeJson(in, body)) return 400;
  }

  // -- no id in the path
  if (path == "health" && m == "GET") {
    if (answer) (*answer)["status"] = "healthy";
    return 200;
  }
  if (path == "info" && m == "GET") {
    if (answer) { (*answer)["version"] = "app"; (*answer)["app_inventory"] = true; }
    return 200;
  }
  // 200 with an empty list is how a server says it knows native tags.
  if (path == "tag/reader" && m == "GET") { if (answer) answer->to<JsonArray>(); return 200; }
  if (path == "tag/scan" && m == "POST") return scanTag(in, answer);
  if (path == "location" && m == "GET") {
    if (answer) {
      JsonArray a = answer->to<JsonArray>();
      for (const String& l : s_loc) a.add(l);
    }
    return 200;
  }
  if (path == "field/spool" && m == "GET") { if (answer) answer->to<JsonArray>(); return 200; }
  if (path.startsWith("field/")) return 200;   // nothing to create, nothing to lose
  if (path == "setting/base_url") return 404;
  if (path == "spool" && m == "GET") return listSpools(query, answer, nullptr, filter);
  if (path == "spool" && m == "POST") return 501;   // the app owns the catalogue

  // -- /spool/{id}[/tag[/uid] | /measure]
  if (path.startsWith("spool/")) {
    String rest = path.substring(6);
    const int slash = rest.indexOf('/');
    const int id = (slash < 0 ? rest : rest.substring(0, slash)).toInt();
    if (id <= 0) return 404;
    const String sub = slash < 0 ? String() : rest.substring(slash + 1);

    if (sub.length() == 0) {
      if (m == "GET")   return answerSpool(id, answer, filter);
      if (m == "PATCH") return patchSpool(id, in, answer);
      return 405;
    }
    if (sub == "measure" && (m == "PUT" || m == "POST")) return measureSpool(id, in, answer);
    if (sub == "tag" && m == "POST") return linkTag(id, in, answer);
    if (sub.startsWith("tag/") && m == "DELETE") return unlinkTag(id, percentDecode(sub.substring(4)));
    return 404;
  }

  // Filament and vendor values belong to the app's catalogue. Failing loudly
  // beats a tare that is written and then quietly reverts at the next sync.
  if (path.startsWith("filament/") || path.startsWith("vendor/")) return 501;

  return 404;
}

int appStoreActiveCount(int* out_witness_id) {
  if (out_witness_id) *out_witness_id = 0;
  if (!appStoreInit()) return -1;
  Guard g;
  if (!g.held) return -1;
  std::vector<int> ids;
  listIds(ids);
  JsonDocument gate;
  gate["archived"] = true;
  int n = 0, witness = 0;
  for (int id : ids) {
    JsonDocument d;
    if (!loadSpool(id, d, gate)) continue;
    if (d["archived"] | false) continue;
    n++;
    if (id > witness) witness = id;
  }
  if (out_witness_id) *out_witness_id = witness;
  return n;
}

// ---- sync with the app ---------------------------------------

void appStoreChanges(JsonDocument& out) {
  out["seq"] = 0;
  JsonArray ch = out["changes"].to<JsonArray>();
  if (!appStoreInit()) return;
  Guard g;
  if (!g.held) return;
  out["seq"] = s_seq;
  for (const auto& kv : s_dirty) {
    JsonDocument d;
    if (!loadSpool(kv.first, d)) continue;
    stripPrivate(d);
    ch.add(d.as<JsonVariantConst>());
  }
}

int appStoreSyncPart(JsonObjectConst in, JsonDocument& out) {
  if (!appStoreInit()) return 503;
  Guard g;
  if (!g.held) return 503;

  if (in["begin"] | false) {
    s_rev++;
    saveMeta();
  }

  if (in["locations"].is<JsonArrayConst>()) {
    s_loc.clear();
    for (JsonVariantConst l : in["locations"].as<JsonArrayConst>())
      if (l.is<const char*>()) addLocation(l.as<const char*>());
  }

  for (JsonVariantConst sp : in["spools"].as<JsonArrayConst>()) {
    const int id = sp["id"] | 0;
    if (id <= 0) continue;
    JsonDocument d;
    if (s_dirty.count(id)) {
      // A change the app has not collected: the scale's copy stays, it only
      // counts as seen so the sweep below does not delete it.
      if (!loadSpool(id, d)) d.set(sp);
    } else {
      d.set(sp);
      if (sp["location"].is<const char*>()) addLocation(sp["location"].as<const char*>());
    }
    d["_rev"] = s_rev;
    if (!saveSpool(id, d)) return 507;
  }

  if (in["end"] | false) {
    const uint32_t ack = in["ack"] | 0u;
    for (auto it = s_dirty.begin(); it != s_dirty.end();) {
      if (it->second <= ack) it = s_dirty.erase(it); else ++it;
    }
    std::vector<int> ids;
    listIds(ids);
    JsonDocument gate;
    gate["_rev"] = true;
    int removed = 0;
    for (int id : ids) {
      JsonDocument d;
      if (loadSpool(id, d, gate) && (d["_rev"] | 0u) == s_rev) continue;
      LittleFS.remove(spoolPath(id));
      s_dirty.erase(id);
      removed++;
    }
    s_synced_ms = millis() / 1000 + 1;
    saveMeta();
    logSDf("AppStore: snapshot %u done, %d spools removed, %u changes still open",
           (unsigned)s_rev, removed, (unsigned)s_dirty.size());
  }

  out["ok"] = true;
  out["rev"] = s_rev;
  return 200;
}

void appStoreInfo(AppStoreInfo* out) {
  if (!out) return;
  *out = AppStoreInfo{};
  if (!s_ready) return;
  Guard g;
  if (!g.held) return;
  std::vector<int> ids;
  listIds(ids);
  out->ready     = true;
  out->spools    = (int)ids.size();
  out->dirty     = (int)s_dirty.size();
  out->synced_at = s_synced_ms;
}
