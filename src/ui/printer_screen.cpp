#include "printer_screen.h"
#include "navigation.h"
#include "app/app_state.h"
#include "app/deferred_actions.h"
#include "app/label_server.h"
#include "app/label_spool.h"

#include <Arduino.h>
#include <lvgl.h>

#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/ble_service.h"
#include "services/known_printers.h"
#include "services/label_layout.h"
#include "services/label_printer.h"
#include "services/label_qr_fix.h"
#include "services/label_render.h"
#include "services/fair_card.h"
#include "ui/ble_devices_screen.h"
#include "ui/bluetooth_screen.h"
#include "ui/choice_grid.h"
#include "ui/info_popup.h"
#include "ui/info_screen.h"
#include "ui/print_card.h"
#include "ui/print_sheet.h"
#include "ui/printer_offset_screen.h"
#include "ui/theme.h"
#include "ui_common.h"


static int s_last_test = -1;

// A label that needs no spool, the test label or the calibration page, under
// the print card; the verdict is kept for the browser's last-print line.
static void printFixedLabel(bool (*render)(const LabelPrinterConfig&, LabelRaster*),
                            const char* what) {
  printerOffsetFlush();
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  LabelPrintResult result = LP_NO_PRINTER;
  if (labelPrinterConfigured(c)) {
    if (!bleEnabled()) result = LP_BLE_OFF;
    else {
      printCardShow();
      LabelRaster raster{};
      if (!render(c, &raster)) result = LP_BAD_RASTER;
      else result = labelPrinterPrint(c, raster, printCardTick);
      labelRasterFree(&raster);
    }
  }
  logSDf("Printer: %s result=%d", what, (int)result);
  s_last_test = labelPrintResultString(result);
  printCardResult(result);
}
int printerLastTestResult() { return s_last_test; }

static int s_last_label = -1;
int printerLastLabelResult() { return s_last_label; }

// Where the back button leads: the print sheet, when that opened the screen.
static bool s_back_to_sheet = false;
void printerScreenFromSheet() { s_back_to_sheet = true; }

// The spool whose server label failed, for the card's "own layout" answer.
static SpoolLabelData s_own_layout_spool{};

// The raster of a spool's label: the FilaMan preset the editor chose, or the
// saved template. The scale's own needs the dates first; a slow backend only
// costs the label its date. The server draws its label with what it holds.
// The filament's label is always the scale's own; it wants the temperatures.
static LabelPrintResult spoolRaster(const LabelPrinterConfig& c, SpoolLabelData& spool,
                                    bool server, LabelKind kind, LabelRaster* raster) {
  if (server)
    return labelServerPrintRaster(c, spool.id, raster, printCardTick) == 200 ? LP_OK
                                                                             : LP_SERVER_LABEL;
  labelSpoolFetchDates(&spool);
  const bool ok = kind == LABEL_KIND_FILAMENT
      ? labelRenderFilament(c, labelLayoutLoad(LABEL_KIND_FILAMENT), spool, raster)
      : labelRenderSpool(c, labelLayoutLoad(), spool, raster);
  return ok ? LP_OK : LP_BAD_RASTER;
}

// What brings the QR code back to a label printed without it, for the card.
static void noQrNote(const LabelPrinterConfig& c, const SpoolLabelData& spool, LabelKind kind,
                     char* out, size_t n) {
  const LabelQrFix fix = labelQrFix(c, labelLayoutLoad(kind), spool, kind);
  labelQrNote(c, fix, "\n", out, n);
}

