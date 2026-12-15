#include "web/web_appsync.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "hardware/sd_logger.h"
#include "services/app_store.h"
#include "services/backend.h"
#include "web/web_access.h"

// GATE_CONFIG: this replaces the inventory the scale works with, which is a
// configuration change and honours the web password where one is set. The app
// is not a browser, so it sends no Origin header and passes the cross-site
// test; the Host test still applies and the scale's own name or IP is fine.

static void sendJson(WebServer &srv, int code, JsonDocument &doc) {
  String out;
  serializeJson(doc, out);
  srv.send(code, "application/json", out);
}

void webAppSyncRoutes(WebServer &srv) {
  srv.on("/api/app/status", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, "App inventory")) return;
    AppStoreInfo info;
    appStoreInfo(&info);
    JsonDocument d;
    d["app"]     = 1;   // lets the app tell a scale that knows this protocol
    d["ready"]   = info.ready;
    d["active"]  = appStoreUrl(backendBaseUrl());
    d["spools"]  = info.spools;
    d["dirty"]   = info.dirty;
    d["syncedAt"] = info.synced_at;
    sendJson(srv, 200, d);
  });

  srv.on("/api/app/changes", HTTP_GET, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, "App inventory")) return;
    JsonDocument d;
    appStoreChanges(d);
    sendJson(srv, 200, d);
  });

  srv.on("/api/app/sync", HTTP_POST, [&srv]() {
    if (!webRequire(srv, GATE_CONFIG, "App inventory")) return;
    if (!srv.hasArg("plain")) {
      srv.send(400, "application/json", "{\"error\":\"no body\"}");
      return;
    }
    JsonDocument in;
    if (deserializeJson(in, srv.arg("plain"))) {
      srv.send(400, "application/json", "{\"error\":\"bad json\"}");
      return;
    }
    JsonDocument out;
    const int code = appStoreSyncPart(in.as<JsonObjectConst>(), out);
    if (code != 200) out["error"] = code == 507 ? "flash full" : "not ready";
    sendJson(srv, code, out);
  });
}
