#include "services/ble_service.h"
#include "services/ble_discovery.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <nvs.h>
#include <stdio.h>

#include "hardware/lvgl_mem.h"
#include "hardware/sd_logger.h"
#include "services/backend_job.h"
#include "services/breadcrumb.h"
#include "services/prefs_store.h"
#include "services/label_printer.h"
#include "services/user_options.h"

// A scan runs in slices so the loading overlay can be advanced between them.
// NimBLE keeps the results across slices when getResults() is told to
// continue rather than start over.
#define BLE_SCAN_SLICE_MS 1000

// See bleStackStuck() in the header: set once, cleared by a restart.
static bool s_stuck = false;

// Arduino gives the Bluetooth controller's memory back to the heap at boot,
// about 36 kB of internal RAM, unless a Bluetooth library is linked in -
// NimBLE is, so it kept it whether the switch was on or not: 141 instead of
// 174 kB free at idle (25.09.2026). bleInUse() is the core's hook for that
// decision, asked in initArduino() before setup(). It answers with the
// switch, read straight from NVS because nothing else is up yet. Memory given
// back cannot be taken again, so switching Bluetooth on later needs a restart
// (ui/bluetooth_screen.cpp asks for it).
#define BLE_PREFS_NS  "spoolscale"
#define BLE_PREFS_KEY "ble_on"

static bool s_mem_kept = false;

extern "C" bool bleInUse(void) {
  uint8_t on = 0;
  nvs_handle_t h;
  if (nvs_open(BLE_PREFS_NS, NVS_READONLY, &h) == ESP_OK) {
    if (nvs_get_u8(h, BLE_PREFS_KEY, &on) != ESP_OK) on = 0;
    nvs_close(h);
  }
  s_mem_kept = (on != 0);
  return s_mem_kept;
}

bool bleStackAvailable() { return s_mem_kept; }
bool bleEnabled() { return g_ble_enabled; }
bool bleStackStuck() { return s_stuck; }

void bleSetEnabled(bool on) {
  if (!on) labelPrinterInvalidateStatus();
  g_ble_enabled = on;
  prefsPutBool(BLE_PREFS_KEY, on);
}

// WiFi runs without modem sleep (services/wifi_manager.cpp), and ESP-IDF
// wants it on while Bluetooth shares the radio. So it is on for exactly as
// long as the stack is up.
static void radioShare(bool bt_up) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  WiFi.setSleep(bt_up);
#else
  (void)bt_up;
#endif
}

// The stack is started and released in these two places only, so the radio
// sharing and the crumbs cannot be forgotten on one of the ways out.
static bool stackUp() {
  radioShare(true);
  if (NimBLEDevice::init("")) return true;
  radioShare(false);
  return false;
}

static void stackDown() {
  NimBLEDevice::deinit(true);
  radioShare(false);
}