// A spool's label under the print card. The card comes first, so the wait
// for the dates or the server has something on screen. own_layout: the
// scale's template even where a FilaMan preset is chosen.
static void printSpoolLabel(SpoolLabelData spool, bool own_layout = false,
                            LabelKind kind = LABEL_KIND_SPOOL) {
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  const bool server = !own_layout && kind == LABEL_KIND_SPOOL && labelServerInUse();
  LabelPrintResult result = LP_NO_PRINTER;
  bool qr_left_off = false;
  if (labelPrinterConfigured(c)) {
    if (!bleEnabled()) result = LP_BLE_OFF;
    else {
      printCardShow();
      LabelRaster raster{};
      result = spoolRaster(c, spool, server, kind, &raster);
      if (result == LP_OK) result = labelPrinterPrint(c, raster, printCardTick);
      qr_left_off = raster.qr_left_off;
      labelRasterFree(&raster);
    }
  }
  // Empty when the label kept its code or did not print.
  char no_qr[LABEL_QR_NOTE_LEN] = "";
  if (qr_left_off && result == LP_OK) noQrNote(c, spool, kind, no_qr, sizeof(no_qr));
  logSDf("Printer: spool #%d %s label (%s) result=%d", spool.id,
         kind == LABEL_KIND_FILAMENT ? "filament" : "spool",
         server ? "FilaMan preset" : "own layout", (int)result);
  s_last_label = labelPrintResultString(result);
  // Never switched over unasked: the card offers the scale's own layout.
  if (result == LP_SERVER_LABEL) {
    s_own_layout_spool = spool;
    printCardResult(result, labelServerLastReason(), true);
  } else {
    printCardResult(result, nullptr, false, no_qr);
  }
}

void printerPrintPadLabel(LabelKind kind) {
  printerOffsetFlush();
  SpoolLabelData spool{};
  if (!labelSpoolFromScan(&spool)) {
    showInfoPopup(STR_PRN_TITLE, STR_PRN_ERR_NO_SPOOL, INFO_WARN);
    return;
  }
  printSpoolLabel(spool, false, kind);
}

// The label of the last spool scanned, on the pad or not: the print sheet
// and the browser's editor print what they showed.
void printerPrintLastLabel(LabelKind kind) {
  printerOffsetFlush();
  SpoolLabelData spool{};
  if (!labelSpoolLast(&spool)) {
    showInfoPopup(STR_PRN_TITLE, STR_PRN_ERR_NO_SPOOL, INFO_WARN);
    return;
  }
  printSpoolLabel(spool, false, kind);
}

void closePrinterScreen() {
  if (scr_printer) { lv_obj_del(scr_printer); scr_printer = nullptr; }
  closeChoiceGrid();
  // Closed by the X or by the search as well as by its back button: the next
  // opening, from the Connection screen, must lead back there.
  s_back_to_sheet = false;
}

static void rebuild();

// Saves a picked model or stock and redraws the rows that name it.
static void saveAndRebuild(const LabelPrinterConfig& c) {
  if (!labelPrinterSaveConfig(c)) showInfoPopup(STR_PRN_TITLE, STR_ERR_SAVE, INFO_WARN);
  rebuild();
}

static void modelPicked(int index) {
  if (index < 0 || index >= LABEL_PRINTER_MODEL_COUNT) return;
  LabelPrinterConfig c = labelPrinterLoadConfig();
  if (c.model == LABEL_PRINTER_MODELS[index]) return;
  c.model = LABEL_PRINTER_MODELS[index];
  logSDf("Printer: model -> %s", labelPrinterProfile(c.model).name);
  // A stock the new model cannot take falls back to its default in the save.
  saveAndRebuild(c);
}

// Every model in the table's order: recommended ones say so, experimental
// ones warn.
void printerAskModel() {
  const LabelPrinterModel now = labelPrinterLoadConfig().model;
  ChoiceCard cards[CHOICE_GRID_MAX] = {};
  int current = -1;
  const int n = LABEL_PRINTER_MODEL_COUNT < CHOICE_GRID_MAX ? LABEL_PRINTER_MODEL_COUNT : CHOICE_GRID_MAX;
  for (int i = 0; i < n; i++) {
    const LabelPrinterProfile& p = labelPrinterProfile(LABEL_PRINTER_MODELS[i]);
    ChoiceCard& card = cards[i];
    card.caption = p.brand;
    snprintf(card.value, sizeof(card.value), "%s", p.name);
    card.enabled = true;
    if (labelPrinterRecommended(p.model)) {
      card.tag = CHOICE_TAG_GOOD; card.tag_text = STR_PRN_TAG_RECOMMENDED;
    } else if (p.experimental) {
      card.tag = CHOICE_TAG_WARN; card.tag_text = STR_PRN_TAG_EXPERIMENTAL;
    }
    if (p.model == now) current = i;
  }
  showChoiceGrid(STR_PRN_MODEL, cards, n, current, 3, modelPicked);
}

