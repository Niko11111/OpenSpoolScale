#include "ams_job_row.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "services/ams_job.h"
#include "ui/theme.h"

// Last: its T() macro collides with ArduinoJson's template parameter.
#include "lang.h"

// Inside the row: the layer count's top, the bar's top and height, and the
// air between the two.
#define AJR_LABEL_DY  2
#define AJR_BAR_DY    9
#define AJR_BAR_H     6
#define AJR_GAP       12
#define AJR_PCT_MAX   100

static lv_obj_t* s_layers = nullptr;
static lv_obj_t* s_bar    = nullptr;
static bool      s_shown  = false;
// The end time on screen, 0 for none. Held between fetches so it moves only
// when the printer's minutes really moved (amsJobEndKeep()).
static time_t    s_end    = 0;
// The text the layer label was sized for, so the bar is placed after it.
static lv_coord_t s_layers_w = 0;

// ---- line 1 ------------------------------------------------------------

static void appendPart(char* what, size_t n, const char* part) {
  if (!part[0]) return;
  const size_t len = strlen(what);
  if (len + 1 >= n) return;
  snprintf(what + len, n - len, "%s%s", len ? " - " : "", part);
}

static void remainText(char* buf, size_t n, int16_t minutes) {
  char fh[16], fm[16];
  copyT(fh, sizeof(fh), STR_AMSV_REMAIN_H);
  copyT(fm, sizeof(fm), STR_AMSV_REMAIN_MIN);
  amsJobFormatRemain(buf, n, minutes, fh, fm);
}

static void clockText(char* buf, size_t n, const AmsJobEnd& e) {
  if (e.kind == AMS_JOB_END_PAUSED) {
    copyT(buf, n, STR_AMSV_CLOCK_NONE);
    return;
  }
  char fmt[16];
  copyT(fmt, sizeof(fmt), STR_AMSV_CLOCK);
  snprintf(buf, n, fmt, e.hour, e.minute);
}

// The day in the order the scale writes dates everywhere else (g_date_fmt),
// without the year: an end two days out is never in another year's doubt.
static void dayText(char* buf, size_t n, const AmsJobEnd& e) {
  if (g_date_fmt == DATE_FMT_US)       snprintf(buf, n, "%02d/%02d", e.mon, e.mday);
  else if (g_date_fmt == DATE_FMT_ISO) snprintf(buf, n, "%02d-%02d", e.mon, e.mday);
  else                                 snprintf(buf, n, "%02d.%02d.", e.mday, e.mon);
}

static void endText(char* buf, size_t n, const AmsJobEnd& e) {
  buf[0] = '\0';
  if (e.kind == AMS_JOB_END_NONE) return;
  char clock[16], when[32], fmt[24];
  clockText(clock, sizeof(clock), e);
  if (e.kind == AMS_JOB_END_TOMORROW) {
    copyT(fmt, sizeof(fmt), STR_AMSV_END_TOMORROW);
    snprintf(when, sizeof(when), fmt, clock);
  } else if (e.kind == AMS_JOB_END_LATER) {
    char day[12];
    dayText(day, sizeof(day), e);
    snprintf(when, sizeof(when), "%s %s", day, clock);
  } else {
    snprintf(when, sizeof(when), "%s", clock);
  }
  copyT(fmt, sizeof(fmt), STR_AMSV_END_AT);
  snprintf(buf, n, fmt, when);
}

static bool jobShown(const AmsJobShown& j) {
  return j.percent >= 0 || j.remain_min >= 0 || j.layers > 0;
}

void amsJobAppendTimes(char* what, size_t n, const AmsSlotState& s) {
  const AmsJobShown j = amsJobShown(s);
  if (!jobShown(j)) {
    s_end = 0;
    return;
  }
  const bool   paused = printerActivity(s.state) == PRINTER_PAUSED;
  const time_t now    = time(nullptr);
  s_end = amsJobEndKeep(s_end, amsJobEndFrom(now, j, paused));
  char part[40];
  remainText(part, sizeof(part), j.remain_min);
  appendPart(what, n, part);
  endText(part, sizeof(part), amsJobEnd(now, s_end, paused));
  appendPart(what, n, part);
}