// The numbers the RAM question is decided on: how much internal heap the
// stack takes while it is up, and whether all of it comes back afterwards.
// Internal only, because that is where the controller and the host allocate;
// PSRAM is of no use to them.
static void logHeap(const char* when) {
  logSDf("BLE: heap %s internal free=%u largest=%u", when,
         (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
         (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

// The stack took about 41 kB of internal heap on core 3 (25.09.2026: 110 kB
// free before, 69 kB with it up, all of it back afterwards). It is started
// only with that and a margin for WiFi and TLS free, and not while the backend
// worker has a list in flight: the two ran into each other on the device, so a
// session waits for the worker first, under the overlay.
//
// The floor sits below LVGL's reserve, never on it: lvMemAlloc() fills the
// internal heap down to exactly LVGL_MEM_INTERNAL_RESERVE once enough screens
// have been open, so with both at 64 kB a scan or print started by a coin flip
// (06.12.2026: 65540 free started, 65532 was refused, issue #114). LVGL cannot
// take the heap below its reserve, so with this margin only a real low, such
// as a TLS transfer in flight, still keeps the stack from starting. Worst case
// left while the stack is up: about 20 kB (24352 measured from 65540).
#define BLE_BELOW_LVGL_RESERVE_BYTES  (4u * 1024u)
#define BLE_MIN_FREE_INTERNAL  (LVGL_MEM_INTERNAL_RESERVE - BLE_BELOW_LVGL_RESERVE_BYTES)
static_assert(BLE_MIN_FREE_INTERNAL < LVGL_MEM_INTERNAL_RESERVE,
              "the stack's floor must stay below the line LVGL fills the heap to");
#define BLE_WORKER_WAIT_MS     20000
#define BLE_WORKER_POLL_MS       100

static bool stackMayStart(BleProgressFn progress) {
  uint32_t waited = 0;
  while (backendListBusy() && waited < BLE_WORKER_WAIT_MS) {
    delay(BLE_WORKER_POLL_MS);
    waited += BLE_WORKER_POLL_MS;
    if (progress && waited % 1000 == 0) progress();
  }
  if (waited) logSDf("BLE: waited %u ms for the backend worker", (unsigned)waited);
  if (backendListBusy()) {
    logSD("BLE: backend worker still busy, not starting the stack");
    return false;
  }
  if (!s_mem_kept) {
    logSD("BLE: controller memory was given back at boot, a restart is needed");
    return false;
  }
  const size_t free_int = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (free_int < BLE_MIN_FREE_INTERNAL) {
    logSDf("BLE: internal heap %u below %u, not starting the stack",
           (unsigned)free_int, (unsigned)BLE_MIN_FREE_INTERNAL);
    return false;
  }
  return true;
}

static void copyDevice(BleDevice& out, const NimBLEAdvertisedDevice* dev) {
  snprintf(out.name, sizeof(out.name), "%s", dev->getName().c_str());
  snprintf(out.address, sizeof(out.address), "%s", dev->getAddress().toString().c_str());
  out.rssi = dev->getRSSI();
  out.address_type = dev->getAddressType();
}

// Static lifetime: a late host callback must never reach a returned stack frame.
class DiscoveryCallbacks : public NimBLEScanCallbacks {
 public:
  void bind(BleCandidates* candidates) {
    portENTER_CRITICAL(&mux_);
    candidates_ = candidates;
    reports_ = 0;
    portEXIT_CRITICAL(&mux_);
  }
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    BleDevice record{};
    copyDevice(record, dev);
    portENTER_CRITICAL(&mux_);
    if (candidates_) { candidates_->observe(record); ++reports_; }
    portEXIT_CRITICAL(&mux_);
  }
  int count() {
    portENTER_CRITICAL(&mux_);
    const int n = candidates_ ? candidates_->count() : 0;
    portEXIT_CRITICAL(&mux_);
    return n;
  }
  unsigned finish(NimBLEScan* scan) {
    scan->stop();
    scan->setScanCallbacks(nullptr);
    portENTER_CRITICAL(&mux_);
    candidates_ = nullptr;
    const unsigned reports = reports_;
    portEXIT_CRITICAL(&mux_);
    return reports;
  }
 private:
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  BleCandidates* candidates_ = nullptr;
  unsigned reports_ = 0;
};
static DiscoveryCallbacks discovery;

int bleScan(BleDevice* out, int capacity, uint32_t duration_ms, BleProgressFn progress,
            const char* preferred) {
  if (!out || capacity <= 0) return 0;
  if (!g_ble_enabled || s_stuck) return -1;
  if (!stackMayStart(progress)) return -1;

  crumbSet("ble scan init");
  logHeap("before init");
  if (!stackUp()) {
    crumbSet("loop");
    logHeap("after failed init");
    logSD("BLE: init failed");
    return -1;
  }
  logHeap("after init");

  int count = 0;
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan) {
    logSD("BLE: no scan object");
  } else {
    // Active: the scan response is where most devices carry their name.
    scan->setActiveScan(true);
    // One report per device: a phone next door advertises ten times a
    // second, and every report is work on the host task.
    scan->setDuplicateFilter(true);
    BleCandidates candidates(out, capacity, preferred, false);
    discovery.bind(&candidates);
    scan->setScanCallbacks(&discovery);
    // Deliver every result; do not fill NimBLE's cache with the first neighbours.
    scan->setMaxResults(0);

    uint32_t elapsed = 0;
    while (elapsed < duration_ms) {
      uint32_t slice = duration_ms - elapsed;
      if (slice > BLE_SCAN_SLICE_MS) slice = BLE_SCAN_SLICE_MS;
      crumbSet("ble scan slice");
      scan->getResults(slice, elapsed > 0);
      elapsed += slice;
      if (progress) progress();
    }
    crumbSet("ble scan read");

    const unsigned reports = discovery.finish(scan);
    count = candidates.count();
    logSDf("BLE: discovery %u reports, kept %d strongest (capacity %d)", reports, count, capacity);
    scan->clearResults();
  }

  crumbSet("ble scan deinit");
  stackDown();
  crumbSet("loop");
  logHeap("after deinit");
  logSDf("BLE: scan %u ms, %d devices", (unsigned)duration_ms, count);
  return count;
}

// How long a chunk is given to settle before the next one. The printers do
// not flow-control; without a pause the link drops mid raster.
#define BLE_WRITE_CHUNK_GAP_MS 20
// A write never exceeds the MTU minus the 3 byte ATT header, and never 128
// bytes: what the M-series printers take in one go.
#define BLE_WRITE_CHUNK_MAX    128
// A write without response is refused, not queued, while the controller's
// buffers are full. Seen on the M220 after 15 chunks (23.09.2026): that is
// back pressure, not a fault, so a refused chunk waits and goes again.
#define BLE_WRITE_RETRIES       40
#define BLE_WRITE_RETRY_MS      25
#define BLE_WRITE_CHUNK_MIN    20
// Asked for at connect; the printer answers with what it can do.
#define BLE_PREFERRED_MTU      185
// How long a disconnect may take before the client is declared stuck.
#define BLE_DISCONNECT_WAIT_MS 3000
// A device is connected to as the scan saw it, address type included: the
// M-series printers advertise with a random address, and a connect to it as
// a public one fails at once. So a session looks for the device first, in
// short slices, and gives up on a printer that is not in range.
#define BLE_FIND_MS            4000
#define BLE_FIND_SLICE_MS       500
#define BLE_CONNECT_TIMEOUT_MS 8000
// Events of a failed connect may still be in flight when the client goes.
#define BLE_SETTLE_MS           200
// HCI 0x3E, "connection failed to be established": the request went out and
// the peripheral did not answer. Transient when its advertising is sparse,
// so a few tries; lasting when it is connected elsewhere, which the log
// then shows as the same code every time.
#define BLE_ERR_CONN_NOT_ESTABLISHED (0x200 + 0x3E)
#define BLE_CONNECT_TRIES       3
#define BLE_CONNECT_RETRY_MS    400
#define BLE_TIMEOUT_RETRY_MS  1000
// How often a session looks for the done signal while it waits.
#define BLE_DONE_POLL_MS         50

static volatile BleSessionPhase s_phase = BLE_PHASE_IDLE;
static size_t s_sent = 0, s_total = 0;

BleSessionPhase bleSessionPhase() { return s_phase; }
void bleSessionBytes(size_t* sent, size_t* total) {
  if (sent)  *sent  = s_sent;
  if (total) *total = s_total;
}

static bool findPrinter(const char* address, BleDevice& found, BleProgressFn progress) {
  crumbSet("ble find");
  s_phase = BLE_PHASE_FIND;
  s_sent = s_total = 0;
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan) return false;
  BleCandidates target(&found, 1, address, true);
  discovery.bind(&target);
  scan->setActiveScan(false);
  scan->setScanCallbacks(&discovery);
  scan->setMaxResults(0);
  uint32_t elapsed = 0;
  while (!discovery.count() && elapsed < BLE_FIND_MS) {
    scan->getResults(BLE_FIND_SLICE_MS, elapsed > 0);
    elapsed += BLE_FIND_SLICE_MS;
    if (progress) progress();
  }
  const unsigned reports = discovery.finish(scan);
  scan->clearResults();
  if (!target.count()) {
    logSDf("BLE: %s not seen within %u ms (%u reports, target-only scan)",
           address, (unsigned)BLE_FIND_MS, reports);
    return false;
  }
  logSDf("BLE: %s seen, type=%u rssi=%d (%u reports)",
         address, (unsigned)found.address_type, found.rssi, reports);
  delay(BLE_SETTLE_MS);
  return true;
}

static size_t chunkFor(uint16_t mtu) {
  if (mtu <= 3) return BLE_WRITE_CHUNK_MIN;
  const size_t n = mtu - 3;
  return n < BLE_WRITE_CHUNK_MAX ? n : BLE_WRITE_CHUNK_MAX;
}

// Set from the host task when the awaited notification comes in; read on
// the loop task. A plain flag, the payload is compared in the callback.
static volatile bool s_done_seen = false;
// Whether it came on the second channel (BleDone::also_uuid), for the log.
static volatile bool s_done_on_also = false;
static const BleDone* s_done = nullptr;

// Anything else the device says on those characteristics is kept for the log:
// the M-series report more than "done" there (paper, cover), and the codes are
// not documented, so the log is how they get learned.
#define BLE_NOTE_KEEP 8
static volatile uint8_t s_note[BLE_NOTE_KEEP];
static volatile uint8_t s_note_len = 0;
static volatile uint16_t s_note_count = 0;

static void onStatusNotify(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool) {
  const BleDone* d = s_done;
  if (d && len >= d->len && memcmp(data, d->bytes, d->len) == 0) {
    s_done_on_also = chr && d->also_uuid && chr->getUUID() == NimBLEUUID(d->also_uuid);
    s_done_seen = true;
    return;
  }
  const size_t n = len < BLE_NOTE_KEEP ? len : BLE_NOTE_KEEP;
  for (size_t i = 0; i < n; i++) s_note[i] = data[i];
  s_note_len = (uint8_t)n;
  s_note_count++;
}

static void talkLogServices(NimBLEClient* client);

// Subscribes to one status characteristic of the service. A device without
// it is logged and left out; the print goes on without that channel.
static bool subscribeStatus(NimBLERemoteService* service, uint16_t uuid, const char* address) {
  NimBLERemoteCharacteristic* chr = service->getCharacteristic(NimBLEUUID(uuid));
  if (chr && chr->canNotify() && chr->subscribe(true, onStatusNotify)) return true;
  logSDf("BLE: %s: no status notifications on %04x", address, uuid);
  return false;
}

// The service by UUID first: NimBLE asks for it with Find By Type Value,
// one short request. Some printer chips do not answer that request although
// a full discovery (Read By Group Type) lists the very same service: a
// Phomemo M110 whose ff00/ff02 a phone saw as writable was turned away here
// as "not a Phomemo printer" (Discord, 06.12.2026). So a lookup that comes
// back empty discovers every service once and looks again; the bleTalk path
// below has always fallen back to the full list.
static NimBLERemoteCharacteristic* writableIn(NimBLEClient* client, uint16_t service_uuid,
                                              uint16_t char_uuid,
                                              NimBLERemoteService** service_out) {
  const NimBLEUUID service_id(service_uuid);
  const NimBLEUUID char_id(char_uuid);
  NimBLERemoteService* service = client->getService(service_id);
  if (!service) {
    for (NimBLERemoteService* s : client->getServices(true)) {
      if (s->getUUID() == service_id) { service = s; break; }
    }
    if (service) logSDf("BLE: %04x found only by a full discovery", service_uuid);
  }
  NimBLERemoteCharacteristic* chr = nullptr;
  if (service) {
    chr = service->getCharacteristic(char_id);
    if (!chr) {
      for (NimBLERemoteCharacteristic* c : service->getCharacteristics(true)) {
        if (c->getUUID() == char_id) { chr = c; break; }
      }
      if (chr) logSDf("BLE: %04x found only by a full discovery", char_uuid);
    }
  }
  *service_out = service;
  return chr;
}

BleWriteResult bleWriteBlocks(const char* address, uint16_t service_uuid,
                              uint16_t char_uuid, const BleBlock* blocks,
                              int count, BleProgressFn progress,
                              const BleDone* done) {
  if (!g_ble_enabled) return BLE_WRITE_OFF;
  if (s_stuck) return BLE_WRITE_STUCK;
  if (!address || !address[0] || !blocks || count <= 0) return BLE_WRITE_FAILED;
  if (!stackMayStart(progress)) return BLE_WRITE_INIT_FAILED;

  crumbSet("ble init");
  logHeap("before init");
  if (!stackUp()) {
    crumbSet("loop");
    logHeap("after failed init");
    logSD("BLE: init failed");
    return BLE_WRITE_INIT_FAILED;
  }
  logHeap("after init");
  NimBLEDevice::setMTU(BLE_PREFERRED_MTU);

  // The device as it advertises right now, so the connect carries its
  // address type. A printer that is off or out of range ends here.
  BleDevice found{};
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!findPrinter(address, found, progress)) {
    s_phase = BLE_PHASE_IDLE;
    if (scan) scan->clearResults();
    crumbSet("ble deinit");
    stackDown();
    crumbSet("loop");
    logHeap("after deinit");
    return BLE_WRITE_CONNECT_FAILED;
  }
  const NimBLEAddress peer(found.address, found.address_type);

  BleWriteResult result = BLE_WRITE_FAILED;
  NimBLEClient* client = NimBLEDevice::createClient();
  if (!client) {
    s_phase = BLE_PHASE_IDLE;
    logSD("BLE: no client");
    scan->clearResults();
    stackDown();
    crumbSet("loop");
    logHeap("after deinit");
    return BLE_WRITE_INIT_FAILED;
  }
  client->setConnectTimeout(BLE_CONNECT_TIMEOUT_MS);

  do {
    crumbSet("ble connect");
    s_phase = BLE_PHASE_CONNECT;
    if (progress) progress();
    bool connected = false;
    for (int attempt = 1; attempt <= BLE_CONNECT_TRIES && !connected; attempt++) {
      connected = client->connect(peer);
      if (connected) break;
      const int rc = client->getLastError();
      logSDf("BLE: connect to %s failed, rc=%d (try %d/%d)", address, rc, attempt, BLE_CONNECT_TRIES);
      if (rc != BLE_ERR_CONN_NOT_ESTABLISHED) break;
      delay(BLE_CONNECT_RETRY_MS);
    }
    if (!connected) {
      result = BLE_WRITE_CONNECT_FAILED;
      break;
    }
    crumbSet("ble services");
    NimBLERemoteService* service = nullptr;
    NimBLERemoteCharacteristic* chr = writableIn(client, service_uuid, char_uuid, &service);
    if (!chr || (!chr->canWrite() && !chr->canWriteNoResponse())) {
      // The link and NimBLE's last error too: a printer that drops the link
      // during discovery looks the same as one without the service.
      logSDf("BLE: %s has no writable %04x/%04x, connected=%u rc=%d", address, service_uuid,
             char_uuid, (unsigned)client->isConnected(), client->getLastError());
      // What the device does offer, as the bleTalk path logs it: what a
      // tester sends back, and what tells a wrong UUID from a wrong device.
      talkLogServices(client);
      result = BLE_WRITE_NO_CHARACTERISTIC;
      break;
    }
    bool listening = false;
    s_done_seen = false;
    s_done_on_also = false;
    s_note_len = 0;
    s_note_count = 0;
    s_done = done;
    if (done && done->notify_uuid) listening = subscribeStatus(service, done->notify_uuid, address);
    if (done && done->also_uuid && subscribeStatus(service, done->also_uuid, address)) listening = true;
    const size_t chunk = chunkFor(client->getMTU());
    const bool response = !chr->canWriteNoResponse();
    size_t total = 0;
    for (int b = 0; b < count; b++) total += blocks[b].len;
    logSDf("BLE: connected %s mtu=%u chunk=%u response=%u bytes=%u",
           address, (unsigned)client->getMTU(), (unsigned)chunk, (unsigned)response, (unsigned)total);

    crumbSet("ble write");
    s_phase = BLE_PHASE_SEND;
    s_total = total;
    const uint32_t started = millis();
    unsigned retried = 0;
    bool ok = true;
    for (int b = 0; ok && b < count; b++) {
      const BleBlock& blk = blocks[b];
      for (size_t pos = 0; pos < blk.len; pos += chunk) {
        const size_t n = (blk.len - pos) < chunk ? (blk.len - pos) : chunk;
        int tries = 0;
        for (;;) {
          if (!client->isConnected()) {
            logSDf("BLE: link dropped in block %d at %u/%u", b, (unsigned)pos, (unsigned)blk.len);
            ok = false;
            break;
          }
          if (chr->writeValue(blk.data + pos, n, response)) break;
          if (++tries > BLE_WRITE_RETRIES) {
            logSDf("BLE: write refused in block %d at %u/%u, rc=%d, gave up after %d tries",
                   b, (unsigned)pos, (unsigned)blk.len, client->getLastError(), tries - 1);
            ok = false;
            break;
          }
          retried++;
          delay(BLE_WRITE_RETRY_MS);
        }
        if (!ok) break;
        s_sent += n;
        delay(BLE_WRITE_CHUNK_GAP_MS);
        if (progress) progress();
      }
    }
    if (ok) logSDf("BLE: %u bytes sent in %u ms, %u chunks waited", (unsigned)total,
                   (unsigned)(millis() - started), retried);
    if (ok && done) {
      // Without the status characteristic there is nothing to wait for but
      // time; with it, the device says when it is through.
      crumbSet("ble await");
      s_phase = BLE_PHASE_AWAIT;
      const uint32_t wait_from = millis();
      while (!s_done_seen && client->isConnected() && millis() - wait_from < done->wait_ms) {
        delay(BLE_DONE_POLL_MS);
        if (progress) progress();
      }
      if (s_done_seen) logSDf("BLE: device done after %u ms on %04x", (unsigned)(millis() - wait_from),
                              s_done_on_also ? done->also_uuid : done->notify_uuid);
      else logSDf("BLE: no done signal within %u ms", (unsigned)done->wait_ms);
    }
    if (s_note_count) {
      char hex[3 * BLE_NOTE_KEEP + 1] = "";
      for (uint8_t i = 0; i < s_note_len; i++)
        snprintf(hex + 3 * i, sizeof(hex) - 3 * i, "%02X ", s_note[i]);
      logSDf("BLE: %u other status note(s), last: %s", (unsigned)s_note_count, hex);
    }
    if (!ok) result = BLE_WRITE_FAILED;
    else if (done && listening && !s_done_seen) result = BLE_WRITE_SENT_UNCONFIRMED;
    else result = BLE_WRITE_OK;
  } while (false);

  s_done = nullptr;
  s_phase = BLE_PHASE_IDLE;
  crumbSet("ble disconnect");
  if (client->isConnected()) client->disconnect();
  const uint32_t until = millis() + BLE_DISCONNECT_WAIT_MS;
  while (client->isConnected() && (int32_t)(until - millis()) > 0) delay(10);
  if (client->isConnected()) {
    // The link would not close. The client stays, and so does the stack: a
    // late callback into a deleted client is a crash, a stack that stays up
    // is 40 kB until the next restart. The lesser evil, and it is logged.
    s_stuck = true;
    logSD("BLE: disconnect timed out, stack kept up until restart");
    logHeap("stuck");
    return BLE_WRITE_STUCK;
  }
  // The client goes first and on its own, then the events of the session
  // get a moment to drain, then the stack. Deleting everything in one go
  // right after a failed connect is where a session ended in a panic.
  scan->clearResults();
  NimBLEDevice::deleteClient(client);
  delay(BLE_SETTLE_MS);
  crumbSet("ble deinit");
  stackDown();
  logHeap("after deinit");
  logSDf("BLE: write session %s result=%d", address, (int)result);
  crumbSet("loop");
  return result;
}

