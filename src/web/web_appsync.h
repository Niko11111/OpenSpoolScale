#pragma once

#include <WebServer.h>

// The routes the phone app talks to (see services/app_store.h):
//   GET  /api/app/status   what the scale holds
//   GET  /api/app/changes  changes made on the scale, not yet collected
//   POST /api/app/sync     one part of the app's snapshot
void webAppSyncRoutes(WebServer &srv);
