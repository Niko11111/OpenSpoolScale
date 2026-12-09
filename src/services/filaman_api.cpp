#include "filaman_api.h"
#include "services/ams_hotend.h"
#include "services/ams_job.h"
#include "services/backend_http.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <math.h>
#include <string.h>

#include "app_config.h"
#include "hardware/sd_logger.h"
#include "services/user_options.h"
#include "services/backend.h"
#include "services/filament_field_rules.h"
#include "services/filaman_dried.h"
#include "services/http_progress.h"
#include "services/json_util.h"
#include "services/loop_task.h"
#include "services/spool_color.h"
#include "services/tag_uid.h"
#include "services/text_util.h"

// jsonHasKey() matters here because a FilaMan that has the second rfid column
// answers null for a spool without a second chip: presence, not value.

namespace {

// ArduinoJson has to be told to use PSRAM, and the allocator must be defined
// in every translation unit that needs it.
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

}  // namespace

// FilaMan caps page_size at 200 and answers larger values with a validation
// error. The page ceiling is a safety net so a misbehaving server cannot
// spin the loop forever; 20 pages is 4000 spools.
#define FILAMAN_PAGE_MAX    200
#define FILAMAN_MAX_PAGES    20

// Whether the last inventory fetch stopped short - the timeout or the page
// cap - so a caller that did not find a tag in it can say "unknown" rather
// than "not there". Read through filamanLastListPartial().
//
// One flag per side: the loop task, and whichever worker is loading a list on
// the other core (backend_job.cpp, the tags page's web job). The two can run
// at the same time, and with a single flag the one that finished last would
// decide for both whether a list was whole.
static bool s_last_list_partial_loop  = false;
static bool s_last_list_partial_other = false;
static bool& lastListPartial() {
  return onLoopTask() ? s_last_list_partial_loop : s_last_list_partial_other;
}
bool filamanLastListPartial() { return lastListPartial(); }

// What goes into a query string. The Spoolman client has the same helper;
// the search term here is whatever a tag carried, and a '&' or a '#' in it
// used to end the query early.
static String urlEncodeQuery(const char* s) {
  String out;
  for (const char* p = s ? s : ""; *p; p++) {
    const unsigned char c = (unsigned char)*p;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
        c == '-' || c == '_' || c == '.') {
      out += (char)c;
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", c);
      out += buf;
    }
  }
  return out;
}

static bool hasBaseUrl(const char* base_url) {
  return base_url && strlen(base_url) > 7;   // longer than "http://"
}

// FilaMan's API accepts fractional grams, its edit forms do not: they reject
// a value with decimals. A load cell has no meaningful accuracy below a gram
// anyway, so everything sent in grams is rounded. Spoolman keeps receiving
// the unrounded value, its behaviour is unchanged.
static float roundGrams(float g) {
  return roundf(g);
}

// Defined further down, next to the other request helpers.
static void addApiKey(HTTPClient& http, const char* api_key);

// ------------------------------------------------------------
//  LOCATION CACHE
//
//  Spools carry a location_id, the UI works with names. Rather than fetch
//  the list on every spool read, it is kept here and refreshed lazily. The
//  list is short and changes rarely.
// ------------------------------------------------------------
// Matches the ceiling the web interface allows for location_list_limit, so
// the cache can never be the narrower of the two. 100 x 40 bytes is 4 kB of
// static RAM, deliberately not heap: this sits in the scan path.
#define FILAMAN_LOC_MAX      100
#define FILAMAN_LOC_NAME_LEN 40
#define FILAMAN_LOC_TTL_MS   300000UL   // 5 minutes

static int           s_loc_id[FILAMAN_LOC_MAX];
static char          s_loc_name[FILAMAN_LOC_MAX][FILAMAN_LOC_NAME_LEN];
static int           s_loc_count = 0;
static unsigned long s_loc_fetched_ms = 0;

void filamanForgetLocations() {
  s_loc_count = 0;
  s_loc_fetched_ms = 0;
}

static const char* locationNameById(int id) {
  if (id <= 0) return nullptr;
  for (int i = 0; i < s_loc_count; i++) {
    if (s_loc_id[i] == id) return s_loc_name[i];
  }
  return nullptr;
}

static int locationIdByName(const char* name) {
  if (!name || !name[0]) return 0;
  for (int i = 0; i < s_loc_count; i++) {
    if (strcasecmp(s_loc_name[i], name) == 0) return s_loc_id[i];
  }
  return 0;
}

// Fetches the location list into the cache. force skips the age check, which
// matters when a name could not be resolved and the cache may be stale.
static bool fetchLocations(const char* base_url, const char* api_key, bool force) {
  if (!hasBaseUrl(base_url)) return false;
  if (!force && s_loc_count > 0 &&
      (millis() - s_loc_fetched_ms) < FILAMAN_LOC_TTL_MS) return true;
  // A worker loading the inventory on the other core keeps the names it
  // finds, however old: refilling the table under the loop, which reads it
  // for the location popup, would hand it half a list. The loop refreshes it.
  if (!force && s_loc_count > 0 && !onLoopTask()) return true;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/locations?page_size=" + FILAMAN_LOC_MAX);
  http.setTimeout(6000);
  addApiKey(http, api_key);
  if (http.GET() != 200) { http.end(); return false; }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) {
    logSDf("FilaMan: location list parse error: %s", err.c_str());
    return false;
  }

  JsonArrayConst items = doc["items"].isNull() ? doc.as<JsonArrayConst>()
                                               : doc["items"].as<JsonArrayConst>();
  int total = doc["total"] | (int)items.size();
  s_loc_count = 0;
  for (JsonObjectConst l : items) {
    if (s_loc_count >= FILAMAN_LOC_MAX) break;
    s_loc_id[s_loc_count] = l["id"] | 0;
    // Cut on a character boundary: strncpy could split an umlaut and leave a
    // box at the end of a long name.
    utf8Cut(l["name"] | "", FILAMAN_LOC_NAME_LEN - 1,
            s_loc_name[s_loc_count], FILAMAN_LOC_NAME_LEN);
    if (s_loc_id[s_loc_count] > 0 && s_loc_name[s_loc_count][0]) s_loc_count++;
  }
  s_loc_fetched_ms = millis();
  if (total > s_loc_count) {
    // Truncation must not be silent: a location past the cut cannot be
    // resolved and would be refused on write.
    logSDf("FilaMan: %d of %d locations cached, the rest cannot be assigned",
           s_loc_count, total);
  } else {
    logSDf("FilaMan: %d locations cached", s_loc_count);
  }
  return true;
}

// Where FilaMan keeps the article number.
//
// It used to be shop_url alone, because the Spoolman importer wrote it there:
// that column is the only free text on a filament and Spoolman has no URL
// field of its own. Two things ended that. The importer leaves a value there
// only when it parses as a link, and the Bambu Lab plugin fills shop_url with
// the real store page. Measured against a live instance, all 348 of 672
// filaments that carry a shop_url carry an https address, and not one carries
// a bare number - so reading that field first put a truncated URL where the
// article number belongs.
//
// shop_url is therefore asked last and only when it is not a link, which is
// what keeps an older instance working: there the number is still the only
// thing in that field.
//
// All three values are strings. bambu_product_code in particular is quoted in
// the data, unlike the plugin's numeric bookkeeping fields next to it.
static const char* articleNumber(JsonObjectConst fil) {
  JsonVariantConst cf = fil["custom_fields"];

  const char* v = cf["article_number"] | (const char*)nullptr;
  if (v && v[0]) return v;

  // Bambu's five digit product code, 11600 for Matte Marine Blue. The plugin
  // keeps it under its own name, and for a Bambu filament it is the article
  // number.
  v = cf["bambu_product_code"] | (const char*)nullptr;
  if (v && v[0]) return v;

  v = fil["shop_url"] | (const char*)nullptr;
  if (v && v[0] && strncasecmp(v, "http", 4) != 0) return v;

  return "";
}

#define FM_DRYING_TEXT_MAX     24

// The drying on a filament. FilaMan 2.0 has two fields of its own, and those
// are what its pages edit, so they win over the text an earlier scan left in
// custom_fields; every reader here keeps getting the one text. Their keys come
// even when null, and only from 2.0 on: that tells the writer where to write.
static void mapDrying(JsonObjectConst fil, JsonObject f) {
  char text[FM_DRYING_TEXT_MAX] = "";
  if (jsonHasKey(fil, FM_DRYING_TEMP_FIELD)) {
    JsonVariantConst temp = fil[FM_DRYING_TEMP_FIELD], hours = fil[FM_DRYING_HOURS_FIELD];
    JsonObject native = f[DRYING_NATIVE_KEY].to<JsonObject>();
    if (!temp.isNull())  native[DRYING_NATIVE_TEMP]  = temp.as<float>();
    if (!hours.isNull()) native[DRYING_NATIVE_HOURS] = hours.as<float>();
    dryingTextFromNumbers(temp | 0.0f, hours | 0.0f, text, sizeof(text));
  }
  const char* legacy = fil["custom_fields"]["drying"] | "";
  const char* drying = text[0] ? text : legacy;
  if (drying[0]) f["extra"]["drying"] = drying;
}

// One end of a temperature range, or the custom field that held it before 2.0.
static int filamentTemp(JsonVariantConst range, const char* end, JsonVariantConst legacy) {
  const float native = range[end] | 0.0f;
  return (int)lroundf(native > 0.0f ? native : (legacy | 0.0f));
}

// The temperatures on a filament, under the names the label reads: Spoolman's
// for the nozzle's upper end and the bed, one of the scale's own for the lower.
static void mapTemps(JsonObjectConst fil, JsonObject f) {
  JsonVariantConst nozzle = fil[FM_FIL_NATIVE_FIELD], bed = fil[FM_FIL_BED_FIELD];
  JsonVariantConst cf = fil["custom_fields"];
  const int t_max = filamentTemp(nozzle, "max", cf["temp_nozzle_max"]);
  const int t_min = filamentTemp(nozzle, "min", cf["temp_nozzle_min"]);
  const int t_bed = filamentTemp(bed, "max", cf["temp_bed"]);
  if (t_max > 0) f["settings_extruder_temp"] = t_max;
  if (t_min > 0 && t_min < t_max) f["x_extruder_temp_min"] = t_min;
  if (t_bed > 0) f["settings_bed_temp"] = t_bed;
}

// A colour name as the label keeps it (LABEL_LINE_LEN in label_render.h).
#define FM_COLOR_NAME_BYTES 48

// The colour's name, under a name of the scale's own: the label prints it in
// place of the hex code. FilaMan keeps it in three places, each of them
// sometimes only a hex code ("#000000", "009BD8") or with the article number
// glued on ("Charcoal (11101)"): the first one that is a name once cleaned.
// A multi colour filament has no one name.
static void mapColorName(JsonObjectConst fil, JsonObject f) {
  JsonArrayConst colors = fil["colors"];
  if (colors.size() > 1) return;
  const char* const candidates[] = {
    colors[0]["display_name_override"] | "",
    colors[0]["color"]["name"] | "",
    fil["manufacturer_color_name"] | "",
  };
  char name[FM_COLOR_NAME_BYTES];
  for (const char* c : candidates) {
    colorNameClean(c, name, sizeof(name));
    if (!name[0]) continue;
    f["x_color_name"] = name;
    return;
  }
}