// ============================================================
//  THE TALK SESSION (see the header)
//
//  The write session's steps again, as helpers of their own: the
//  Phomemo path above is proven on hardware and stays as it is.
//  Bytes from the device land in a ring from the host task; the
//  driver drains it on the loop task and frames the packets.
// ============================================================

#define BLE_TALK_RX_SIZE   512   // a power of two; the driver reads often
#define BLE_TALK_POLL_MS    10
#define BLE_TALK_LOG_CHARS  12   // characteristics listed per open, at most

static NimBLEClient* s_talk_client = nullptr;
static NimBLERemoteCharacteristic* s_talk_chr = nullptr;
static NimBLERemoteService* s_talk_service = nullptr;
static bool s_talk_no_replay = false;
static bool s_talk_response = false;   // the characteristic takes writes with response only
// One writer (the host task) and one reader (the loop), each owning its own
// index: no lock. A full ring drops bytes and counts them. The two run on
// different cores: a barrier keeps each byte ahead of the index that hands
// it over, both ways.
static uint8_t s_rx[BLE_TALK_RX_SIZE];
static volatile uint16_t s_rx_head = 0, s_rx_tail = 0;
static volatile uint16_t s_rx_lost = 0;
static volatile bool s_rx_overflow = false;

// Host task, 4 kB of stack: copy and leave, no log.
static void onTalkNotify(NimBLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
  for (size_t i = 0; i < len; i++) {
    const uint16_t next = (s_rx_head + 1) & (BLE_TALK_RX_SIZE - 1);
    if (next == s_rx_tail) { s_rx_overflow = true; s_rx_lost = s_rx_lost + 1; continue; }
    s_rx[s_rx_head] = data[i];
    __sync_synchronize();   // the byte is in before the head says so
    s_rx_head = next;
  }
}