// Kept for the loop: the answer stands over the screen the pick leads to, and
// that one may still have to be built.
static LabelPrinterPick s_picked = LP_PICK_SAVED;
void printerDevicePicked(LabelPrinterPick pick) { s_picked = pick; }

static void answerPick() {
  if (s_picked == LP_PICK_SAVED || show_printer_pending) return;
  const LabelPrinterPick pick = s_picked;
  s_picked = LP_PICK_SAVED;
  if (pick == LP_PICK_NOT_SAVED) showInfoPopup(STR_PRN_TITLE, STR_ERR_SAVE, INFO_WARN);
  else printerAskModel();
}

// The device list, which searches on the way in. It needs the radio.
static void openSearch() {
  if (!bluetoothReady()) { showInfoPopup(STR_PRN_TITLE, STR_PRN_ERR_BLE_OFF, INFO_WARN); return; }
  bleDevicesOpen(true);
}

// The printers in the grid, in its order; the card after them is the search.
static KnownPrinters s_known_offer{};

static void knownPicked(int index) {
  if (index < 0) return;
  if (index >= s_known_offer.count) { openSearch(); return; }
  const KnownPrinter& p = s_known_offer.item[index];
  logSDf("BTN: Printer -> remembered printer %s", p.address);
  const LabelPrinterPick pick = labelPrinterUseDevice(p.name, p.address);
  rebuild();
  printerDevicePicked(pick);
}

// The printers used so far, one tap each, and the way to a new one.
static void showKnownPicker() {
  s_known_offer = labelPrinterKnown();
  ChoiceCard cards[KNOWN_PRINTERS_MAX + 1] = {};
  int current = -1;
  for (int i = 0; i < s_known_offer.count; i++) {
    const KnownPrinter& p = s_known_offer.item[i];
    cards[i].caption = p.name[0] ? p.name : p.address;
    snprintf(cards[i].value, sizeof(cards[i].value), "%s", labelPrinterProfile(p.model).name);
    cards[i].enabled = true;
    if (labelPrinterIsDevice(p.address)) current = i;
  }
  ChoiceCard& search = cards[s_known_offer.count];
  search.caption = "";
  copyT(search.value, sizeof(search.value), STR_BT_SCAN_WEB);
  search.enabled = true;
  showChoiceGrid(STR_PRN_KNOWN, cards, s_known_offer.count + 1, current, 2, knownPicked);
}

void printerMediaText(char* buf, size_t n, uint16_t width_mm, uint16_t length_mm) {
  const int used = snprintf(buf, n, T(STR_PRN_MEDIA_FMT), (unsigned)width_mm, (unsigned)length_mm);
  if (used < 0 || (size_t)used >= n || labelMediaChecked(width_mm, length_mm)) return;
  snprintf(buf + used, n - used, "  \xE2\x80\xA2  %s", T(STR_PRN_MEDIA_UNCHECKED));
}

// The sizes offered in the grid, in its order; filled when it opens.
static LabelMediaSize s_media_offer[CHOICE_GRID_MAX];

static void mediaPicked(int index) {
  if (index < 0 || index >= CHOICE_GRID_MAX) return;
  LabelPrinterConfig c = labelPrinterLoadConfig();
  c.media_width_mm = s_media_offer[index].width_mm;
  c.media_length_mm = s_media_offer[index].length_mm;
  logSDf("Printer: label stock -> %ux%u mm", (unsigned)c.media_width_mm, (unsigned)c.media_length_mm);
  saveAndRebuild(c);
}

// A size the model takes as a card, drawn to scale; an unchecked one tagged.
static void addMediaCard(ChoiceCard* cards, int* n, const LabelMediaSize& s, LabelPrinterModel model) {
  if (*n >= CHOICE_GRID_MAX || !labelPrinterTakesMedia(model, s.width_mm, s.length_mm)) return;
  ChoiceCard& card = cards[*n];
  card.caption = nullptr;   // the outline says enough
  snprintf(card.value, sizeof(card.value), T(STR_PRN_MEDIA_FMT),
           (unsigned)s.width_mm, (unsigned)s.length_mm);
  card.shape_w_mm = s.width_mm;
  card.shape_h_mm = s.length_mm;
  card.enabled = true;
  if (!labelMediaChecked(s.width_mm, s.length_mm)) {
    card.tag = CHOICE_TAG_WARN;
    card.tag_text = STR_PRN_MEDIA_UNCHECKED;
  }
  s_media_offer[*n] = s;
  (*n)++;
}