// ============================================================
//  TRANSLATION: FilaMan spool  ->  Spoolman spool
//
//  Field names verified against a live FilaMan 1.2.36 instance.
//  Anything the UI does not read is left out on purpose, a smaller
//  document means less PSRAM and less parsing.
// ============================================================
// spoolTare() reads a stored 0 as a tare of nothing, and FilaMan's null and 0
// both mean none on file, so that level stays empty and the next one answers.
static void putTare(JsonObject dst, const char* key, float grams) {
  if (grams > 0.0f) dst[key] = grams;
}

static void mapSpool(JsonObjectConst src, JsonObject dst) {
  dst["id"]             = src["id"] | 0;
  // Left out when the server has null, rather than written as 0 g. Every
  // reader defaults a missing key to the zero it used to get, so nothing
  // changes for them - but the detail card behind an AMS bay has to tell
  // "never weighed" from "empty", and reads null as the former and 0 as the
  // latter. Spool 295 on the test instance is the case: remaining null,
  // and the card showed "0 g" where it exists to say "no weight stored".
  JsonVariantConst rem = src["remaining_weight_g"];
  if (!rem.isNull()) dst["remaining_weight"] = rem.as<float>();
  putTare(dst, "spool_weight", src["empty_spool_weight_g"] | 0.0f);

  // Spoolman's initial_weight is the filament alone - its own schema says
  // "(net weight)" - while FilaMan's initial_total_weight_g includes the empty
  // spool, as the name says. Mapping one onto the other unchanged put a gross
  // weight into a net field, and everything downstream reads it as net: the
  // percentage on the main screen (187 of 1250 instead of 187 of 1000), the
  // tare the weight popup derives as "on the scale minus this", and BamBuddy's
  // over-capacity check.
  //
  // The subtraction is FilaMan's own: display_service.py does
  // max(initial - empty, 0) and falls back to the filament's nominal weight,
  // so this reads the pair exactly as the server reads it. Guarded, because a
  // spool with no empty weight recorded must keep the only number it has
  // rather than turn into zero.
  float init  = src["initial_total_weight_g"] | 0.0f;
  float empty = src["empty_spool_weight_g"]   | 0.0f;
  if (init > 0.0f && empty > 0.0f && init > empty) init -= empty;
  if (init <= 0.0f) init = src["filament"]["raw_material_weight_g"] | 0.0f;
  dst["initial_weight"] = init;

  // FilaMan has no boolean, archived is status id 6. The id travels on as
  // well: the UI shows and changes the full status, and the bool cannot tell
  // "new" from "empty". Every existing filter keeps reading the bool.
  const int status_id = src["status_id"] | 0;
  dst["status_id"] = status_id;
  dst["archived"]  = (status_id == FILAMAN_STATUS_ARCHIVED);

  // FilaMan maintains last_used_at itself and does not accept it in a PATCH.
  // It reflects real consumption, tracked through its printer integration.
  const char* last_used = src["last_used_at"] | (const char*)nullptr;
  if (last_used) dst["last_used"] = last_used;
  // The day the spool was added, under Spoolman's name for it: the label
  // prints it when there is no first use, which FilaMan does not record.
  const char* created = src["created_at"] | (const char*)nullptr;
  if (created) dst["registered"] = created;

  // Spoolman carries the location as a plain string, FilaMan as an id.
  // Resolved from the cache; if it is cold the field stays unset and the UI
  // guards against that already.
  const char* loc = locationNameById(src["location_id"] | 0);
  if (loc) dst["location"] = loc;

  // Spoolman keeps the tag in extra.tag, FilaMan in the native rfid_uid.
  // Spoolman stores extra values JSON encoded, so the reader strips quotes
  // with replace("\"",""). Writing the bare value is therefore safe and
  // keeps the document smaller.
  JsonObject extra = dst["extra"].to<JsonObject>();
  JsonVariantConst cf = src["custom_fields"];
  const char* uid = src["rfid_uid"] | "";
  if (uid[0]) {
    extra["tag"] = uid;
  } else {
    // Spools imported from Spoolman still carry the old value. Read it so
    // they are recognised before the migration writes rfid_uid.
    const char* legacy = cf["spoolmanscale_tag"] | (const char*)nullptr;
    if (!legacy) legacy = cf["spoolman_extra"]["tag"] | (const char*)nullptr;
    if (legacy && legacy[0]) {
      extra["tag"] = legacy;
      // Marks where the tag came from. Only these spools need migrating, and
      // without the flag a failed tag search would look the same and trigger
      // a pointless PATCH on every single scan.
      extra["tag_legacy"] = true;
    }
  }

  // The second slot, FilaMan's own since 1.3.1. Its own key rather than a
  // second value in extra.tag, because that field holds exactly one and
  // everything which writes it means slot one by that name - the notation
  // rewrite, the holder search, the unlink.
  //
  // Without this the chip on the other flange is invisible to the scale even
  // though the server finds it: ?search= covers both slots, but the hit is
  // then verified against extra.tag, fails, and is thrown away. The spool
  // reads as unknown while the server has it on file.
  const char* uid2 = src["rfid_uid_2"] | "";
  if (uid2[0]) extra["tag2"] = uid2;

  // What the Bambu Lab plugin binds a spool by. It never touches rfid_uid -
  // its README says so and leaves that field to external readers - so these
  // are read in addition, never instead.
  //
  // external_id holds the tray uuid, the same 32 characters this firmware
  // reads out of block 9 of the tag, behind a source prefix. The prefix stays
  // out of the value: everything downstream compares tag notations, not
  // provenance.
  const char* ext = src["external_id"] | "";
  if (strncmp(ext, "bambulab:", 9) == 0 && strlen(ext + 9) == 32) {
    extra["bambu_ext"] = ext + 9;
  }
  // Whether the field holds anything at all, which is a different question:
  // the importer leaves a spoolman:<id> there, and that says where the record
  // came from. Nothing here may overwrite it.
  if (ext[0]) extra["ext_set"] = true;

  // One physical chip each. A Bambu spool carries two, one per flange, and
  // the plugin only ever fills the first from what the AMS reported. The
  // second is what its README keeps free "for another reader", which is this
  // scale.
  const char* b1 = cf["bambu_rfid_tag_1"] | (const char*)nullptr;
  const char* b2 = cf["bambu_rfid_tag_2"] | (const char*)nullptr;
  if (b1 && b1[0]) extra["bambu_tag1"] = b1;
  if (b2 && b2[0]) extra["bambu_tag2"] = b2;

  // FilaMan's own drying date (2.4+) and the one this scale kept in
  // custom_fields before, the later of the two (filaman_dried.h).
  filamanDriedMap(src, extra);

  JsonObjectConst fil = src["filament"];
  if (!fil.isNull()) {
    JsonObject f = dst["filament"].to<JsonObject>();
    f["id"]           = fil["id"] | 0;
    f["name"]         = fil["designation"]              | "";
    f["material"]     = fil["material_type"]            | "";
    // FilaMan's own subdivision of a material - "tough-plus", "silk", "hf".
    // Spoolman has no counterpart, so nothing else reads it; the Bambu subtype
    // filter does, because it is the one field that names the product line
    // when the designation does not. A spool whose designation is just
    // "Cyan (12601)" is only recognisable as Tough+ through this.
    f["material_subgroup"] = fil["material_subgroup"]   | "";
    f["weight"]       = fil["raw_material_weight_g"]    | 0.0f;
    // Spoolman's name for it, read by the TigerTag write.
    const float dia = fil["diameter_mm"] | 0.0f;
    if (dia > 0) f["diameter"] = dia;
    putTare(f, "spool_weight", fil["default_spool_weight_g"] | 0.0f);
    f["article_number"] = articleNumber(fil);
    mapDrying(fil, f);
    mapTemps(fil, f);

    // FilaMan supports multi colour filaments, so colours are an array and
    // the hex code arrives with a leading '#'. Spoolman has neither.
    const char* hex = fil["colors"][0]["color"]["hex_code"] | "";
    if (hex[0] == '#') hex++;
    f["color_hex"] = hex;
    mapColorName(fil, f);

    JsonObject vendor = f["vendor"].to<JsonObject>();
    vendor["id"]   = fil["manufacturer_id"] | 0;
    vendor["name"] = fil["manufacturer"]["name"] | "";
    putTare(vendor, "empty_spool_weight", fil["manufacturer"]["empty_spool_weight_g"] | 0.0f);
  }
}

// Adds the Authorization header for the API key, which FilaMan requires for
// everything under /api/v1 apart from device endpoints.
static void addApiKey(HTTPClient& http, const char* api_key) {
  if (api_key && api_key[0]) {
    http.addHeader("Authorization", String("ApiKey ") + api_key);
  }
}

void filamanAddApiKey(HTTPClient& http, const char* api_key) { addApiKey(http, api_key); }

int filamanRegisterDevice(const char* base_url, const char* device_code,
                          char* out_token, size_t out_size,
                          char* out_error, size_t err_size,
                          uint32_t timeout_ms) {
  if (out_token && out_size > 0) out_token[0] = '\0';
  if (out_error && err_size > 0) out_error[0] = '\0';
  if (!hasBaseUrl(base_url) || !device_code || !device_code[0]) return -1;
  if (!out_token || out_size == 0) return -1;

  String url = String(base_url) + "/api/v1/devices/register";
  logSDf("FilaMan: registering device at %s", url.c_str());

  BackendHttp http;
  http.begin(url);
  http.setTimeout(timeout_ms);
  http.addHeader("X-Device-Code", device_code);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST("");

  if (code != 200) {
    // FilaMan answers with {"detail":{"code":"...","message":"..."}}.
    // Pass that message on, a bare status number helps nobody.
    String body = http.getString();
    http.end();
    if (out_error && err_size > 0) {
      JsonDocument edoc;
      const char* msg = nullptr;
      if (!deserializeJson(edoc, body)) msg = edoc["detail"]["message"] | (const char*)nullptr;
      strncpy(out_error, msg ? msg : body.c_str(), err_size - 1);
      out_error[err_size - 1] = '\0';
    }
    logSDf("FilaMan: device register failed, HTTP %d: %s", code, body.c_str());
    return code;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getString());
  http.end();
  if (err) {
    logSDf("FilaMan: device register parse error: %s", err.c_str());
    return -2;
  }

  const char* tok = doc["token"] | "";
  if (!tok[0]) {
    logSD("FilaMan: device register response had no token");
    return -2;
  }
  strncpy(out_token, tok, out_size - 1);
  out_token[out_size - 1] = '\0';
  // Length only, never the token itself.
  logSDf("FilaMan: device registered, token length %d", (int)strlen(out_token));
  return 200;
}