static bool talkStackUp(BleProgressFn progress) {
  if (!stackMayStart(progress)) return false;
  crumbSet("ble init");
  logHeap("before init");
  if (!stackUp()) {
    crumbSet("loop");
    logHeap("after failed init");
    logSD("BLE: init failed");
    return false;
  }
  logHeap("after init");
  NimBLEDevice::setMTU(BLE_PREFERRED_MTU);
  return true;
}

static bool talkConnect(NimBLEClient* client, const NimBLEAddress& found,
                        const char* address, BleProgressFn progress, bool retry_timeout) {
  crumbSet("ble connect");
  s_phase = BLE_PHASE_CONNECT;
  if (progress) progress();
  for (int attempt = 1; attempt <= BLE_CONNECT_TRIES; attempt++) {
    if (client->connect(found)) return true;
    const int rc = client->getLastError();
    logSDf("BLE: connect to %s failed, rc=%d (try %d/%d)", address, rc, attempt, BLE_CONNECT_TRIES);
    if (rc == BLE_HS_ETIMEOUT && retry_timeout) {
      retry_timeout = false;
      logSD("BLE: connection timeout, one extra attempt before protocol writes");
      delay(BLE_TIMEOUT_RETRY_MS);
      --attempt; // separate allowance; preserve the existing rc574 retry budget
      continue;
    }
    if (rc != BLE_ERR_CONN_NOT_ESTABLISHED) return false;
    delay(BLE_CONNECT_RETRY_MS);
  }
  return false;
}

