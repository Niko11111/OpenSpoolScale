#pragma once

#include <Arduino.h>
#include <WebServer.h>

// The section Spools & scale of the settings page (page_config_scale.cpp):
// the card with the rows of the settings table's section SEC_SCALE, its
// script, and the routes it adds, POST /api/bag and POST /api/lumode, plus the
// RS485 cell's maintenance routes (page_scale_rs485.h).
// page_config.cpp calls all three.
void configScaleCard(String& h);
void configScaleScript(String& h);
void configScaleRoutes(WebServer& srv);