int filamanHeartbeat(const char* base_url, const char* device_token,
                     const char* ip_address, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || !device_token || !device_token[0]) return -1;
  // appLoop() calls this directly, past the dispatcher and its brackets, and
  // it runs once a minute on the loop task.
  HttpStallTime stall(__func__);

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/devices/heartbeat");
  http.setTimeout(timeout_ms);
  http.addHeader("Authorization", String("Device ") + device_token);
  http.addHeader("Content-Type", "application/json");

  JsonDocument body;
  body["ip_address"] = ip_address ? ip_address : "";
  // Shown in FilaMan's device list (2.6+, at most 32 characters). Not
  // firmware_project: that asks FilaMan to offer its own firmware images.
  body["firmware_version"] = FW_VERSION;
  String payload;
  serializeJson(body, payload);

  int code = http.POST(payload);
  http.end();
  return code;
}

int filamanRfidResult(const char* base_url, const char* device_token,
                      bool success, const char* tag_uuid, int spool_id,
                      const char* error_message, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || !device_token || !device_token[0]) return -1;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/devices/rfid-result");
  http.setTimeout(timeout_ms);
  http.addHeader("Authorization", String("Device ") + device_token);
  http.addHeader("Content-Type", "application/json");

  JsonDocument body;
  body["success"] = success;
  if (tag_uuid && tag_uuid[0]) body["tag_uuid"] = tag_uuid;
  if (spool_id > 0)            body["spool_id"] = spool_id;
  if (error_message && error_message[0]) body["error_message"] = error_message;

  String payload;
  serializeJson(body, payload);

  int code = http.POST(payload);
  http.end();

  // Worth a line either way: this is the only signal the web UI gets, so a
  // link that looks done on the display but never reached the server has to
  // be visible in the log.
  logSDf("FilaMan: rfid-result success=%d spool=%d (HTTP %d)",
         success ? 1 : 0, spool_id, code);
  return code;
}

int filamanSendTagData(const char* base_url, const char* device_token,
                       const char* tag_json, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || !device_token || !device_token[0]) return -1;
  if (!tag_json || !tag_json[0]) return -1;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/devices/tag-data");
  http.setTimeout(timeout_ms);
  http.addHeader("Authorization", String("Device ") + device_token);
  http.addHeader("Content-Type", "application/json");

  JsonDocument body;
  body["tag_json"] = tag_json;
  String payload;
  serializeJson(body, payload);

  int code = http.POST(payload);
  http.end();
  logSDf("FilaMan: tag-data sent (HTTP %d)", code);
  return code;
}

int filamanGetHealthCode(const char* base_url, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url)) return -1;

  BackendHttp http;
  http.begin(String(base_url) + "/health");   // no /api/v1 prefix
  http.setTimeout(timeout_ms);
  int code = http.GET();
  http.end();
  return code;
}

bool filamanGetVersion(const char* base_url, char* out_version, size_t out_size,
                       uint32_t timeout_ms) {
  if (out_version && out_size > 0) out_version[0] = '\0';
  if (!hasBaseUrl(base_url) || !out_version || out_size == 0) return false;

  BackendHttp http;
  http.begin(String(base_url) + "/openapi.json");
  http.setTimeout(timeout_ms);
  int code = http.GET();
  if (code != 200) { http.end(); return false; }

  // The document starts with
  //   {"openapi":"3.1.0","info":{"title":"FilaMan","version":"1.2.36"},...
  // A Range header is ignored by the server, so instead only the head of the
  // stream is read and the connection is then closed, which stops the rest
  // from being transferred.
  char head[256];
  size_t got = 0;
  Stream* stream = http.getStreamPtr();
  uint32_t started = millis();
  while (got < sizeof(head) - 1 && (millis() - started) < timeout_ms) {
    if (!stream->available()) {
      if (!http.connected()) break;
      delay(5);
      continue;
    }
    const size_t want = sizeof(head) - 1 - got;
    const size_t have = (size_t)stream->available();
    int r = (int)stream->readBytes(head + got, have < want ? have : want);
    if (r <= 0) break;
    got += r;
  }
  head[got] = '\0';
  http.end();

  // First "version" key in the document belongs to info; the one before it is
  // "openapi", a different key.
  const char* p = strstr(head, "\"version\"");
  if (!p) return false;
  p = strchr(p + 9, '"');
  if (!p) return false;
  p++;
  const char* end = strchr(p, '"');
  if (!end || end <= p) return false;

  size_t n = (size_t)(end - p);
  if (n > out_size - 1) n = out_size - 1;
  memcpy(out_version, p, n);
  out_version[n] = '\0';
  return true;
}

int filamanCountActiveSpools(const char* base_url, const char* api_key,
                             uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url)) return -1;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools?page_size=1");
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  if (http.GET() != 200) { http.end(); return -1; }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) return -1;
  return doc["total"] | -1;
}

int filamanInventoryStamp(const char* base_url, const char* api_key,
                          int* out_count, int* out_witness_id, uint32_t timeout_ms) {
  if (out_count)      *out_count = -1;
  if (out_witness_id) *out_witness_id = 0;
  if (!hasBaseUrl(base_url) || !out_count || !out_witness_id) return -1;

  // The request of the count above and nothing added to it. No sort: FilaMan
  // answers an unknown parameter with a validation error, and nothing says it
  // takes one here. The witness is then whichever spool its default order
  // puts first - less sharp than the newest one, but taken the same way every
  // time, which is all a comparison needs.
  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools?page_size=1");
  // Both clocks, see spoolmanInventoryStamp().
  http.setConnectTimeout(timeout_ms);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  // The code as it came: the caller tells a server that did not answer from
  // one that answered 500.
  const int code = http.GET();
  if (code != 200) { http.end(); return code; }

  JsonDocument filter;
  filter["total"] = true;
  filter["items"][0]["id"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) return -2;

  *out_count      = doc["total"] | -1;
  *out_witness_id = doc["items"][0]["id"] | 0;   // 0 for an empty inventory
  return 200;
}

// How many events to look at. The log is newest first, and moves, status
// changes and drying sit between the entries that matter, so a single entry is
// not enough. Twenty rather than five because the driver writes a
// move_location every time a bay is assigned or freed: spool 15 on the test
// instance collected five of them in three weeks and nothing else, which a
// five entry window would have read as "no history at all". The answer is
// filtered down to four keys, so twenty events are still under two kilobytes.
#define FILAMAN_EVENT_SCAN  20

// One pass over the log for whichever of the two questions the caller has.
static bool filamanFindEvent(const char* base_url, const char* api_key, int spool_id,
                             bool weighed_only, char* out_iso, size_t out_size,
                             uint32_t timeout_ms) {
  if (out_iso && out_size > 0) out_iso[0] = '\0';
  if (!hasBaseUrl(base_url) || spool_id <= 0 || !out_iso || out_size == 0) return false;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools/" + spool_id +
             "/events?page_size=" + FILAMAN_EVENT_SCAN);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  if (http.GET() != 200) { http.end(); return false; }

  // Only the keys that matter are parsed. Each event otherwise carries
  // colours, manufacturer, material and both location ids.
  JsonDocument filter;
  JsonObject fi = filter["items"].to<JsonArray>().add<JsonObject>();
  fi["event_type"]       = true;
  fi["event_at"]         = true;
  fi["delta_weight_g"]   = true;
  fi["measured_weight_g"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    logSDf("FilaMan: event log parse error: %s", err.c_str());
    return false;
  }

  for (JsonObjectConst e : doc["items"].as<JsonArrayConst>()) {
    const bool measured = !e["measured_weight_g"].isNull();
    const bool moved    = measured || !e["delta_weight_g"].isNull();
    // Asked by what the entry did to the weight, not by what it is called. A
    // move_location leaves both null, a print_consumption carries a delta, a
    // weighing carries the measured value - and an event type FilaMan adds
    // later is judged by the same rule without this having to hear about it.
    if (!(weighed_only ? measured : moved)) continue;
    const char* at = e["event_at"] | (const char*)nullptr;
    if (!at || !at[0]) continue;
    strncpy(out_iso, at, out_size - 1);
    out_iso[out_size - 1] = '\0';
    return true;
  }
  return false;
}

bool filamanGetLastMeasuredAt(const char* base_url, const char* api_key, int spool_id,
                              char* out_iso, size_t out_size, uint32_t timeout_ms) {
  return filamanFindEvent(base_url, api_key, spool_id, true, out_iso, out_size, timeout_ms);
}

bool filamanGetLastUsedAt(const char* base_url, const char* api_key, int spool_id,
                          char* out_iso, size_t out_size, uint32_t timeout_ms) {
  return filamanFindEvent(base_url, api_key, spool_id, false, out_iso, out_size, timeout_ms);
}

// ============================================================
//  WRITING
// ============================================================

// Shared PATCH helper. Returns the HTTP status, or -1 when the request
// could not be built at all.
static int patchSpool(const char* base_url, const char* api_key, const char* path,
                      const String& body, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url)) return -1;

  BackendHttp http;
  http.begin(String(base_url) + path);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  http.addHeader("Content-Type", "application/json");
  int code = http.PATCH(body);
  // Any 2xx counts. Treating only 200 as success would turn a 201 or 204 into
  // a failure for every caller.
  if (code < 200 || code >= 300) {
    String resp = http.getString();
    logSDf("FilaMan: PATCH %s -> HTTP %d: %s", path, code, resp.substring(0, 120).c_str());
  }
  http.end();
  return (code >= 200 && code < 300) ? 200 : code;
}