// The checked sizes the model takes, then the own one and the suggested
// rolls, each drawn to scale. A size of one's own is typed in the browser.
static void showMediaPicker() {
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  ChoiceCard cards[CHOICE_GRID_MAX] = {};
  int n = 0;
  for (int i = 0; i < LABEL_MEDIA_SIZE_COUNT; i++) addMediaCard(cards, &n, LABEL_MEDIA_SIZES[i], c.model);
  const LabelMediaSize own = labelPrinterCustomMedia();
  if (own.width_mm && !labelMediaSuggested(own.width_mm, own.length_mm))
    addMediaCard(cards, &n, own, c.model);
  for (int i = 0; i < LABEL_MEDIA_SUGGESTED_COUNT; i++) addMediaCard(cards, &n, LABEL_MEDIA_SUGGESTED[i], c.model);
  int current = -1;
  for (int i = 0; i < n; i++)
    if (s_media_offer[i].width_mm == c.media_width_mm && s_media_offer[i].length_mm == c.media_length_mm)
      current = i;
  // Two or three cards share the width rather than leaving a gap.
  showChoiceGrid(STR_PRN_MEDIA, cards, n, current, n < 3 ? n : 3, mediaPicked);
}

// Title and subtitle of the row to the manual, by what is set up: no printer,
// one of ours (then its labels, and the ribbon where it takes one), another.
static void recommendTexts(const LabelPrinterConfig& c, StringID* title, StringID* sub) {
  if (!labelPrinterConfigured(c)) { *title = STR_BT_REC_NONE; *sub = STR_BT_REC_NONE_SUB; return; }
  if (!labelPrinterRecommended(c.model)) { *title = STR_BT_REC_OTHER; *sub = STR_BT_REC_OTHER_SUB; return; }
  *title = labelPrinterProfile(c.model).direct_thermal ? STR_BT_REC_LABELS : STR_BT_REC_RIBBON;
  *sub = STR_BT_REC_SUPPLY_SUB;
}

// The way to the manual's recommended printers and their labels. All the
// wordings open the same page.
static void recommendRow(lv_obj_t* list, const LabelPrinterConfig& c) {
  StringID title, sub;
  recommendTexts(c, &title, &sub);
  // The green subtitle of an active row, but the frame of a plain one
  // (Nikolai, 22.10.2026).
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_LIST, T(title), T(sub), true);
  lv_obj_set_style_border_color(btn, lv_color_hex(UI_COL_ROW_PRESSED), 0);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> recommended printers QR");
    showQRPopup(QR_PRINTERS);
  }, LV_EVENT_CLICKED, NULL);
}

// Only while the radio is off: nothing below prints or finds a printer
// before it is on, and its switch lives two screens away.
static void bluetoothRow(lv_obj_t* list) {
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_BLUETOOTH, T(STR_PRN_BT_ON), T(STR_PRN_ERR_BLE_OFF), true);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> Bluetooth on");
    if (bluetoothTurnOn()) show_printer_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

// The printer in use. With one, a tap opens the remembered ones and the
// search; without any, the search.
static void deviceRow(lv_obj_t* list, const LabelPrinterConfig& c, bool have) {
  char sub[64];
  if (!have) copyT(sub, sizeof(sub), STR_PRN_DEVICE_NONE);
  else snprintf(sub, sizeof(sub), "%s  \xE2\x80\xA2  %s", labelPrinterProfile(c.model).name,
                c.name[0] ? c.name : c.address);
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_BLUETOOTH, T(STR_PRN_TITLE), sub, have);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    const bool any = labelPrinterKnown().count > 0;
    logSDf("BTN: Printer -> %s", any ? "remembered printers" : "Devices");
    if (any) showKnownPicker();
    else openSearch();
  }, LV_EVENT_CLICKED, NULL);
}