static void propsString(const NimBLERemoteCharacteristic* c, char* out, size_t n) {
  snprintf(out, n, "%s%s%s%s%s", c->canRead() ? "R" : "", c->canWrite() ? "W" : "",
           c->canWriteNoResponse() ? "w" : "", c->canNotify() ? "N" : "",
           c->canIndicate() ? "I" : "");
}

// Every service and characteristic the device has, for the log: what a
// tester sends back when the pick below comes up empty.
static void talkLogServices(NimBLEClient* client) {
  int lines = 0;
  for (NimBLERemoteService* s : client->getServices(true)) {
    for (NimBLERemoteCharacteristic* c : s->getCharacteristics(true)) {
      if (lines++ >= BLE_TALK_LOG_CHARS) { logSD("BLE:   ... and more"); return; }
      char props[8];
      propsString(c, props, sizeof(props));
      logSDf("BLE:   svc %s chr %s [%s]", s->getUUID().toString().c_str(),
             c->getUUID().toString().c_str(), props);
    }
  }
}

static bool hasProps(const NimBLERemoteCharacteristic* c, uint8_t need) {
  if ((need & BLE_PROP_WRITE) && !c->canWrite()) return false;
  if ((need & BLE_PROP_WRITE_NR) && !c->canWriteNoResponse()) return false;
  if ((need & BLE_PROP_NOTIFY) && !c->canNotify()) return false;
  return true;
}