// Takes back, on unlink, exactly what this scale would have written into the
// Bambu plugin's fields - and nothing else.
//
// Clearing rfid_uid alone does not free a spool: the plugin's own bookkeeping
// still names the tag, the next scan finds the spool through it, and the
// migration writes rfid_uid straight back. From the outside the unlink simply
// did not stick.
//
// The rule is symmetry with the link, which is also what makes it safe to do
// without asking. external_id goes only when it is a bambulab: binding and
// only while the switch that writes it is on; an importer's spoolman:<id>
// stays. A chip slot goes only when it holds this very chip and only while
// that switch is on, so the plugin's own record of which chips sit on the
// spool is never touched. With both switches off nothing here runs at all.
int filamanUnlinkBambuFields(const char* base_url, const char* api_key, int spool_id,
                             const char* chip_uid_hex, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || spool_id <= 0) return -1;
  if (!g_flm_ext_id && !g_flm_bambu_tags) return 200;   // nothing we maintain

  SpiRamAllocator alloc;
  JsonDocument raw(&alloc);
  DeserializationError err = DeserializationError::Ok;
  // In a block of its own: the GET holds the kept https connection until it
  // is destroyed, and the PATCH below would otherwise open a second one.
  {
    BackendHttp get;
    get.begin(String(base_url) + "/api/v1/spools/" + spool_id);
    get.setTimeout(timeout_ms);
    addApiKey(get, api_key);
    if (get.GET() != 200) { get.end(); return 200; }   // nothing readable, nothing to clear
    err = deserializeJson(raw, get.getStream());
    get.end();
  }
  if (err) return 200;

  JsonDocument body(&alloc);
  bool touch = false;

  const char* ext = raw["external_id"] | "";
  if (g_flm_ext_id && strncmp(ext, "bambulab:", 9) == 0) {
    body["external_id"] = nullptr;    // null clears, "" is rejected
    touch = true;
    logSDf("FilaMan: unlink clears external_id %s of spool %d", ext, spool_id);
  }

  JsonObjectConst existing = raw["custom_fields"];
  if (g_flm_bambu_tags && chip_uid_hex && strlen(chip_uid_hex) == FILAMAN_BAMBU_CHIP_LEN &&
      !existing.isNull()) {
    // A PATCH replaces the whole object, so everything is copied and only a
    // slot naming this chip is blanked.
    JsonObject cf;
    for (uint8_t i = 0; i < 2; i++) {
      const char* field = (i == 0) ? "bambu_rfid_tag_1" : "bambu_rfid_tag_2";
      const char* have  = existing[field] | (const char*)nullptr;
      if (!have || !have[0]) continue;
      if (strncasecmp(have, chip_uid_hex, FILAMAN_BAMBU_CHIP_LEN) != 0) continue;
      if (cf.isNull()) {
        cf = body["custom_fields"].to<JsonObject>();
        for (JsonPairConst kv : existing) cf[kv.key()] = kv.value();
      }
      cf[field] = "";
      touch = true;
      logSDf("FilaMan: unlink clears %s of spool %d", field, spool_id);
    }
  }

  if (!touch) return 200;
  // The same guard the two sibling custom_fields writes have: a PATCH
  // replaces the whole object, and a copy that ran out of memory would send
  // a truncated one - the user's other fields gone with HTTP 200.
  if (body.overflowed()) {
    logSD("FilaMan: custom_fields copy overflowed, PATCH aborted to avoid data loss");
    return -2;
  }
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key,
                    (String("/api/v1/spools/") + spool_id).c_str(), payload, timeout_ms);
}

// Removes the tag from the places an imported spool can still carry it.
//
// Unlink used to clear rfid_uid only. The reader falls back to
// custom_fields.spoolmanscale_tag and custom_fields.spoolman_extra.tag for
// spools imported from Spoolman, so the very next scan found the spool again
// through the old value and the migration wrote it straight back into
// rfid_uid. From the outside the unlink simply did not stick.
//
// Costs a GET before the PATCH, like every custom_fields write, but unlink is
// a rare and deliberate action. Returns 200 when there was nothing to clear.
static int filamanClearLegacyTag(const char* base_url, const char* api_key, int spool_id,
                                 uint32_t timeout_ms) {
  SpiRamAllocator alloc;
  JsonDocument raw(&alloc);
  DeserializationError err = DeserializationError::Ok;
  // In a block of its own, see filamanUnlinkBambuFields().
  {
    BackendHttp get;
    get.begin(String(base_url) + "/api/v1/spools/" + spool_id);
    get.setTimeout(timeout_ms);
    addApiKey(get, api_key);
    if (get.GET() != 200) { get.end(); return 200; }   // nothing readable, nothing to clear
    err = deserializeJson(raw, get.getStream());
    get.end();
  }
  if (err) return 200;

  JsonObjectConst existing = raw["custom_fields"];
  if (existing.isNull()) return 200;

  const char* direct = existing["spoolmanscale_tag"] | (const char*)nullptr;
  const char* nested = existing["spoolman_extra"]["tag"] | (const char*)nullptr;
  if ((!direct || !direct[0]) && (!nested || !nested[0])) return 200;

  // A PATCH replaces the whole object, so everything is copied over and only
  // the two tag values are blanked.
  JsonDocument body(&alloc);
  JsonObject cf = body["custom_fields"].to<JsonObject>();
  for (JsonPairConst kv : existing) {
    if (strcmp(kv.key().c_str(), "spoolmanscale_tag") == 0) { cf["spoolmanscale_tag"] = ""; continue; }
    cf[kv.key()] = kv.value();
  }
  if (nested && nested[0] && cf["spoolman_extra"].is<JsonObject>()) {
    cf["spoolman_extra"]["tag"] = "";
  }

  if (body.overflowed()) {
    logSD("FilaMan: legacy tag copy overflowed, PATCH aborted to avoid data loss");
    return -2;
  }

  String payload;
  serializeJson(body, payload);
  int code = patchSpool(base_url, api_key,
                        (String("/api/v1/spools/") + spool_id).c_str(), payload, timeout_ms);
  logSDf("FilaMan: cleared legacy tag of spool %d, HTTP %d", spool_id, code);
  return code;
}

int filamanPatchRfidUid(const char* base_url, const char* api_key, int spool_id,
                        const char* uuid, uint32_t timeout_ms) {
  if (spool_id <= 0) return -1;
  JsonDocument body;
  if (uuid && uuid[0]) {
    body["rfid_uid"] = uuid;
  } else {
    // Unlink. An empty string is not the same as no value here: FilaMan
    // answers {"rfid_uid": ""} with HTTP 500 and keeps the old tag, while
    // null clears it. Verified against a live 1.2.36 instance.
    body["rfid_uid"] = nullptr;
  }
  String payload;
  serializeJson(body, payload);
  int code = patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                        payload, timeout_ms);

  // On unlink the old value in custom_fields has to go as well, otherwise the
  // next scan finds the spool through it and the migration links it again.
  if (code == 200 && !(uuid && uuid[0])) {
    filamanClearLegacyTag(base_url, api_key, spool_id, timeout_ms);
  }
  return code;
}

int filamanPatchRfidUid2(const char* base_url, const char* api_key, int spool_id,
                         const char* uuid, uint32_t timeout_ms) {
  if (spool_id <= 0) return -1;
  JsonDocument body;
  // null rather than an empty string, the same trap as in the call above.
  if (uuid && uuid[0]) body["rfid_uid_2"] = uuid;
  else                 body["rfid_uid_2"] = nullptr;

  String payload;
  serializeJson(body, payload);
  // No legacy cleanup on unlink, unlike slot one. custom_fields only ever held
  // a single tag, and that one belongs to rfid_uid.
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

// Cache for the probe below. Same form as the native tag probe in
// backend_api.cpp: keyed on the base URL, and an unclear answer is not stored.
static char s_slot2_probed_for[96] = {0};
static bool s_slot2_present = false;

void filamanForgetRfidSlot2() {
  s_slot2_probed_for[0] = '\0';
  s_slot2_present = false;
}

bool filamanRfidSlot2Known(const char* base_url) {
  if (!hasBaseUrl(base_url)) return false;
  return strncmp(s_slot2_probed_for, base_url, sizeof(s_slot2_probed_for) - 1) == 0;
}

// The HTTP code of the last probe that went out, so a caller refusing on an
// unanswered probe can pass on why. 0 when the answer came from the cache.
static int s_slot2_probe_code = 0;

bool filamanHasRfidSlot2(const char* base_url, const char* api_key,
                         uint32_t timeout_ms) {
  s_slot2_probe_code = 0;
  if (!hasBaseUrl(base_url)) return false;
  if (strncmp(s_slot2_probed_for, base_url, sizeof(s_slot2_probed_for) - 1) == 0)
    return s_slot2_present;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools?page_size=1");
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  const int code = http.GET();
  s_slot2_probe_code = code;
  if (code != 200) {
    http.end();
    // Says nothing about the feature - an unreachable server, a proxy, a
    // timeout. Not cached, so the next link tries again.
    logSDf("FilaMan: rfid_uid_2 probe inconclusive, HTTP %d", code);
    return false;
  }

  // Only the one key, so the document stays tiny whatever the spool carries.
  // A filter keeps a member it names even when the value is null, and drops
  // everything else - which is exactly the difference this has to measure.
  JsonDocument filter;
  filter["items"][0]["rfid_uid_2"] = true;
  JsonDocument doc;
  DeserializationError err =
    deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    logSDf("FilaMan: rfid_uid_2 probe parse error: %s", err.c_str());
    return false;
  }

  JsonArrayConst items = doc["items"].as<JsonArrayConst>();
  if (items.isNull() || items.size() == 0) {
    // An empty library answers nothing about the schema. Left uncached so the
    // first spool the user creates settles it.
    logSD("FilaMan: rfid_uid_2 probe found no spool to look at");
    return false;
  }

  // Present, not filled: on 1.3.1 the key is there and usually null.
  s_slot2_present = jsonHasKey(items[0].as<JsonObjectConst>(), "rfid_uid_2");
  strncpy(s_slot2_probed_for, base_url, sizeof(s_slot2_probed_for) - 1);
  s_slot2_probed_for[sizeof(s_slot2_probed_for) - 1] = '\0';
  logSDf("FilaMan: second rfid slot %s on %s",
         s_slot2_present ? "supported" : "absent", base_url);
  return s_slot2_present;
}

int filamanClearRfidUids(const char* base_url, const char* api_key, int spool_id,
                         uint32_t timeout_ms) {
  if (spool_id <= 0) return -1;

  JsonDocument body;
  body["rfid_uid"] = nullptr;
  // Only named on a server that has the column: a key FilaMan does not know
  // comes back as a validation error and would take the first slot down with
  // it. The probe is cached, so this costs nothing after the first call.
  const bool slot2 = filamanHasRfidSlot2(base_url, api_key, timeout_ms);
  if (!slot2 && !filamanRfidSlot2Known(base_url)) {
    // "No" and "could not tell" come back the same way, and only the first
    // may clear one slot alone. Clearing on an unanswered probe would report
    // an unlink that left the second chip bound - the half unlink this
    // function exists to prevent. Refused instead, and the next attempt
    // probes again.
    logSDf("FilaMan: cannot tell whether spool %d has a second rfid slot, unlink refused",
           spool_id);
    // A probe that never reached the server hands its own code on, so the
    // caller can say "no connection" instead of a bare refusal.
    return s_slot2_probe_code < 0 ? s_slot2_probe_code : -2;
  }
  if (slot2) body["rfid_uid_2"] = nullptr;

  String payload;
  serializeJson(body, payload);
  int code = patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                        payload, timeout_ms);
  logSDf("FilaMan: cleared rfid_uid%s of spool %d, HTTP %d",
         slot2 ? " and rfid_uid_2" : "", spool_id, code);

  // Both slots in one request rather than two, because set_rfid_uids() would
  // otherwise back-fill the primary from the secondary in between and the
  // first PATCH would look as if it had done nothing.
  //
  // The legacy value has to go as well, or the next scan finds the spool
  // through custom_fields and the migration links it straight back.
  if (code == 200) filamanClearLegacyTag(base_url, api_key, spool_id, timeout_ms);
  return code;
}