// The label stock, picked from a grid of what the model takes. On thermal
// paper its "?" says what a dryer does to it.
static void mediaRow(lv_obj_t* list, const LabelPrinterConfig& c) {
  char sub[48];
  printerMediaText(sub, sizeof(sub), c.media_width_mm, c.media_length_mm);
  lv_obj_t* help = nullptr;
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_IMAGE, T(STR_PRN_MEDIA), sub, false,
                              labelPrinterProfile(c.model).direct_thermal ? &help : nullptr);
  if (help) lv_obj_add_event_cb(help, infoPopupEventCb, LV_EVENT_CLICKED,
                                INFO_POPUP_ARG(STR_PRN_MEDIA, STR_PRN_HEAT_HELP));
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> label stock grid");
    showMediaPicker();
  }, LV_EVENT_CLICKED, NULL);
}

// The test print: the first thing to try with a new printer.
static void testRow(lv_obj_t* list) {
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_OK, T(STR_PRN_TEST), T(STR_PRN_TEST_SUB));
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> test print");
    // Renders and prints from the loop: the print blocks for seconds.
    printer_test_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

// Whether "Print label" shows the print sheet first or prints at once.
static void askRow(lv_obj_t* list) {
  const bool ask = labelPrinterAskFirst();
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_EYE_OPEN, T(STR_PS_ASK), T(STR_PS_ASK_SUB), ask);
  setListBtnState(btn, ask);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> print sheet on/off");
    printer_toggle_ask_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

// Where the roll runs under the head: its own screen, with the calibration
// page. The row says the offset and, at an edge or the middle, which one.
// Only with a printer: the offset is kept per device (its address is the
// key), and without one a value set here was reported saved and was 0 again
// after a restart.
static void positionRow(lv_obj_t* list, const LabelPrinterConfig& c) {
  int16_t lo, hi;
  labelPrinterOffsetRange(c, &lo, &hi);
  const int off = labelPrinterOffset(c);
  const int per = labelPrinterDotsForMm(c.model, 1);
  const int mm = (off + (off < 0 ? -per / 2 : per / 2)) / per;
  int where = -1;
  if (off == 0) where = STR_W_P_CAL_CENTER;
  else if (off == hi && hi > 0) where = STR_W_P_CAL_RIGHT;
  else if (off == lo && lo < 0) where = STR_W_P_CAL_LEFT;
  char sub[64];
  if (where < 0) snprintf(sub, sizeof(sub), "%s%d mm", mm > 0 ? "+" : "", mm);
  else snprintf(sub, sizeof(sub), "%s%d mm  \xE2\x80\xA2  %s", mm > 0 ? "+" : "", mm, T(where));
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_EDIT, T(STR_W_P_CAL_TITLE), sub);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> print position");
    show_printer_offset_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

// The model of the printer in use. Far down and worded as a correction: next
// to the printer's own row it was taken for the way to change printers, and
// an M2 was remembered as an M220 (15.12.2026).
static void modelRow(lv_obj_t* list, const LabelPrinterConfig& c, bool have) {
  const LabelPrinterProfile& p = labelPrinterProfile(c.model);
  char sub[64];
  if (p.experimental) snprintf(sub, sizeof(sub), "%s %s  %s", p.brand, p.name, T(STR_PRN_EXPERIMENTAL));
  else snprintf(sub, sizeof(sub), "%s %s", p.brand, p.name);
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_SETTINGS, T(have ? STR_PRN_MODEL_FIX : STR_PRN_MODEL), sub);
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> model grid");
    printerAskModel();
  }, LV_EVENT_CLICKED, NULL);
}