// ---- line 2 ------------------------------------------------------------

static bool buildRow(lv_obj_t* scr) {
  if (s_layers && s_bar) return true;
  if (!s_layers) s_layers = lv_label_create(scr);
  if (!s_bar)    s_bar    = lv_bar_create(scr);
  if (!s_layers || !s_bar) return false;
  lv_obj_set_style_text_font(s_layers, UI_FONT_SMALL, 0);
  lv_obj_set_style_text_color(s_layers, lv_color_hex(UI_COL_CAPTION), 0);
  lv_obj_set_style_bg_color(s_bar, lv_color_hex(UI_COL_RULE), LV_PART_MAIN);
  lv_obj_set_style_radius(s_bar, AJR_BAR_H / 2, LV_PART_MAIN);
  lv_obj_set_style_radius(s_bar, AJR_BAR_H / 2, LV_PART_INDICATOR);
  lv_obj_clear_flag(s_bar, LV_OBJ_FLAG_CLICKABLE);
  lv_bar_set_range(s_bar, 0, AJR_PCT_MAX);
  return true;
}

void amsJobRowPlace(const AmsJobRowArea& a) {
  if (!s_layers || !s_bar) return;
  const int bar_x = s_layers_w > 0 ? a.left + s_layers_w + AJR_GAP : a.left;
  lv_obj_set_pos(s_layers, a.left, a.y + AJR_LABEL_DY);
  lv_obj_set_pos(s_bar, bar_x, a.y + AJR_BAR_DY);
  lv_obj_set_size(s_bar, a.right - bar_x, AJR_BAR_H);
}

// The bar's fill: the server's percentage, else the layers' share.
static int barValue(const AmsJobShown& j) {
  if (j.percent >= 0) return j.percent;
  if (j.layers > 0) return (int)((long)j.layer * AJR_PCT_MAX / j.layers);
  return 0;
}

static void setLayers(const AmsJobShown& j) {
  if (j.layers <= 0) {
    lv_obj_add_flag(s_layers, LV_OBJ_FLAG_HIDDEN);
    s_layers_w = 0;
    return;
  }
  char fmt[12], txt[24];
  copyT(fmt, sizeof(fmt), STR_AMSV_PRN_OF);
  snprintf(txt, sizeof(txt), fmt, (int)j.layer, (int)j.layers);
  lv_label_set_text(s_layers, txt);
  lv_obj_clear_flag(s_layers, LV_OBJ_FLAG_HIDDEN);
  s_layers_w = lv_txt_get_width(txt, (uint32_t)strlen(txt), UI_FONT_SMALL, 0, LV_TEXT_FLAG_NONE);
}

void amsJobRowUpdate(lv_obj_t* scr, const AmsSlotState& s, const AmsJobRowArea& a) {
  const AmsJobShown j = amsJobShown(s);
  if (!jobShown(j) || !scr || !buildRow(scr)) {
    amsJobRowHide();
    return;
  }
  const bool paused = printerActivity(s.state) == PRINTER_PAUSED;
  setLayers(j);
  lv_obj_set_style_bg_color(s_bar, lv_color_hex(paused ? UI_COL_WARN : UI_COL_ACCENT),
                            LV_PART_INDICATOR);
  lv_bar_set_value(s_bar, barValue(j), LV_ANIM_OFF);
  lv_obj_clear_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
  s_shown = true;
  amsJobRowPlace(a);
}

int amsJobRowHeight() { return s_shown ? AMS_JOB_ROW_H : 0; }

void amsJobRowHide() {
  s_shown = false;
  if (s_layers) lv_obj_add_flag(s_layers, LV_OBJ_FLAG_HIDDEN);
  if (s_bar)    lv_obj_add_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
}

void amsJobRowForget() {
  s_layers   = nullptr;
  s_bar      = nullptr;
  s_shown    = false;
  s_end      = 0;
  s_layers_w = 0;
}