int filamanPatchExternalId(const char* base_url, const char* api_key, int spool_id,
                           const char* external_id, uint32_t timeout_ms) {
  if (spool_id <= 0 || !external_id || !external_id[0]) return -1;
  JsonDocument body;
  body["external_id"] = external_id;
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

// Spool currently holding this UID, archived ones included, or 0.
static int filamanSpoolHoldingTag(const char* base_url, const char* api_key,
                                  const char* uuid, uint32_t timeout_ms) {
  SpiRamAllocator alloc;
  JsonDocument doc(&alloc);
  if (filamanGetSpoolListJson(base_url, api_key, true, doc, uuid, 20, timeout_ms) != 200)
    return 0;
  for (JsonObjectConst sp : doc.as<JsonArrayConst>()) {
    // Either slot: the search matched on both, and a chip moved from a
    // second flange has to be freed from there too, or the link fails on
    // FilaMan's unique index.
    const char* t  = sp["extra"]["tag"]  | "";
    const char* t2 = sp["extra"]["tag2"] | "";
    if ((t[0]  && strcasecmp(t,  uuid) == 0) ||
        (t2[0] && strcasecmp(t2, uuid) == 0)) return sp["id"] | 0;
  }
  return 0;
}

int filamanLinkRfidUid(const char* base_url, const char* api_key, int spool_id,
                       const char* uuid, char* out_note, size_t note_size,
                       uint32_t timeout_ms) {
  if (out_note && note_size) out_note[0] = '\0';
  if (spool_id <= 0 || !uuid || !uuid[0]) return -1;

  // Plain hex, the same way backendPatchSpoolTag() does it, and for the same
  // reason: FilaMan's own reader writes rfid_uid without separators, and the
  // server side ?search= is a substring match against that. The colon form the
  // scale carries internally went in raw here and broke three things at once -
  // the "already this tag" comparison below never matched, the holder search
  // found nobody so a tag was never taken off its previous spool, and the
  // stored value ended up the odd one out in FilaMan's own database.
  char hex[40];
  tagUidNormalize(uuid, hex, sizeof(hex));
  if (!hex[0]) return -1;

  char old_uid[40] = "";
  {
    SpiRamAllocator alloc;
    JsonDocument doc(&alloc);
    if (filamanGetSpoolJson(base_url, api_key, spool_id, doc, timeout_ms) == 200) {
      // Normalised too: a spool imported from Spoolman still carries the colon
      // form in custom_fields until the migration rewrites it.
      const char* t = doc["extra"]["tag"] | "";
      tagUidNormalize(t, old_uid, sizeof(old_uid));
    }
  }
  if (strcasecmp(old_uid, hex) == 0) return 200;   // already this tag

  int holder = filamanSpoolHoldingTag(base_url, api_key, hex, timeout_ms);
  if (holder && holder != spool_id) {
    int code = filamanPatchRfidUid(base_url, api_key, holder, nullptr, timeout_ms);
    if (code != 200) {
      logSDf("FilaMan: could not free tag from spool %d, HTTP %d", holder, code);
      return code;
    }
    if (out_note && note_size)
      snprintf(out_note, note_size, "took the tag off spool %d", holder);
  }

  if (old_uid[0]) {
    filamanPatchCustomField(base_url, api_key, spool_id, "previous_tag", old_uid, timeout_ms);
  }
  return filamanPatchRfidUid(base_url, api_key, spool_id, hex, timeout_ms);
}

int filamanPatchCustomField(const char* base_url, const char* api_key, int spool_id,
                            const char* key, const char* value, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || spool_id <= 0 || !key || !key[0]) return -1;

  // A PATCH on custom_fields replaces the whole object instead of merging,
  // so everything already there has to be read and sent back along with the
  // new value. Verified on a live instance: without this, last_dried and the
  // Spoolman import data would be wiped on the first write.
  SpiRamAllocator alloc;
  JsonDocument raw(&alloc);
  DeserializationError err = DeserializationError::Ok;
  // In a block of its own, see filamanUnlinkBambuFields().
  {
    BackendHttp get;
    get.begin(String(base_url) + "/api/v1/spools/" + spool_id);
    get.setTimeout(timeout_ms);
    addApiKey(get, api_key);
    int gcode = get.GET();
    if (gcode != 200) {
      get.end();
      logSDf("FilaMan: custom field GET failed, HTTP %d", gcode);
      return gcode;
    }
    err = deserializeJson(raw, get.getStream());
    get.end();
  }
  if (err) {
    logSDf("FilaMan: custom field GET parse error: %s", err.c_str());
    return -2;
  }

  // Same PSRAM allocator as the source document. With the default allocator
  // a large custom_fields object could fail to fit in internal RAM, and
  // ArduinoJson would then drop members silently, which is precisely the data
  // loss this read-modify-write exists to prevent.
  JsonDocument body(&alloc);
  JsonObject cf = body["custom_fields"].to<JsonObject>();
  JsonObjectConst existing = raw["custom_fields"];
  if (!existing.isNull()) {
    for (JsonPairConst kv : existing) {
      if (strcmp(kv.key().c_str(), key) == 0) continue;   // replaced below
      cf[kv.key()] = kv.value();
    }
  } else if (!raw["custom_fields"].isNull()) {
    logSD("FilaMan: custom_fields is not an object, existing values may be lost");
  }
  cf[key] = value ? value : "";

  if (body.overflowed()) {
    logSD("FilaMan: custom_fields copy overflowed, PATCH aborted to avoid data loss");
    return -2;
  }

  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchSpoolJson(const char* base_url, const char* api_key, int spool_id,
                          const String& payload, uint32_t timeout_ms) {
  if (spool_id <= 0) return -1;
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchFilament(const char* base_url, const char* api_key, int filament_id,
                         const String& payload, uint32_t timeout_ms) {
  if (filament_id <= 0) return -1;
  return patchSpool(base_url, api_key, (String("/api/v1/filaments/") + filament_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchFilamentDrying(const char* base_url, const char* api_key, int filament_id,
                               const DryingFill& fill, uint32_t timeout_ms) {
  JsonDocument body;
  if (fill.temp_c > 0) body[FM_DRYING_TEMP_FIELD]  = fill.temp_c;
  if (fill.hours > 0)  body[FM_DRYING_HOURS_FIELD] = fill.hours;
  String payload;
  serializeJson(body, payload);
  return filamanPatchFilament(base_url, api_key, filament_id, payload, timeout_ms);
}

// The filament's custom_fields, read, merged and written back whole - the
// same read-modify-write as filamanPatchCustomField() above, one level up,
// for what belongs to the product rather than to one spool.
int filamanPatchFilamentCustomField(const char* base_url, const char* api_key, int filament_id,
                                    const char* key, const char* value, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || filament_id <= 0 || !key || !key[0]) return -1;
  SpiRamAllocator alloc;
  JsonDocument raw(&alloc);
  DeserializationError err = DeserializationError::Ok;
  // In a block of its own, see filamanUnlinkBambuFields().
  {
    BackendHttp get;
    get.begin(String(base_url) + "/api/v1/filaments/" + filament_id);
    get.setTimeout(timeout_ms);
    addApiKey(get, api_key);
    const int gcode = get.GET();
    if (gcode != 200) {
      get.end();
      logSDf("FilaMan: filament custom field GET failed, HTTP %d", gcode);
      return gcode;
    }
    err = deserializeJson(raw, get.getStream());
    get.end();
  }
  if (err) {
    logSDf("FilaMan: filament custom field GET parse error: %s", err.c_str());
    return -2;
  }
  JsonDocument body(&alloc);
  JsonObject cf = body["custom_fields"].to<JsonObject>();
  JsonObjectConst existing = raw["custom_fields"];
  if (!existing.isNull()) {
    for (JsonPairConst kv : existing) {
      if (strcmp(kv.key().c_str(), key) == 0) continue;   // replaced below
      cf[kv.key()] = kv.value();
    }
  } else if (!raw["custom_fields"].isNull()) {
    logSD("FilaMan: filament custom_fields is not an object, nothing written");
    return -2;
  }
  cf[key] = value ? value : "";
  if (body.overflowed()) {
    logSD("FilaMan: filament custom_fields copy overflowed, PATCH aborted to avoid data loss");
    return -2;
  }
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/filaments/") + filament_id).c_str(),
                    payload, timeout_ms);
}

int filamanReportWeight(const char* base_url, const char* device_token,
                        int spool_id, const char* tag_uuid, float measured_g,
                        uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url)) return -1;
  if (!device_token || !device_token[0]) {
    // Distinct from -1 so the caller can tell "not set up" from "call failed".
    logSD("FilaMan: no device token, weight not reported");
    return FILAMAN_NO_DEVICE_TOKEN;
  }
  if (spool_id <= 0 && (!tag_uuid || !tag_uuid[0])) return -1;

  JsonDocument body;
  if (spool_id > 0)                 body["spool_id"] = spool_id;
  else                              body["tag_uuid"] = tag_uuid;
  body["measured_weight_g"] = roundGrams(measured_g);
  String payload;
  serializeJson(body, payload);

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/devices/scale/weight");
  http.setTimeout(timeout_ms);
  http.addHeader("Authorization", String("Device ") + device_token);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);
  if (code < 200 || code >= 300) {
    String resp = http.getString();
    logSDf("FilaMan: weight report -> HTTP %d: %s", code, resp.substring(0, 120).c_str());
  }
  http.end();
  return (code >= 200 && code < 300) ? 200 : code;
}

int filamanTagScan(const char* base_url, const char* device_token, const char* uid,
                   const char* alt_uid, const char* reader_id, const char* reader_name,
                   const char* format, JsonDocument& doc, uint32_t timeout_ms,
                   DeserializationError* out_err) {
  if (out_err) *out_err = DeserializationError::Ok;
  if (!hasBaseUrl(base_url) || !uid || !uid[0]) return -1;
  if (!device_token || !device_token[0]) {
    // Distinct from -1 so the caller can tell "not set up" from "call failed".
    logSD("FilaMan: no device token, scan not announced");
    return FILAMAN_NO_DEVICE_TOKEN;
  }

  JsonDocument body;
  body["uid"] = uid;
  if (alt_uid && alt_uid[0] && strcmp(alt_uid, uid) != 0) body["alt_uid"] = alt_uid;
  if (reader_id   && reader_id[0])   body["reader_id"] = reader_id;
  if (reader_name && reader_name[0]) body["name"]      = reader_name;
  if (format && format[0]) body["format"] = format;
  String payload;
  serializeJson(body, payload);

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/tag/scan");
  http.setTimeout(timeout_ms);
  http.addHeader("Authorization", String("Device ") + device_token);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);
  if (code <= 0) { http.end(); return code; }

  DeserializationError err = deserializeJson(doc, *http.getStreamPtr());
  http.end();
  if (out_err) *out_err = err;
  if (code < 200 || code >= 300) {
    logSDf("FilaMan: tag scan -> HTTP %d", code);
  }
  // The status is what the caller acts on; an unparseable body is reported
  // through out_err rather than turned into a failure.
  return code;
}

const char* filamanStatusKey(int status_id) {
  static const char* const KEYS[FILAMAN_STATUS_COUNT] = {
    "new", "opened", "drying", "active", "empty", "archived"
  };
  if (status_id < 1 || status_id > FILAMAN_STATUS_COUNT) return nullptr;
  return KEYS[status_id - 1];
}

