// Native raster checks: real LVGL, fonts, renderer, layout and printer geometry.
#include <lvgl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "app_config.h"
#include "services/label_render.h"
#include "services/backend.h"
BackendMode backendMode() { return BACKEND_SPOOLMAN; }
#include "src/extra/libs/qrcode/qrcodegen.h"

extern "C" void* lvMemAlloc(size_t n) { return malloc(n); }
extern "C" void lvMemFree(void* p) { free(p); }
extern "C" void* lvMemRealloc(void* p, size_t n) { return realloc(p, n); }
bool backendIsFilaMan() { return false; }
bool backendIsBamBuddy() { return false; }
const char* backendName() { return "Spoolman"; }
static const char* link_base = "http://spool.local";
const char* labelLinkBase() { return link_base; }
std::string prefsGetString(const char*, const char* fallback) { return fallback; }

static int failures = 0;
static void check(bool ok, const char* name, const char* message) {
  if (!ok) { fprintf(stderr, "FAIL %s: %s\n", name, message); ++failures; }
}
struct View {
  const LabelRaster& image;
  bool turned;
  int width() const { return turned ? image.height : image.width; }
  int height() const { return turned ? image.width : image.height; }
  bool pixel(int x, int y) const {
    int rx = turned ? y : x;
    int ry = turned ? image.height - 1 - x : y;
    return image.pixels[ry * image.row_bytes + rx / 8] & (0x80 >> (rx % 8));
  }
};
struct Code {
  uint8_t bits[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
  int size;
  explicit Code(const char* text) {
    uint8_t tmp[sizeof(bits)];
    if (!qrcodegen_encodeText(text, tmp, bits, qrcodegen_Ecc_MEDIUM, 1, 10,
                              qrcodegen_Mask_AUTO, true)) abort();
    size = qrcodegen_getSize(bits);
  }
  bool pixel(int x, int y) const { return qrcodegen_getModule(bits, x, y); }
};
struct Position { int x, y, scale; };
// Compare every pixel, not just module centres: rectangular modules, clipping,
// misplaced content and a wrong payload all fail this check.
static bool matches(const View& v, const Code& code, Position p) {
  for (int y = 0; y < code.size * p.scale; ++y)
    for (int x = 0; x < code.size * p.scale; ++x)
      if (v.pixel(p.x + x, p.y + y) != code.pixel(x / p.scale, y / p.scale)) return false;
  return true;
}
static bool quiet(const View& v, const Code& code, Position p, int modules) {
  int border = modules * p.scale, edge = code.size * p.scale;
  if (p.x < border || p.y < border || p.x + edge + border > v.width() ||
      p.y + edge + border > v.height()) return false;
  for (int y = -border; y < edge + border; ++y)
    for (int x = -border; x < edge + border; ++x)
      if ((x < 0 || y < 0 || x >= edge || y >= edge) && v.pixel(p.x + x, p.y + y)) return false;
  return true;
}
static bool findQr(const View& v, const char* payload, const char* name) {
  Code code(payload);
  for (int scale = 4; scale <= 12; ++scale) {
    int edge = code.size * scale;
    for (int y = 0; y + edge <= v.height(); ++y) {
      for (int x = 0; x + edge <= v.width(); ++x) {
        // The top-left finder starts with seven black modules then white.
        if (!v.pixel(x, y) || (x && v.pixel(x - 1, y)) ||
            !v.pixel(x + 7 * scale - 1, y) || v.pixel(x + 7 * scale, y)) continue;
        Position p{x, y, scale};
        if (!matches(v, code, p)) continue;
        check(quiet(v, code, p, 2), name, "QR lacks even the supported two-module quiet zone");
        printf("QR %s: %d modules, %d square dots/module, quiet=%d\n", name, code.size,
               scale, quiet(v, code, p, 4) ? 4 : 2);
        return true;
      }
    }
  }
  return false;
}
static void inspect(const LabelRaster& image, const char* name, bool turned, const char* payload) {
  check(image.width == 450 && image.height == 340, name, "expected physical 450x340 raster");
  check(image.content_width == 450 && image.row_bytes == 57 && image.length == 57 * 340,
        name, "expected 450 content dots and 57-byte rows");
  check(labelRasterValid(image), name, "invalid packed raster");
  if (!image.pixels) return;
  unsigned ink = 0;
  bool padding = true;
  for (unsigned y = 0; y < image.height; ++y) {
    padding &= (image.pixels[y * image.row_bytes + 56] & 0x3f) == 0;
    for (unsigned x = 0; x < image.row_bytes; ++x) ink += __builtin_popcount(image.pixels[y * image.row_bytes + x]);
  }
  check(padding, name, "low six padding bits are not zero");
  check(ink > 100 && ink < image.width * image.height / 2, name, "empty or flooded raster");
  if (payload) check(findQr(View{image, turned}, payload, name), name, "expected payload QR missing or damaged");
  printf("RASTER %s: %ux%u, ink=%u\n", name, image.width, image.height, ink);
}
int main() {
  lv_init();
  static lv_color_t pixels[480 * 10];
  static lv_disp_draw_buf_t draw;
  lv_disp_draw_buf_init(&draw, pixels, nullptr, 480 * 10);
  static lv_disp_drv_t driver;
  lv_disp_drv_init(&driver);
  driver.hor_res = 480; driver.ver_res = 480; driver.draw_buf = &draw;
  driver.flush_cb = [](lv_disp_drv_t* d, const lv_area_t*, lv_color_t*) { lv_disp_flush_ready(d); };
  lv_disp_drv_register(&driver);
  LabelPrinterConfig printer{};
  printer.model = LP_MODEL_BRADY_M511; printer.media_width_mm = 38; printer.media_length_mm = 30;
  for (int kind = 0; kind < 2; ++kind) for (int long_name = 0; long_name < 2; ++long_name) {
    link_base = long_name ? "https://spoolman.workshop.example.com/inventory/filament-management" : "http://spool.local";
    SpoolLabelData data{};
    data.id = 42; data.filament_id = 17;
    snprintf(data.vendor, sizeof(data.vendor), "Example");
    snprintf(data.material, sizeof(data.material), "PLA");
    snprintf(data.name, sizeof(data.name), "%s", long_name ? "Ocean Blue Metallic Extra Long Filament Name" : "Blue");
    snprintf(data.color, sizeof(data.color), "336699");
    snprintf(data.first_used, sizeof(data.first_used), "04.12.2026");
    data.nozzle_min = 200; data.nozzle_max = 220; data.bed_temp = 60;
    for (int preset = 0; preset < LABEL_PRESET_COUNT; ++preset) for (int turned = 0; turned < 2; ++turned) {
      LabelLayout layout = labelLayoutDefault(static_cast<LabelKind>(kind));
      layout.preset = preset; if (turned) layout.options |= 1u << LO_PORTRAIT;
      char name[96];
      snprintf(name, sizeof(name), "%s/%s/preset%d/%s", kind ? "filament" : "spool",
               long_name ? "long" : "short", preset, turned ? "portrait" : "landscape");
      LabelRaster image{};
      bool ok = kind ? labelRenderFilament(printer, layout, data, &image)
                     : labelRenderSpool(printer, layout, data, &image);
      // These layouts have less room than the long payload's minimum QR.
      const bool omitted = long_name && (preset == 3 || (preset == 1 && !turned) ||
                                        (kind && preset == 2 && !turned));
      check(ok, name, "upstream keeps the label when its QR cannot fit");
      check(image.qr_left_off == omitted, name, "missing QR must be reported");
      check(labelCodeDrawn(printer, layout, data, static_cast<LabelKind>(kind)) == !omitted,
            name, "measurement must agree with the rendered QR");
      char payload[128];
      snprintf(payload, sizeof(payload), "%s/%s/show/%d", link_base, kind ? "filament" : "spool", kind ? 17 : 42);
      if (ok) {
        inspect(image, name, turned, labelLayoutHasCode(layout) && !omitted ? payload : nullptr);
        if (preset == LABEL_PRESET_TEXT_ONLY)
          check(!findQr(View{image, bool(turned)}, payload, name), name, "text-only preset unexpectedly contains QR");
      }
      labelRasterFree(&image);
    }
  }
  SpoolLabelData data{};
  data.id = 42; data.filament_id = 17;
  snprintf(data.name, sizeof(data.name), "Ocean Blue Metallic Extra Long Filament Name");
  snprintf(data.vendor, sizeof(data.vendor), "Example");
  snprintf(data.material, sizeof(data.material), "PLA");
  LabelLayout layout = labelLayoutDefault();
  layout.preset = LABEL_PRESET_MATERIAL_BIG;
  LabelRaster image{};
  check(labelRenderSpool(printer, layout, data, &image), "no-fit", "must render");
  check(image.qr_left_off, "no-fit", "must report missing QR");
  labelRasterFree(&image);
  layout.fields &= ~(1u << LF_QR);
  check(labelRenderSpool(printer, layout, data, &image), "QR off", "must render");
  check(!image.qr_left_off, "QR off", "must clear previous omission flag");
  labelRasterFree(&image);
  layout.fields |= 1u << LF_QR;
  link_base = "";
  check(labelRenderFilament(printer, layout, data, &image), "no URL", "must render without a requested code");
  labelRasterFree(&image);
  link_base = "https://spoolman.workshop.example.com/inventory/filament-management";
  for (LabelPrinterModel model : {LP_MODEL_M220, LP_MODEL_NIIMBOT_B}) {
    LabelPrinterConfig other = printer;
    other.model = model; other.media_width_mm = model == LP_MODEL_M220 ? 40 : 50;
    check(labelRenderSpool(other, layout, data, &image), "other printers", "existing omission behavior must stay");
    labelRasterFree(&image);
  }
  LabelPrinterConfig invalid = printer;
  invalid.media_length_mm = 0;
  check(!labelRenderSpool(invalid, layout, data, &image), "invalid stock", "must fail");
  check(!image.qr_left_off, "invalid stock", "must not report stale QR omission");
  check(labelRenderTest(printer, &image), "test", "render failed");
  inspect(image, "test", false, "https://" DONATION_URL); labelRasterFree(&image);
  check(labelRenderCalibration(printer, &image), "calibration", "render failed");
  inspect(image, "calibration", false, nullptr);
  if (image.pixels && image.width == 450 && image.height == 340) {
    View v{image, false};
    // 203-dpi ruler baseline 44 and frame margin 8 round to 65 and 12 at 300 dpi.
    check(v.pixel(0, 65) && v.pixel(449, 65), "calibration", "ruler does not span the physical head");
    check(v.pixel(12, 200) && v.pixel(437, 200) && v.pixel(225, 327),
          "calibration", "expected frame edges missing");
    check(!v.pixel(11, 200) && !v.pixel(438, 200) && !v.pixel(225, 328),
          "calibration", "frame margins are not white");
  }
  labelRasterFree(&image);
  LabelPrinterConfig tape{};
  tape.model=LP_MODEL_NIIMBOT_D110;tape.media_width_mm=12;tape.media_length_mm=40;
  check(labelRenderTest(tape,&image),"D110 test","result must reset");
  labelRasterFree(&image);
  check(labelRenderCalibration(tape,&image),"D110 calibration","adapter must work");
  labelRasterFree(&image);
  check(labelRenderSpool(tape,layout,data,&image),"D110 spool","legacy tape must work");
  labelRasterFree(&image);
  check(labelRenderFilament(tape,layout,data,&image),"D110 filament","legacy tape must work");
  labelRasterFree(&image);
  fprintf(stderr, "Native renderer: seven presets, both orientations, D110 adapters; %d failures\n", failures);
  return failures ? 1 : 0;
}
