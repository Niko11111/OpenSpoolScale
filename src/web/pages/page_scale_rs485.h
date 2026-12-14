#pragma once

#include <WebServer.h>

// The maintenance routes for exploring an RS485 load cell on J7: status,
// survey, the loop's pace for the cell, and a step capture. No page of their
// own; configScaleRoutes() registers them. All behind GATE_MAINT, like the
// logs: they are diagnostics, and the survey holds the loop for a second.
void scaleRs485Routes(WebServer &srv);