int filamanSetStatus(const char* base_url, const char* api_key, int spool_id,
                     const char* status_key, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || spool_id <= 0 || !status_key) return -1;

  JsonDocument body;
  body["status"] = status_key;
  String payload;
  serializeJson(body, payload);

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools/" + spool_id + "/status");
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);
  if (code < 200 || code >= 300) {
    String resp = http.getString();
    logSDf("FilaMan: status change -> HTTP %d: %s", code, resp.substring(0, 120).c_str());
  }
  http.end();
  if (code < 200 || code >= 300) return code;

  // The status endpoint only moves the spool to another status; it leaves the
  // remaining weight alone. Spoolman zeroes it in the same PATCH that archives
  // (see spoolmanPatchArchiveSpool), so an archived spool would otherwise still
  // count its old contents as stock on this backend and not on the other one.
  if (strcmp(status_key, "archived") == 0) {
    int z = filamanPatchSpoolFloat(base_url, api_key, spool_id,
                                   "remaining_weight_g", 0.0f, timeout_ms);
    if (z != 200) logSDf("FilaMan: archived but remaining not cleared (HTTP %d)", z);
  }
  return 200;
}

int filamanPatchSpoolFloat(const char* base_url, const char* api_key, int spool_id,
                           const char* field, float value, uint32_t timeout_ms) {
  if (spool_id <= 0 || !field) return -1;
  JsonDocument body;
  body[field] = roundGrams(value);
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchSpoolPrice(const char* base_url, const char* api_key, int spool_id,
                           float price, uint32_t timeout_ms) {
  if (spool_id <= 0 || price < 0.0f) return -1;
  // To the cent, not through roundGrams(): a price is not a weight.
  JsonDocument body;
  body["purchase_price"] = roundf(price * 100.0f) / 100.0f;
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchSpoolFloat2(const char* base_url, const char* api_key, int spool_id,
                            const char* field_a, float value_a,
                            const char* field_b, float value_b, uint32_t timeout_ms) {
  if (spool_id <= 0 || !field_a || !field_b) return -1;
  JsonDocument body;
  body[field_a] = roundGrams(value_a);
  body[field_b] = roundGrams(value_b);
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchFilamentFloat(const char* base_url, const char* api_key, int filament_id,
                              const char* field, float value, uint32_t timeout_ms) {
  if (filament_id <= 0 || !field) return -1;
  JsonDocument body;
  body[field] = roundGrams(value);
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/filaments/") + filament_id).c_str(),
                    payload, timeout_ms);
}

int filamanPatchManufacturerFloat(const char* base_url, const char* api_key, int manufacturer_id,
                                  const char* field, float value, uint32_t timeout_ms) {
  if (manufacturer_id <= 0 || !field) return -1;
  JsonDocument body;
  body[field] = roundGrams(value);
  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key,
                    (String("/api/v1/manufacturers/") + manufacturer_id).c_str(),
                    payload, timeout_ms);
}

int filamanCreateSpool(const char* base_url, const char* api_key, int filament_id,
                       float initial_weight, float spool_weight, float remaining_weight,
                       const char* rfid_uid, int* out_spool_id, uint32_t timeout_ms) {
  if (out_spool_id) *out_spool_id = 0;
  if (!hasBaseUrl(base_url) || filament_id <= 0) return -1;

  JsonDocument body;
  body["filament_id"]            = filament_id;
  // Gross in FilaMan, filament and empty spool together; initial_weight is the
  // net figure the mapping hands out. Unchanged, every copy of a copy lost the
  // empty spool's weight once more.
  body["initial_total_weight_g"] = roundGrams(initial_weight + (spool_weight > 0.0f ? spool_weight : 0.0f));
  body["empty_spool_weight_g"]   = roundGrams(spool_weight);
  body["remaining_weight_g"]     = roundGrams(remaining_weight);
  // A spool that lands on the scale has been unwrapped, and FilaMan would
  // otherwise leave it at its own default.
  body["status_id"] = FILAMAN_STATUS_OPENED;
  // Creating and linking in one request saves a round trip and avoids a spool
  // existing untagged if the follow-up PATCH were to fail.
  if (rfid_uid && rfid_uid[0]) body["rfid_uid"] = rfid_uid;

  String payload;
  serializeJson(body, payload);

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools");
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(payload);

  if (code >= 200 && code < 300) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getString()) && out_spool_id) {
      *out_spool_id = doc["id"] | 0;
    }
    http.end();
    logSDf("FilaMan: spool created, id=%d", out_spool_id ? *out_spool_id : 0);
    return 200;
  }

  String resp = http.getString();
  http.end();
  logSDf("FilaMan: create spool -> HTTP %d: %s", code, resp.substring(0, 120).c_str());
  return code;
}

int filamanGetLocationsJson(const char* base_url, const char* api_key,
                            JsonDocument& out_doc, uint32_t timeout_ms,
                            DeserializationError* out_err) {
  (void)timeout_ms;
  if (out_err) *out_err = DeserializationError::Ok;
  if (!hasBaseUrl(base_url)) return -1;

  // Always fresh here: the picker is exactly where a location just added in
  // the browser should show up.
  if (!fetchLocations(base_url, api_key, true)) return -2;

  // Spoolman answers with a plain array of names, so that is what the picker
  // gets. The ids stay in the cache for the write direction.
  out_doc.clear();
  JsonArray arr = out_doc.to<JsonArray>();
  for (int i = 0; i < s_loc_count; i++) arr.add(s_loc_name[i]);
  return 200;
}

int filamanPatchSpoolLocation(const char* base_url, const char* api_key, int spool_id,
                              const char* location_name, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || spool_id <= 0) return -1;

  JsonDocument body;
  if (!location_name || !location_name[0]) {
    body["location_id"] = nullptr;      // clear, same reasoning as rfid_uid
  } else {
    int id = locationIdByName(location_name);
    if (id <= 0) {
      // Cache cold or the location was created after the last fetch.
      fetchLocations(base_url, api_key, true);
      id = locationIdByName(location_name);
    }
    if (id <= 0) {
      logSDf("FilaMan: unknown location '%s', not written", location_name);
      return -1;
    }
    body["location_id"] = id;
  }

  String payload;
  serializeJson(body, payload);
  return patchSpool(base_url, api_key, (String("/api/v1/spools/") + spool_id).c_str(),
                    payload, timeout_ms);
}

// ============================================================
//  READING
// ============================================================

int filamanGetSpoolJson(const char* base_url, const char* api_key, int spool_id,
                        JsonDocument& out_doc, uint32_t timeout_ms,
                        DeserializationError* out_err) {
  if (out_err) *out_err = DeserializationError::Ok;
  if (!hasBaseUrl(base_url) || spool_id <= 0) return -1;

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/spools/" + spool_id);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  int code = http.GET();
  if (code != 200) { http.end(); return code; }

  SpiRamAllocator alloc;
  JsonDocument raw(&alloc);
  DeserializationError err = deserializeJson(raw, http.getStream());
  http.end();
  if (err) {
    if (out_err) *out_err = err;
    logSDf("FilaMan: spool %d parse error: %s", spool_id, err.c_str());
    return -2;
  }

  // Warms the location cache so mapSpool can turn location_id into a name.
  // Cheap: at most one extra request every five minutes.
  fetchLocations(base_url, api_key, false);

  out_doc.clear();
  mapSpool(raw.as<JsonObjectConst>(), out_doc.to<JsonObject>());
  return 200;
}

// What mapSpool() reads of a spool in a list. The rest of a page, a quarter more
// since FilaMan 2.0 and growing with its filament fields, stays off the heap.
// test_filaman_list_filter.py fails when mapSpool() reads a field not named here.
static void spoolListFilter(JsonDocument& filter) {
  filter["total"] = true;
  JsonObject s = filter["items"].to<JsonArray>().add<JsonObject>();
  for (const char* key : { "id", "remaining_weight_g", "empty_spool_weight_g", "initial_total_weight_g",
                           "status_id", "last_used_at", "created_at", "location_id", "rfid_uid",
                           "rfid_uid_2", "external_id", "last_dried_at" })
    s[key] = true;
  JsonObject cf = s["custom_fields"].to<JsonObject>();
  for (const char* key : { "spoolmanscale_tag", "bambu_rfid_tag_1", "bambu_rfid_tag_2", "last_dried" })
    cf[key] = true;
  cf["spoolman_extra"]["tag"]        = true;
  cf["spoolman_extra"]["last_dried"] = true;

  JsonObject f = s["filament"].to<JsonObject>();
  for (const char* key : { "id", "designation", "material_type", "material_subgroup",
                           "raw_material_weight_g", "default_spool_weight_g", "manufacturer_id", "shop_url",
                           "diameter_mm", FM_DRYING_TEMP_FIELD, FM_DRYING_HOURS_FIELD, FM_FIL_NATIVE_FIELD,
                           FM_FIL_BED_FIELD })
    f[key] = true;
  f["manufacturer"]["name"] = true;
  f["manufacturer"]["empty_spool_weight_g"] = true;
  JsonObject color = f["colors"].to<JsonArray>().add<JsonObject>();
  color["color"]["hex_code"] = true;
  color["color"]["name"] = true;
  color["display_name_override"] = true;
  f["manufacturer_color_name"] = true;
  JsonObject fcf = f["custom_fields"].to<JsonObject>();
  for (const char* key : { "article_number", "bambu_product_code", "drying", "temp_nozzle_min",
                           "temp_nozzle_max", "temp_bed" })
    fcf[key] = true;
}