static NimBLERemoteCharacteristic* firstWithProps(NimBLERemoteService* s, uint8_t need) {
  if (!s) return nullptr;
  for (NimBLERemoteCharacteristic* c : s->getCharacteristics(false))
    if (hasProps(c, need)) return c;
  return nullptr;
}

// The service by UUID and the first characteristic in it of the shape asked
// for; failing the service, the first such characteristic anywhere, which
// the log calls a fallback so a wrong UUID in a driver shows.
static NimBLERemoteCharacteristic* talkPick(NimBLEClient* client, const BleTalkEndpoint& ep) {
  if (ep.write_uuid || ep.notify_uuid) {
    NimBLERemoteService* service = client->getService(ep.service_uuid);
    if (!service || !ep.write_uuid || !ep.notify_uuid) return nullptr;
    NimBLERemoteCharacteristic* c = service->getCharacteristic(NimBLEUUID(ep.write_uuid));
    return c && hasProps(c, ep.need_props) ? c : nullptr;
  }
  NimBLERemoteCharacteristic* c = firstWithProps(client->getService(ep.service_uuid), ep.need_props);
  if (c) return c;
  for (NimBLERemoteService* s : client->getServices(false)) {
    c = firstWithProps(s, ep.need_props);
    if (!c) continue;
    logSDf("BLE: no service %s, fallback to %s", ep.service_uuid, s->getUUID().toString().c_str());
    return c;
  }
  return nullptr;
}