static void forgetRow(lv_obj_t* list) {
  lv_obj_t* btn = makeListBtn(list, LV_SYMBOL_TRASH, T(STR_PRN_FORGET), "");
  // In the red of every row that deletes something, like the factory reset
  // in the system screen: set apart from the green rows, not shouting.
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_DANGER_ROW), 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COL_BAD_BG), LV_STATE_PRESSED);
  lv_obj_set_style_border_color(btn, lv_color_hex(UI_COL_BAD_BG_PRESSED), 0);
  for (uint32_t i = 0; i < 2; i++) {   // child 0 the icon, 1 the title
    lv_obj_t* l = lv_obj_get_child(btn, i);
    if (l) lv_obj_set_style_text_color(l, lv_color_hex(UI_COL_DANGER_TEXT), 0);
  }
  lv_obj_add_event_cb(btn, [](lv_event_t* e) {
    logSD("BTN: Printer -> forget");
    printer_forget_pending = true;
  }, LV_EVENT_CLICKED, NULL);
}

static void backCb(lv_event_t* e) {
  if (s_back_to_sheet) {
    logSD("BTN: Back -> Print sheet");
    s_back_to_sheet = false;
    show_print_sheet_pending = true;
    return;
  }
  logSD("BTN: Back -> Connection");
  // Deferred and a rebuild: the Connection screen's tile names the printer.
  show_connection_from_spoolman_pending = true;
}

// The rows by how often they are needed.
void buildPrinterScreen() {
  logSD("BUILD: PrinterScreen");
  releaseScreen(&scr_printer);
  scr_printer = buildOverlayScreen();
  buildSubHeader(scr_printer, T(STR_PRN_LABEL_PRINTER), backCb);
  addHeaderHelp(scr_printer, STR_PRN_LABEL_PRINTER, STR_PRN_HELP);

  const LabelPrinterConfig c = labelPrinterLoadConfig();
  const bool have = labelPrinterConfigured(c);
  lv_obj_t* list = buildOptionList(scr_printer);
  if (!bluetoothReady()) bluetoothRow(list);
  deviceRow(list, c, have);
  mediaRow(list, c);
  testRow(list);
  askRow(list);
  if (have) positionRow(list, c);
  modelRow(list, c, have);
  recommendRow(list, c);
  if (have) forgetRow(list);
  logLvMem("printer", (int)lv_obj_get_child_cnt(list));
}

static void rebuild() {
  if (!scr_printer) return;
  buildPrinterScreen();            // releases the previous instance itself
  lv_obj_clear_flag(scr_printer, LV_OBJ_FLAG_HIDDEN);
}

void handlePrinterDeferredActions() {
  handleChoiceGridDeferredActions();
  printCardLoop();
  printSheetTick();
  printerOffsetTick();
  answerPick();
  if (show_printer_offset_pending) {
    show_printer_offset_pending = false;
    buildPrinterOffsetScreen();
    hideAllOverlays();
    // Built hidden like every overlay; shown once the others are down.
    showPrinterOffsetScreen();
  }
  if (printer_toggle_ask_pending) {
    printer_toggle_ask_pending = false;
    if (!labelPrinterSetAskFirst(!labelPrinterAskFirst()))
      showInfoPopup(STR_PRN_TITLE, STR_ERR_SAVE, INFO_WARN);
    rebuild();
  }
  if (printer_forget_pending) {
    printer_forget_pending = false;
    labelPrinterForget();
    rebuild();
  }
  if (printer_test_pending) {
    printer_test_pending = false;
    printFixedLabel(labelRenderTest, "test print");
  }
  if (printer_calib_pending) {
    printer_calib_pending = false;
    printFixedLabel(labelRenderCalibration, "calibration page");
  }
  // Formnext 2026 only, removed with 0.8.5.
  if (print_fair_card_pending) {
    print_fair_card_pending = false;
    printFixedLabel(labelRenderFairCard, "fair card");
  }
  if (print_spool_label_pending) {
    print_spool_label_pending = false;
    printerPrintPadLabel(LABEL_KIND_SPOOL);
  }
  // The label editor's print: the last spool scanned, on the pad or not,
  // its own label or its filament's.
  if (print_last_label_pending || print_last_filament_label_pending) {
    const LabelKind kind = print_last_label_pending ? LABEL_KIND_SPOOL : LABEL_KIND_FILAMENT;
    print_last_label_pending = false;
    print_last_filament_label_pending = false;
    printerPrintLastLabel(kind);
  }
  if (print_own_layout_pending) {
    print_own_layout_pending = false;
    printSpoolLabel(s_own_layout_spool, true);
  }
  labelSpoolTick();
  labelServerTick();
}