int filamanGetSpoolListJson(const char* base_url, const char* api_key,
                            bool include_archived, JsonDocument& out_doc,
                            const char* search_term, int page_size,
                            uint32_t timeout_ms, DeserializationError* out_err,
                            bool archived_only) {
  if (out_err) *out_err = DeserializationError::Ok;
  lastListPartial() = false;
  if (!hasBaseUrl(base_url)) return -1;

  // FilaMan rejects page_size above 200 with a validation error, so an
  // inventory larger than that has to be fetched page by page. Spoolman
  // returns everything in one go, which is why nothing upstream expects
  // paging.
  if (page_size <= 0 || page_size > FILAMAN_PAGE_MAX) page_size = FILAMAN_PAGE_MAX;

  out_doc.clear();
  JsonArray dst = out_doc.to<JsonArray>();

  // Warms the location cache so mapSpool can turn location_id into a name.
  fetchLocations(base_url, api_key, false);

  int page = 1;
  int fetched = 0;
  int total = -1;
  size_t progress_bytes = 0;

  SpiRamAllocator filter_alloc;
  JsonDocument filter(&filter_alloc);
  spoolListFilter(filter);
  if (filter.overflowed()) logSD("FilaMan: spool list filter overflowed, fields will be missing");
  const auto only_read = DeserializationOption::Filter(filter);

  // timeout_ms applies to the whole call, not to each page. Without this a
  // 20 second timeout over 20 pages could block the loop for minutes with
  // LVGL never being serviced.
  const uint32_t started_ms = millis();

  while (true) {
    String url = String(base_url) + "/api/v1/spools?page=" + page
               + "&page_size=" + page_size;
    if (include_archived || archived_only) url += "&include_archived=true";
    if (archived_only) { url += "&status_id="; url += FILAMAN_STATUS_ARCHIVED; }
    if (search_term && search_term[0]) {
      url += "&search=";
      url += urlEncodeQuery(search_term);
    }

    uint32_t elapsed = millis() - started_ms;
    if (elapsed >= timeout_ms) {
      logSDf("FilaMan: spool list timed out after %d of %d spools", fetched, total);
      lastListPartial() = true;
      break;   // keep what was fetched, the caller sees a shorter list
    }

    BackendHttp http;
    http.begin(url);
    http.setTimeout(timeout_ms - elapsed);
    addApiKey(http, api_key);
    int code = http.GET();
    if (code != 200) { http.end(); out_doc.clear(); return code; }

    SpiRamAllocator alloc;
    JsonDocument raw(&alloc);
    // Wrapped only while somebody is listening. progress_bytes carries the
    // count from one page into the next, so a paged inventory adds up instead
    // of restarting the counter on every request.
    DeserializationError err = DeserializationError::Ok;
    if (httpProgressActive()) {
      HttpProgressStream ps(http.getStream(), progress_bytes);
      err = deserializeJson(raw, ps, only_read);
      progress_bytes = ps.total();
    } else {
      err = deserializeJson(raw, http.getStream(), only_read);
    }
    http.end();
    if (err) {
      if (out_err) *out_err = err;
      logSDf("FilaMan: spool list page %d parse error: %s", page, err.c_str());
      out_doc.clear();
      return -2;
    }

    // FilaMan wraps lists in {items, page, page_size, total}, Spoolman
    // returns a bare array. Unwrap so callers see what they expect.
    JsonArrayConst items = raw["items"].isNull() ? raw.as<JsonArrayConst>()
                                                 : raw["items"].as<JsonArrayConst>();
    if (total < 0) total = raw["total"] | (int)items.size();

    for (JsonVariantConst v : items) {
      mapSpool(v.as<JsonObjectConst>(), dst.add<JsonObject>());
    }
    fetched += (int)items.size();

    // A search is expected to be small, one page is enough.
    if (search_term && search_term[0]) break;
    if (items.size() == 0) break;
    if (total >= 0 && fetched >= total) break;
    if (page >= FILAMAN_MAX_PAGES) {
      logSDf("FilaMan: stopped after %d pages, %d of %d spools fetched",
             page, fetched, total);
      lastListPartial() = true;
      break;
    }
    page++;
  }

  if (page > 1) logSDf("FilaMan: fetched %d spools over %d pages", fetched, page);
  return 200;
}

// ============================================================
//  DEVICE AUTO-ASSIGN
// ============================================================

int filamanDeviceId() {
  const char* tok = filamanDeviceToken();
  if (!tok || strncmp(tok, "dev.", 4) != 0) return 0;
  const int id = atoi(tok + 4);
  return (id > 0) ? id : 0;
}

int filamanGetDeviceAutoAssign(const char* base_url, const char* api_key,
                               int device_id, bool* out_enabled,
                               int* out_timeout_s, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || device_id <= 0) return -1;

  // There is no GET for a single device, only the list.
  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/admin/devices?page_size=" + FILAMAN_PAGE_MAX);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  int code = http.GET();
  if (code != 200) {
    String resp = http.getString();
    logSDf("FilaMan: GET admin/devices -> HTTP %d: %s", code, resp.substring(0, 120).c_str());
    http.end();
    return code;
  }

  // Three keys out of a record that also carries scopes, timestamps and the
  // token hash. Filtering keeps a list of devices off the heap entirely.
  JsonDocument filter;
  JsonObject fi = filter["items"].to<JsonArray>().add<JsonObject>();
  fi["id"] = true;
  fi["auto_assign_enabled"] = true;
  fi["auto_assign_timeout"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    logSDf("FilaMan: device list parse error: %s", err.c_str());
    return -2;
  }

  for (JsonObjectConst d : doc["items"].as<JsonArrayConst>()) {
    if ((d["id"] | 0) != device_id) continue;
    if (out_enabled)   *out_enabled   = d["auto_assign_enabled"] | false;
    if (out_timeout_s) *out_timeout_s = d["auto_assign_timeout"] | 60;
    return 200;
  }

  // The token names a device the list does not contain, which happens after
  // the device was deleted in FilaMan but the token still sits in NVS.
  logSDf("FilaMan: device %d is not in the admin device list", device_id);
  return 404;
}

int filamanSetDeviceAutoAssign(const char* base_url, const char* api_key,
                               int device_id, const bool* enabled,
                               const int* timeout_s, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || device_id <= 0) return -1;
  if (!enabled && !timeout_s) return -1;

  String body = "{";
  if (enabled) {
    body += "\"auto_assign_enabled\":";
    body += (*enabled ? "true" : "false");
  }
  if (timeout_s) {
    if (enabled) body += ",";
    body += "\"auto_assign_timeout\":";
    body += *timeout_s;
  }
  body += "}";

  BackendHttp http;
  http.begin(String(base_url) + "/api/v1/admin/devices/" + device_id);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  http.addHeader("Content-Type", "application/json");
  int code = http.PUT(body);
  if (code < 200 || code >= 300) {
    String resp = http.getString();
    logSDf("FilaMan: PUT admin/devices/%d %s -> HTTP %d: %s",
           device_id, body.c_str(), code, resp.substring(0, 120).c_str());
  }
  http.end();
  return (code >= 200 && code < 300) ? 200 : code;
}

// ------------------------------------------------------------
//  AMS SLOTS
// ------------------------------------------------------------

// The filter both calls share. Written once because the two only differ in
// how much of it they use, and a second copy would drift.
static void buildDisplayFilter(JsonDocument& filter, bool with_slots) {
  JsonObject p = filter["printers"].to<JsonArray>().add<JsonObject>();
  p["id"]        = true;
  p["name"]      = true;
  p["connected"] = true;
  if (!with_slots) return;

  // What the printer is doing. state is a bare word; job is null on some
  // drivers while nothing runs, FilaMan 2.3 sends it with zeros instead.
  p["state"] = true;
  JsonObject j = p["job"].to<JsonObject>();
  j["progress"]          = true;
  j["remaining_seconds"] = true;
  j["layer"]             = true;
  j["total_layers"]      = true;

  JsonObject u = p["ams"].to<JsonArray>().add<JsonObject>();
  u["ams_id"]      = true;
  u["kind"]        = true;
  // Which hardware: "ams_2_pro" and the like. Absent before the display API
  // carried it, and null where the driver does not report it.
  u["model"]       = true;
  u["label"]       = true;
  u["temperature"]    = true;
  u["humidity"]       = true;
  // Since the driver reports both, humidity carries the percentage and this
  // carries Bambu's 1 to 5 step. Reading it beats guessing from the number.
  u["humidity_level"] = true;
  // null unless a cycle is really running, since 1.3.3.
  JsonObject dr = u["drying"].to<JsonObject>();
  dr["status"]      = true;
  dr["target_temp"] = true;
  dr["time"]        = true;

  JsonObject sl = u["slots"].to<JsonArray>().add<JsonObject>();
  sl["slot"]              = true;
  sl["empty"]             = true;
  sl["active"]            = true;
  // "left" or "right" on a dual-nozzle printer: the hotend this bay is
  // loaded in. Absent on servers before the field, null on one nozzle.
  sl["extruder"]          = true;
  sl["color"]             = true;
  sl["color_name"]        = true;
  sl["material"]          = true;
  sl["spool_id"]          = true;
  sl["remaining_percent"] = true;
  // "printer" or "filaman": a 0 the printer guessed is not an empty spool.
  sl["remaining_source"]  = true;
  sl["remaining_grams"]   = true;
  sl["backup_of"]         = true;
  // The nozzle range of whatever sits in the bay. Two more numbers in an
  // answer that is already 4 kB, and they save the detail card a second
  // request - the spool route does not carry them at all, they come from the
  // printer profile.
  sl["nozzle_min"]        = true;
  sl["nozzle_max"]        = true;
}

// GET on the display endpoint, filtered. Kept local: the answer is a few
// kilobytes and every caller here wants the same handling.
static int getDisplay(const char* base_url, const char* api_key, const char* path,
                      JsonDocument& doc, JsonDocument& filter, uint32_t timeout_ms) {
  BackendHttp http;
  if (!http.begin(String(base_url) + path)) return -1;
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);

  int code = http.GET();
  if (code != 200) {
    http.end();
    return code;
  }
  DeserializationError err =
    deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    logSDf("FilaMan: answer of %s did not parse (%s)", path, err.c_str());
    return -2;
  }
  return 200;
}

int filamanGetJson(const char* base_url, const char* api_key, const char* path,
                   JsonDocument& doc, JsonDocument& filter, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || !path) return -1;
  return getDisplay(base_url, api_key, path, doc, filter, timeout_ms);
}

int filamanPostJson(const char* base_url, const char* api_key, const char* path,
                    const String& body, JsonDocument& answer, uint32_t timeout_ms) {
  if (!hasBaseUrl(base_url) || !path) return -1;
  BackendHttp http;
  http.begin(String(base_url) + path);
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  http.addHeader("Content-Type", "application/json");
  const int code = http.POST(body);
  const String resp = http.getString();
  http.end();
  if (code < 200 || code >= 300) {
    logSDf("FilaMan: POST %s -> HTTP %d: %s", path, code, resp.substring(0, 120).c_str());
    return code;
  }
  deserializeJson(answer, resp);
  return 200;
}

int filamanGetStreamed(const char* base_url, const char* api_key, const char* path,
                       uint32_t timeout_ms, FilamanBodyReader read, void* ctx) {
  if (!hasBaseUrl(base_url) || !path || !read) return -1;
  BackendHttp http;
  if (!http.begin(String(base_url) + path)) return -1;
  http.setTimeout(timeout_ms);
  addApiKey(http, api_key);
  const int code = http.GET();
  if (code != 200) {
    http.end();
    return code;
  }
  const bool ok = read(*http.getStreamPtr(), ctx);
  http.end();
  return ok ? 200 : -2;
}

String filamanUrlEncode(const char* s) { return urlEncodeQuery(s); }

const char* filamanFilamentArticle(JsonObjectConst fil) { return articleNumber(fil); }

