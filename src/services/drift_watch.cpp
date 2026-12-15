#include "drift_watch.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "hardware/sd_logger.h"
#include "services/auto_weight_state.h"
#include "services/climate_day_rules.h"
#include "services/climate_store.h"
#include "services/data_layout.h"
#include "services/time_service.h"

// The ring and its region both live in the data partition
// (services/data_layout.h), the one place their sizes are pinned.
static_assert(DRIFT_RING_SECTOR_BYTES == DATA_DRIFT_BYTES, "the drift ring fills its region");

// ---- the in-RAM mirror ---------------------------------------------------
// The newest DRIFT_RAM_MAX records, oldest first. Rebuilt from the flash ring
// at begin() and appended to by record(), so the verdict and the web page read
// this and never wait on flash inside the loop.
static DriftRec s_mem[DRIFT_RAM_MAX];
static uint16_t s_mem_n = 0;

// ---- the flash ring ------------------------------------------------------
struct Region {
  const esp_partition_t *part;
  uint32_t base;
};
static Region s_region = { nullptr, DATA_DRIFT_OFFSET };

static bool flashRead(void *ctx, uint32_t off, uint8_t *buf, uint32_t len) {
  const Region *r = (const Region *)ctx;
  return esp_partition_read(r->part, r->base + off, buf, len) == ESP_OK;
}

static bool flashWrite(void *ctx, uint32_t off, const uint8_t *buf, uint32_t len) {
  const Region *r = (const Region *)ctx;
  return esp_partition_write(r->part, r->base + off, buf, len) == ESP_OK;
}

static bool flashErase(void *ctx, uint32_t off, uint32_t len) {
  const Region *r = (const Region *)ctx;
  return esp_partition_erase_range(r->part, r->base + off, len) == ESP_OK;
}

static DriftRing s_ring;
static bool s_ring_ready = false;

static const esp_partition_t *dataPartition() {
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                      ESP_PARTITION_SUBTYPE_DATA_SPIFFS, NULL);
  return p && p->size >= DATA_FIXED_END ? p : nullptr;
}

static bool ring() {
  if (!s_ring_ready) {
    s_region.part = dataPartition();
    if (!s_region.part) return false;
    driftRingInit(&s_ring, DriftRingFlash{ &s_region, flashRead, flashWrite, flashErase });
    s_ring_ready = true;
  }
  return true;
}

// Loads the mirror from the flash ring once. The ring holds at most
// DRIFT_RING_CAPACITY records, so the mirror takes the newest DRIFT_RAM_MAX.
// The whole ring is read into PSRAM, not the loop's stack.
static void loadMirror() {
  if (!ring()) return;
  DriftRec *all = (DriftRec *)heap_caps_malloc(DRIFT_RING_CAPACITY * sizeof(DriftRec),
                                               MALLOC_CAP_SPIRAM);
  if (!all) {
    logSD("Drift: no memory to load the kept corrections");
    return;
  }
  bool complete = false;
  const uint16_t n = driftRingRead(&s_ring, all, DRIFT_RING_CAPACITY, &complete);
  if (!complete) {
    logSD("Drift: reading the kept corrections failed, judging from RAM only");
    heap_caps_free(all);
    return;
  }
  s_mem_n = n > DRIFT_RAM_MAX ? DRIFT_RAM_MAX : n;
  memcpy(s_mem, all + (n - s_mem_n), s_mem_n * sizeof(DriftRec));
  heap_caps_free(all);
  logSDf("Drift: %u corrections kept, %u in RAM", (unsigned)n, (unsigned)s_mem_n);
}

void driftWatchBegin() {
  if (s_ring_ready) return;
  loadMirror();
}

// Keeps the mirror capped at DRIFT_RAM_MAX, dropping the oldest.
static void mirrorPush(const DriftRec &r) {
  if (s_mem_n < DRIFT_RAM_MAX) {
    s_mem[s_mem_n++] = r;
    return;
  }
  memmove(s_mem, s_mem + 1, (DRIFT_RAM_MAX - 1) * sizeof(DriftRec));
  s_mem[DRIFT_RAM_MAX - 1] = r;
}

static bool todayIndex(uint16_t *day) {
  if (!timeClockSet()) return false;
  const time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  *day = climateDayIndex(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
  return true;
}

void driftWatchRecord(float amount_g) {
  // A correction smaller than what the display can show is not a correction;
  // it is the last digit of the filter and would only add noise to the view.
  if (fabsf(amount_g) < 0.5f) return;

  uint16_t day = 0;
  if (!todayIndex(&day)) {
    // Without a clock the day is meaningless to the "week over week" view, so
    // the record is not kept. The correction itself already happened; only
    // this history misses it. Rare, and brief: the clock follows NTP.
    return;
  }

  DriftRec r;
  r.day       = day;
  r.amount_cg = (int16_t)lroundf(amount_g * 100.0f);
  float t = 0, rh = 0;
  r.temp_c = climateStoreSmoothed(&t, &rh) ? (int16_t)lroundf(t * 100.0f) : DRIFT_NO_TEMP;

  mirrorPush(r);
  if (ring() && driftRingAppend(&s_ring, r)) {
    if (sd_verbose) logSDf("[verbose] Drift: %.2f g on day %u kept", amount_g, (unsigned)day);
  } else {
    logSDf("Drift: storing %.2f g failed", amount_g);
  }
}

bool driftWatchHint() {
  if (!g_auto_tare) return false;
  driftWatchBegin();
  return driftVerdict(s_mem, s_mem_n) == DRIFT_HINT;
}

const DriftRec *driftWatchMirror(uint16_t *count) {
  *count = s_mem_n;
  return s_mem;
}