// The way out of an open that never had a link: results, client, a moment,
// stack. Deleting everything at once after a failed connect once panicked.
static void talkAbort(NimBLEClient* client) {
  s_phase = BLE_PHASE_IDLE;
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (scan) scan->clearResults();
  if (client) NimBLEDevice::deleteClient(client);
  delay(BLE_SETTLE_MS);
  crumbSet("ble deinit");
  stackDown();
  crumbSet("loop");
  logHeap("after deinit");
}

BleWriteResult bleTalkOpen(const char* address, const BleTalkEndpoint& ep, BleProgressFn progress) {
  if (!g_ble_enabled) return BLE_WRITE_OFF;
  if (s_stuck) return BLE_WRITE_STUCK;
  if (!address || !address[0] || !ep.service_uuid || s_talk_client) return BLE_WRITE_FAILED;
  if (!talkStackUp(progress)) return BLE_WRITE_INIT_FAILED;

  BleDevice found{};
  if (!findPrinter(address, found, progress)) { talkAbort(nullptr); return BLE_WRITE_CONNECT_FAILED; }
  NimBLEClient* client = NimBLEDevice::createClient();
  if (!client) { logSD("BLE: no client"); talkAbort(nullptr); return BLE_WRITE_INIT_FAILED; }
  client->setConnectTimeout(BLE_CONNECT_TIMEOUT_MS);
  if (!talkConnect(client, NimBLEAddress(found.address, found.address_type), address, progress,
                   ep.retry_connect_timeout)) {
    talkAbort(client);
    return BLE_WRITE_CONNECT_FAILED;
  }

  s_talk_client = client;
  crumbSet("ble services");
  talkLogServices(client);
  NimBLERemoteCharacteristic* chr = talkPick(client, ep);
  if (!chr) {
    logSDf("BLE: %s has no characteristic of shape %02x in %s", address, ep.need_props, ep.service_uuid);
    bleTalkClose();
    return BLE_WRITE_NO_CHARACTERISTIC;
  }
  s_rx_head = 0;
  s_rx_tail = 0;
  s_rx_lost = 0;
  s_rx_overflow = false;
  s_talk_service = client->getService(ep.service_uuid);
  NimBLERemoteCharacteristic* notify = ep.notify_uuid && s_talk_service
      ? s_talk_service->getCharacteristic(NimBLEUUID(ep.notify_uuid)) : chr;
  const bool wants_notify = ep.notify_uuid || (ep.need_props & BLE_PROP_NOTIFY);
  if (wants_notify && (!notify || (!notify->canNotify() && !notify->canIndicate()) ||
                      !notify->subscribe(notify->canNotify(), onTalkNotify))) {
    logSDf("BLE: %s: subscribe to %s failed", address, chr->getUUID().toString().c_str());
    bleTalkClose();
    return BLE_WRITE_NO_CHARACTERISTIC;
  }
  s_talk_chr = chr;
  s_talk_response = !chr->canWriteNoResponse();
  s_talk_no_replay = ep.write_uuid != nullptr;
  logSDf("BLE: talk %s mtu=%u chr=%s response=%u", address, (unsigned)client->getMTU(),
         chr->getUUID().toString().c_str(), (unsigned)s_talk_response);
  return BLE_WRITE_OK;
}