int filamanGetAmsState(const char* base_url, const char* api_key, int printer_id,
                       AmsSlotState& out, uint32_t timeout_ms) {
  amsSlotStateClear(out);
  if (!hasBaseUrl(base_url) || printer_id <= 0) return -1;

  char path[96];
  snprintf(path, sizeof(path), "/api/v1/display/printers/%d?fields=full", printer_id);

  JsonDocument filter;
  buildDisplayFilter(filter, true);

  JsonDocument doc;
  int code = getDisplay(base_url, api_key, path, doc, filter, timeout_ms);
  if (code != 200) return code;

  // The single printer route answers in the same envelope as the list, so
  // the first entry is the printer asked for.
  JsonObjectConst pr = doc["printers"][0].as<JsonObjectConst>();
  if (pr.isNull()) {
    logSDf("FilaMan: display has no printer %d", printer_id);
    return -2;
  }

  out.printer_id = pr["id"] | printer_id;
  strncpy(out.printer, pr["name"] | "", sizeof(out.printer) - 1);
  strncpy(out.state, pr["state"] | "", sizeof(out.state) - 1);

  // The job as FilaMan's Bambu driver reports it, in seconds where the
  // others count minutes. Stored as reported and checked for sense only:
  // whether it is shown is amsJobShown()'s call (ams_job.h), because the
  // values outlive the job. A float is read as well as an integer.
  JsonVariantConst job = pr["job"];
  out.job_percent = AMS_JOB_NA;
  if (!job.isNull()) {
    const long pct = jsonLongOr(job["progress"], AMS_JOB_NA);
    if (pct >= 0 && pct <= 100) out.job_percent = (int8_t)pct;
    out.job_remain_min = amsJobMinutesFromSeconds(jsonLongOr(job["remaining_seconds"], AMS_JOB_NA));
    amsJobSetLayers(out, jsonLongOr(job["layer"], AMS_JOB_NA),
                    jsonLongOr(job["total_layers"], AMS_JOB_NA));
  }
  // connected is null while no driver has ever reported, which is not the
  // same as false: the first says the backend does not know, the second says
  // the printer is not answering. The screen says which.
  JsonVariantConst conn = pr["connected"];
  out.conn_known = !conn.isNull();
  out.connected  = conn | false;

  int left_out = 0;
  for (JsonVariantConst uv : pr["ams"].as<JsonArrayConst>()) {
    JsonObjectConst u = uv.as<JsonObjectConst>();
    const char* kind = u["kind"] | "ams";
    const bool  is_ext = (strcmp(kind, "external") == 0);
    // Not a break: the external holder comes after the units that did not
    // fit, and it has a place of its own.
    if (!amsUnitHasRoom(out, is_ext)) {
      left_out++;
      continue;
    }
    AmsSlotUnit& dst = out.unit[out.unit_count];
    dst = AmsSlotUnit{};

    dst.ams_id = (uint8_t)(u["ams_id"] | 0);
    dst.is_ext = is_ext;
    dst.is_ht  = (strcmp(kind, "ams_ht") == 0);
    // The model where the display API names it. Up to FilaMan 1.3.7 it does
    // not, and then the kind is all there is: it tells an AMS HT apart, while
    // an AMS 2 Pro and a first generation unit both arrive as "ams" and stay
    // UNKNOWN - so the card offers no drying for the whole unit there.
    const char* model = u["model"] | "";
    dst.model  = amsModelFromModuleType(model);
    if (dst.model == AMS_MODEL_UNKNOWN && dst.is_ht) dst.model = AMS_MODEL_AMS_HT;
    if (sd_verbose) {
      logSDf("[verbose] FilaMan: unit %d kind=%s model=%s -> %d", (int)dst.ams_id,
             kind, model[0] ? model : "-", (int)dst.model);
    }

    // A name the user gave the unit. "AMS A" and "External" are FilaMan's
    // own generated labels, and repeating those would put an untranslated
    // string on the screen where the view has a translated one.
    const char* label = u["label"] | "";
    if (label[0] && strncmp(label, "AMS ", 4) != 0 &&
        strcmp(label, "External") != 0 && strncmp(label, "HT", 2) != 0) {
      strncpy(dst.label, label, sizeof(dst.label) - 1);
    }

    JsonVariantConst hum = u["humidity"];
    JsonVariantConst lvl = u["humidity_level"];
    if (hum.isNull() && lvl.isNull()) {
      dst.humidity = AMS_HUMIDITY_NA;
    } else if (hum.isNull()) {
      // Only the step arrived, so there is nothing to guess about.
      int l = lvl.as<int>();
      dst.humidity_is_level = (l > 0 && l <= 5);
      dst.humidity = dst.humidity_is_level ? (int8_t)l : AMS_HUMIDITY_NA;
    } else {
      int h = hum.as<int>();
      // A percentage below six once read as a step, which turned a very dry
      // AMS into "step 5". When the server states the step separately, the
      // number here is the percentage and needs no interpretation.
      dst.humidity_is_level = lvl.isNull() && (h > 0 && h <= 5);
      if (h < 0 || h > 100) h = AMS_HUMIDITY_NA;
      dst.humidity = (int8_t)h;
    }

    JsonVariantConst tmp = u["temperature"];
    dst.temp_c10 = tmp.isNull() ? AMS_TEMP_NA
                                : (int16_t)lroundf(tmp.as<float>() * 10.0f);

    // Present only while a cycle runs. The units of "time" are not written
    // down anywhere; minutes is what the figure looks like next to a Bambu
    // drying cycle, and it is labelled as such on screen so a wrong guess
    // shows itself rather than misleading quietly.
    JsonVariantConst dry = u["drying"];
    dst.drying       = !dry.isNull();
    dst.dry_target_c = AMS_REMAIN_NA;
    dst.dry_minutes  = AMS_REMAIN_NA;
    if (dst.drying) {
      int t = dry["target_temp"] | AMS_REMAIN_NA;
      if (t < 0 || t > 127) t = AMS_REMAIN_NA;
      dst.dry_target_c = (int8_t)t;
      int m = dry["time"] | AMS_REMAIN_NA;
      if (m < 0 || m > INT16_MAX) m = AMS_REMAIN_NA;
      dst.dry_minutes = (int16_t)m;
    }

    // Both values are live MQTT readings that FilaMan does not persist, so a
    // printer it cannot currently reach reports them as null while the bays
    // still come back from the database. That asymmetry looks like a bug in
    // the scale, so the raw pair is logged next to the connected flag: it is
    // the difference between "the printer is not talking" and "this AMS does
    // not measure humidity".
    logSDf("[verbose] FilaMan: unit %d kind=%s hum=%s temp=%s (printer connected=%d)",
           (int)dst.ams_id, kind,
           hum.isNull() ? "null" : String(hum.as<int>()).c_str(),
           tmp.isNull() ? "null" : String(tmp.as<float>(), 1).c_str(),
           (int)out.connected);

    for (JsonVariantConst sv : u["slots"].as<JsonArrayConst>()) {
      if (dst.tray_count >= AMS_MAX_TRAYS) break;
      JsonObjectConst sl = sv.as<JsonObjectConst>();
      AmsSlotTray& t = dst.tray[dst.tray_count];
      t = AmsSlotTray{};

      t.tray_id = (uint8_t)(sl["slot"] | dst.tray_count);
      t.exists  = !(sl["empty"] | true);
      t.active  = sl["active"] | false;
      t.hotend  = amsHotendFromWord(sl["extruder"] | "");
      t.spool_id = sl["spool_id"] | 0;
      strncpy(t.name, sl["material"] | "", sizeof(t.name) - 1);
      // Cleaned here rather than where it is drawn. "Charcoal (11101)" is
      // exactly AMS_COLOR_NAME_MAX characters, so a plain copy stored
      // "Charcoal (11101" and the closing bracket the stripper looks for
      // was already gone by the time anyone looked.
      colorNameClean(sl["color_name"] | "", t.color_name, sizeof(t.color_name));
      // A label like "B2", and null when this bay has no partner.
      strncpy(t.backup_of, sl["backup_of"] | "", sizeof(t.backup_of) - 1);

      // Only an occupied bay has a colour worth drawing; an empty one
      // carries the placeholder #202020, a real colour in the JSON and not on
      // any spool. FilaMan's display service cuts the colour to "#RRGGBB", so
      // a clear spool arrives here as whatever its filament is filed under -
      // the alpha is gone before it leaves the server.
      if (t.exists) spoolColorParse(sl["color"] | "", &t.color);

      // A percentage FilaMan took from the printer is a reading only for a
      // spool with a chip, and FilaMan's own rfid flag cannot tell: it counts
      // the 32 zeros Bambu sends for a spool without one as a chip. So a 0
      // from the printer is "unknown" here; a 0 FilaMan weighed itself stays.
      const bool from_printer = strcmp(sl["remaining_source"] | "", "printer") == 0;
      t.remain = amsPrinterRemain(sl["remaining_percent"] | AMS_REMAIN_NA, !from_printer);

      int grams = sl["remaining_grams"] | AMS_REMAIN_NA;
      if (grams < 0 || grams > INT16_MAX) grams = AMS_REMAIN_NA;
      t.remain_g = (int16_t)grams;

      // A profile with a single setpoint reports the same number twice; the
      // view shows one figure then rather than a range of nothing.
      int nmin = sl["nozzle_min"] | AMS_REMAIN_NA;
      int nmax = sl["nozzle_max"] | AMS_REMAIN_NA;
      if (nmin <= 0 || nmin > 600) nmin = AMS_REMAIN_NA;
      if (nmax <= 0 || nmax > 600) nmax = AMS_REMAIN_NA;
      t.nozzle_min = (int16_t)nmin;
      t.nozzle_max = (int16_t)nmax;

      dst.tray_count++;
    }
    out.unit_count++;
  }

  if (left_out > 0) {
    logSDf("FilaMan: printer %d has %d AMS unit(s) beyond the %d shown, left out",
           printer_id, left_out, AMS_MAX_UNITS);
  }
  out.ams_exists = (out.unit_count > 0);
  out.valid = true;
  static uint32_t logged = UINT32_MAX;
  if (amsFetchLogKey(printer_id, out) != logged) {
    logged = amsFetchLogKey(printer_id, out);
    logSDf("FilaMan: AMS of printer %d, %d unit(s), connected=%d",
           printer_id, (int)out.unit_count, (int)out.connected);
  }
  return 200;
}

int filamanListPrinters(const char* base_url, const char* api_key,
                        AmsPrinterList& out, uint32_t timeout_ms) {
  out = AmsPrinterList{};
  if (!hasBaseUrl(base_url)) return -1;

  JsonDocument filter;
  buildDisplayFilter(filter, false);

  JsonDocument doc;
  int code = getDisplay(base_url, api_key, "/api/v1/display?fields=slots",
                        doc, filter, timeout_ms);
  if (code != 200) return code;

  for (JsonVariantConst pv : doc["printers"].as<JsonArrayConst>()) {
    if (out.count >= AMS_MAX_PRINTERS) {
      logSDf("FilaMan: more than %d printers, rest ignored", AMS_MAX_PRINTERS);
      break;
    }
    JsonObjectConst po = pv.as<JsonObjectConst>();
    int id = po["id"] | 0;
    if (id <= 0) continue;
    AmsPrinter& dst = out.p[out.count];
    dst = AmsPrinter{};
    dst.id = id;
    strncpy(dst.name, po["name"] | "", sizeof(dst.name) - 1);
    // The endpoint only reports active printers, so anything listed counts.
    dst.active = true;
    dst.online = po["connected"] | false;
    out.count++;
  }

  logSDf("FilaMan: %d printer(s) from the display endpoint", (int)out.count);
  return 200;
}
