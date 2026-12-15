#pragma once

#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>

// ============================================================
//  APP INVENTORY - the fourth backend
//
//  The inventory lives in the Anycubic NFC phone app. While that app is open
//  on the same network it pushes a snapshot of its inventory to the scale
//  (POST /api/app/sync), and the scale keeps it in flash. From then on the
//  scale works without the phone: it reads, weighs, links tags and moves
//  spools against this copy.
//
//  The copy answers the Spoolman REST calls the firmware already makes. The
//  backend is therefore "Spoolman with the address app://local": every
//  spoolman_api function that would open a socket asks appStoreUrl() first
//  and, for this address, is served from here instead. All of the lookup,
//  weighing and tag code above that layer stays as it is.
//
//  What the scale changed since the last sync is remembered per spool
//  (the "dirty" set). The app collects it with GET /api/app/changes, applies
//  it to its own database and confirms it with the next snapshot (ack).
//  A spool with an unconfirmed change is never overwritten by a snapshot, so
//  a weighing made while the phone was away cannot be lost.
//
//  Not served: creating spools and filaments (the app owns the catalogue).
//  Those calls answer 501.
// ============================================================

// The base URL the app backend uses, and the host word that selects it.
#define APP_STORE_BASE  "app://local"
#define APP_STORE_HOST  "app"

// True for an address that belongs to the app backend.
bool appStoreUrl(const char* url);

// Mounts the flash partition and loads the small index. Safe to call twice.
bool appStoreInit();

// One emulated Spoolman request. `path` is everything after the base URL,
// "/api/v1/spool?allow_archived=false". Returns the HTTP code a Spoolman
// would have answered with. A JSON answer, when there is one, goes to
// `answer`; `filter` is applied to each stored spool the way a filter on
// deserializeJson() would.
int appStoreRequest(const char* method, const char* path, const char* body,
                    JsonDocument* answer, JsonDocument* filter = nullptr);

// Active spools and the highest id among them, for the inventory stamp.
int appStoreActiveCount(int* out_witness_id);

// What changed on the scale and is not confirmed yet: {"seq":N,"changes":[spool,...]}.
void appStoreChanges(JsonDocument& out);

// One part of a snapshot, as sent by the app:
//   {"begin":bool,"end":bool,"ack":N,"locations":[...],"spools":[...]}
// Spools left out between begin and end are removed at end. Returns 200,
// or 400 for a body that is not usable.
int appStoreSyncPart(JsonObjectConst in, JsonDocument& out);

// For the status page and the log.
struct AppStoreInfo {
  bool     ready;
  int      spools;       // all stored, archived ones included
  int      dirty;        // changes the app has not collected yet
  uint32_t synced_at;    // seconds since boot of the last finished snapshot, 0 never
};
void appStoreInfo(AppStoreInfo* out);