bool bleTalkSelectWrite(const char* uuid, bool response) {
  s_talk_chr = nullptr;
  if (!bleTalkConnected() || !s_talk_service || !uuid || !uuid[0]) return false;
  NimBLERemoteCharacteristic* c = s_talk_service->getCharacteristic(NimBLEUUID(uuid));
  if (!c || (response ? !c->canWrite() : !c->canWriteNoResponse())) return false;
  s_talk_chr = c;
  s_talk_response = response;
  s_talk_no_replay = true;
  return true;
}

size_t bleTalkMaxWrite() {
  if (!s_talk_client || !s_talk_chr) return 0;
  const uint16_t mtu = s_talk_client->getMTU();
  return mtu > 3 + BLE_WRITE_CHUNK_MIN ? (size_t)(mtu - 3) : BLE_WRITE_CHUNK_MIN;
}

// One write, retried on back pressure as the write session's chunks are.
static bool talkWritePiece(const uint8_t* data, size_t n) {
  for (int tries = 0;; tries++) {
    if (!s_talk_client->isConnected()) { logSD("BLE: link dropped during a write"); return false; }
    if (s_talk_chr->writeValue(data, n, s_talk_response)) return true;
    if (s_talk_no_replay || tries >= BLE_WRITE_RETRIES) {
      logSDf("BLE: write refused, rc=%d, gave up after %d tries", s_talk_client->getLastError(), tries);
      return false;
    }
    delay(BLE_WRITE_RETRY_MS);
  }
}

bool bleTalkSend(const uint8_t* data, size_t n) {
  if (!s_talk_client || !s_talk_chr || !data || !n) return false;
  const size_t max = bleTalkMaxWrite();
  if (n > max) logSDf("BLE: %u byte packet goes in pieces of %u", (unsigned)n, (unsigned)max);
  for (size_t pos = 0; pos < n; pos += max) {
    const size_t piece = n - pos < max ? n - pos : max;
    if (!talkWritePiece(data + pos, piece)) return false;
  }
  return true;
}

size_t bleTalkRead(uint8_t* out, size_t max, uint32_t wait_ms) {
  if (!out || !max || !s_talk_client || (s_talk_no_replay && s_rx_overflow)) return 0;
  const uint32_t from = millis();
  while (s_rx_head == s_rx_tail) {
    if (!s_talk_client->isConnected() || millis() - from >= wait_ms) return 0;
    delay(BLE_TALK_POLL_MS);
  }
  size_t n = 0;
  const uint16_t head = s_rx_head;
  __sync_synchronize();     // no byte read ahead of the head that covers it
  while (n < max && s_rx_tail != head) {
    out[n++] = s_rx[s_rx_tail];
    __sync_synchronize();   // read before the tail frees its slot
    s_rx_tail = (s_rx_tail + 1) & (BLE_TALK_RX_SIZE - 1);
  }
  if (s_rx_lost) {
    logSDf("BLE: %u byte(s) from the device lost, ring full", (unsigned)s_rx_lost);
    s_rx_lost = 0;
  }
  return n;
}

bool bleTalkRxOverflowed() { return s_rx_overflow; }
bool bleTalkConnected() { return s_talk_client && s_talk_client->isConnected(); }
void bleTalkSetPhase(BleSessionPhase phase) { if (s_talk_client) s_phase = phase; }
void bleTalkSetProgress(size_t done, size_t total) { s_sent = done; s_total = total; }

BleWriteResult bleTalkClose() {
  NimBLEClient* client = s_talk_client;
  if (!client) return BLE_WRITE_OK;
  s_talk_chr = nullptr;
  s_talk_service = nullptr;
  s_phase = BLE_PHASE_IDLE;
  crumbSet("ble disconnect");
  if (client->isConnected()) client->disconnect();
  const uint32_t until = millis() + BLE_DISCONNECT_WAIT_MS;
  while (client->isConnected() && (int32_t)(until - millis()) > 0) delay(10);
  if (client->isConnected()) {
    // As after a write session: client and stack stay, see bleStackStuck().
    s_stuck = true;
    s_talk_client = nullptr;
    logSD("BLE: disconnect timed out, stack kept up until restart");
    logHeap("stuck");
    return BLE_WRITE_STUCK;
  }
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (scan) scan->clearResults();
  NimBLEDevice::deleteClient(client);
  s_talk_client = nullptr;
  delay(BLE_SETTLE_MS);
  crumbSet("ble deinit");
  stackDown();
  logHeap("after deinit");
  logSD("BLE: talk session closed");
  crumbSet("loop");
  return BLE_WRITE_OK;
}
