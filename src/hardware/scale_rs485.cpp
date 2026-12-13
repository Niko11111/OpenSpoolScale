#include "scale_rs485.h"

#include <string.h>

#include <algorithm>

#include "app_config.h"
#include "pins.h"
#include "scale_rs485_capture.h"
#include "sd_logger.h"
#include "services/rs485_cell_rules.h"

// Baud rates to try, the datasheet's RS485 default first. The cells were
// ordered as Modbus at 115200; 19200 is the own protocol's RS232 default.
static constexpr uint32_t RS485_BAUDS[] = { 115200, 9600, 19200, 38400, 57600 };
// Ordered with address 1. The broadcast read finds a cell set to another one.
static constexpr uint8_t RS485_ADDR = 1;
// Nine bytes take 9.4 ms at 9600 baud; the cell answers within a few more.
static constexpr uint32_t RS485_PROBE_TIMEOUT_MS = 40;
// The bytes of one answer follow without a pause (datasheet: frames are at
// least 0.5-2 ms apart). This long quiet after the first byte ends an answer
// whose length is not known in advance.
static constexpr uint32_t RS485_GAP_MS = 3;
// The loop asks every 200 ms; an answer still missing after this is lost.
static constexpr uint32_t RS485_REPLY_TIMEOUT_MS = 100;
// The cell counts as gone after this many requests in a row went without a
// valid answer. Counted in requests, not time: the loop asks every 200 ms
// while it reads, every 5 s while the scale is down, and not at all during
// the seconds the boot spends after the probe.
static constexpr uint8_t  RS485_MISSES_FOR_LOSS = 3;
static constexpr size_t   RS485_RX_MAX = 32;
static constexpr uint16_t RS485_SURVEY_LAST_MB_REG = 0x0010;
// The own protocol's readable registers. The table writes 23 without saying
// hex or decimal, so both are asked; reading changes nothing.
static constexpr uint8_t  RS485_SURVEY_OWN_REGS[] = { 0x01, 0x02, 0x17, 0x23 };
static constexpr uint8_t  RS485_BURST = 50;
static constexpr uint8_t  RS485_HISTORY = 10;
// The own protocol's division table runs from 0.0001 to 5 and the cell's
// graduation is 0.1 g: a cell counting in kilograms. Unconfirmed until a
// known weight sits on it; should it read a thousand times too small, this
// is the switch.
static constexpr bool     RS485_UNIT_IS_KG = true;
// In the verbose log, one line per this many readings (five a second).
static constexpr uint32_t RS485_VERBOSE_EVERY = 25;
static constexpr uint32_t RS485_GRAVITY_SCALE = 10000;  // 9.7946 is sent as 97946
// The loop's pace for this cell until measured otherwise: a reading every
// 100 ms, averaged over three, a window of 0.3 s against the NAU7802's 1.6 s.
static constexpr uint32_t RS485_SAMPLE_MS_DEFAULT = 100;
static constexpr uint8_t  RS485_FILTER_DEFAULT = 3;
static constexpr uint32_t RS485_SAMPLE_MS_MIN = 20;
static constexpr uint32_t RS485_SAMPLE_MS_MAX = 1000;

enum class Proto : uint8_t { None, Modbus, Own };

struct Link {
  Proto    proto;
  uint32_t baud;
  uint8_t  addr;
};

struct Counters {
  uint32_t ok;
  uint32_t bad;        // wrong checksum, wrong address, cut short
  uint32_t timeout;
  uint32_t exception;  // a Modbus exception answer
};

// One request and its answer, for the probe and the survey, which wait.
struct Exchange {
  uint8_t  req[CELL_MB_REQUEST_LEN];
  size_t   req_len;
  Proto    proto;
  bool     weight;      // a weight read: its answer's length is known
  uint8_t  rx[RS485_RX_MAX];
  size_t   len;
  uint32_t latency_us;  // last request bit out to first answer byte
};

static Link        s_link = { Proto::None, 0, 0 };
static Counters    s_cnt = {};
static bool        s_uart_on = false;

// The running read, driven from rs485CellPresent() and rs485CellAvailable().
static uint8_t     s_req[CELL_MB_REQUEST_LEN];
static size_t      s_req_len = 0;
static uint8_t     s_rx[RS485_RX_MAX];
static size_t      s_rx_len = 0;
static bool        s_waiting = false;
static uint32_t    s_sent_ms = 0;
static bool        s_fresh = false;
static uint32_t    s_last_good_ms = 0;
static uint8_t     s_misses = 0;
static CellReading s_last = {};
static int32_t     s_last_mg = 0;
static uint8_t     s_frame[RS485_RX_MAX];   // the last answer as it came
static size_t      s_frame_len = 0;
static int32_t     s_hist[RS485_HISTORY];
static uint8_t     s_hist_idx = 0;
static uint8_t     s_hist_n = 0;

// What the probe and the last survey found, as JSON, for the status.
static uint32_t    s_sample_ms = RS485_SAMPLE_MS_DEFAULT;
static uint8_t     s_filter_n = RS485_FILTER_DEFAULT;

static String      s_probe_json;
static String      s_survey_json;

static const char *protoName(Proto p) {
  switch (p) {
    case Proto::Modbus: return "modbus";
    case Proto::Own:    return "own";
    default:            return "none";
  }
}

static void appendHex(String &out, const uint8_t *p, size_t n) {
  char b[4];
  for (size_t i = 0; i < n; i++) {
    snprintf(b, sizeof(b), i ? " %02X" : "%02X", p[i]);
    out += b;
  }
}

static String hexOf(const uint8_t *p, size_t n) {
  String s;
  appendHex(s, p, n);
  return s;
}

static size_t buildWeightRequest(Proto p, uint8_t addr, uint8_t *out) {
  if (p == Proto::Modbus) {
    cellMbBuildRead(addr, CELL_MB_REG_WEIGHT, out);
    return CELL_MB_REQUEST_LEN;
  }
  cellOwnBuildRead(addr, CELL_OWN_REG_WEIGHT, out);
  return CELL_OWN_REQUEST_LEN;
}

static bool parseWeight(Proto p, const uint8_t *f, size_t n, CellReading *r) {
  return p == Proto::Modbus ? cellMbParseWeight(f, n, r) : cellOwnParseWeight(f, n, r);
}

// A weight answer has a known length: nine bytes in either protocol, five
// for a Modbus exception.
static bool weightReplyComplete(Proto p, const uint8_t *rx, size_t len) {
  if (p == Proto::Own) return len >= CELL_OWN_WEIGHT_LEN;
  const size_t want = cellMbExpectedLen(rx, len);
  return want && len >= want;
}

// RE and DE share the RTS line on this board, so the transceiver does not
// listen while it sends: no echo of the request comes back. Were that wrong,
// the probe log would show the request mirrored at the start of each answer.
static void uartOpen(uint32_t baud) {
  Serial1.begin(baud, SERIAL_8N1, hw_pins::RS485_RX, hw_pins::RS485_TX);
  const bool pins = Serial1.setPins(-1, -1, -1, hw_pins::RS485_DE);
  const bool flow = Serial1.setHwFlowCtrlMode(UART_HW_FLOWCTRL_DISABLE);
  const bool mode = Serial1.setMode(UART_MODE_RS485_HALF_DUPLEX);
  s_uart_on = true;
  if (!pins || !flow || !mode) {
    logSDf("RS485: UART setup refused (pins %d, flow %d, mode %d)", pins, flow, mode);
  }
}

static void uartClose() {
  if (!s_uart_on) return;
  Serial1.end();
  s_uart_on = false;
}

// A late answer to an older request is dropped before the next one goes out.
// flush() returns once the last bit has left, and the line turns to receive.
static void sendRequest(const uint8_t *req, size_t n) {
  while (Serial1.available()) Serial1.read();
  Serial1.write(req, n);
  Serial1.flush();
}

static void exchange(Exchange *ex) {
  ex->len = 0;
  ex->latency_us = 0;
  sendRequest(ex->req, ex->req_len);
  const uint32_t sent_us = micros();
  const uint32_t started = millis();
  uint32_t last_byte_ms = started;
  while (ex->len < RS485_RX_MAX) {
    while (Serial1.available() && ex->len < RS485_RX_MAX) {
      if (ex->len == 0) ex->latency_us = micros() - sent_us;
      ex->rx[ex->len++] = (uint8_t)Serial1.read();
      last_byte_ms = millis();
    }
    if (ex->weight && weightReplyComplete(ex->proto, ex->rx, ex->len)) break;
    if (ex->len && millis() - last_byte_ms >= RS485_GAP_MS) break;
    if (!ex->len && millis() - started >= RS485_PROBE_TIMEOUT_MS) break;
    delay(1);
  }
}

static void weightExchange(Proto p, uint8_t addr, Exchange *ex) {
  ex->proto = p;
  ex->weight = true;
  ex->req_len = buildWeightRequest(p, addr, ex->req);
  exchange(ex);
}

// ---- probe -------------------------------------------------------------

static void noteProbe(Proto p, uint32_t baud, uint8_t addr, const Exchange &ex) {
  const String rx = ex.len ? hexOf(ex.rx, ex.len) : String("no answer");
  logSDf("RS485 probe %lu %s @%02X: %s", (unsigned long)baud, protoName(p), addr, rx.c_str());
  if (s_probe_json.length() > 1) s_probe_json += ',';
  s_probe_json += F("{\"baud\":");
  s_probe_json += baud;
  s_probe_json += F(",\"proto\":\"");
  s_probe_json += protoName(p);
  s_probe_json += F("\",\"addr\":");
  s_probe_json += addr;
  s_probe_json += F(",\"rx\":\"");
  s_probe_json += rx;
  s_probe_json += F("\"}");
}

// Address 1 first, then the broadcast address, which a single cell answers
// with its own address whatever it was set to.
static bool probeAt(Proto p, uint32_t baud) {
  const uint8_t broadcast = p == Proto::Modbus ? CELL_MB_BROADCAST : CELL_OWN_BROADCAST;
  const uint8_t addrs[] = { RS485_ADDR, broadcast };
  for (uint8_t addr : addrs) {
    Exchange ex;
    weightExchange(p, addr, &ex);
    noteProbe(p, baud, addr, ex);
    CellReading r;
    if (!ex.len || !parseWeight(p, ex.rx, ex.len, &r)) continue;
    s_link = { p, baud, ex.rx[0] };
    return true;
  }
  return false;
}

static void resetState() {
  s_link = { Proto::None, 0, 0 };
  s_cnt = {};
  s_waiting = false;
  s_fresh = false;
  s_rx_len = 0;
  s_frame_len = 0;
  s_hist_idx = 0;
  s_hist_n = 0;
  s_last_good_ms = 0;
  s_misses = 0;
  s_probe_json = "[";
  s_survey_json = "";
}

// Every Modbus baud rate before any frame of the own protocol: a Modbus cell
// is found before it ever sees one. Its read "01 05 ..." would be a Modbus
// write (function 05) were it ever long enough to pass a CRC.
bool rs485CellBegin(void (*wait_cb)()) {
  uartClose();
  resetState();
  uartOpen(RS485_BAUDS[0]);
  const Proto protos[] = { Proto::Modbus, Proto::Own };
  for (Proto p : protos) {
    for (uint32_t baud : RS485_BAUDS) {
      Serial1.updateBaudRate(baud);
      if (!probeAt(p, baud)) continue;
      s_probe_json += ']';
      logSDf("RS485 cell found: %s, %lu baud, address %u", protoName(p),
             (unsigned long)baud, s_link.addr);
      s_last_good_ms = millis();
      rs485CellSurvey();
      return true;
    }
    if (wait_cb) wait_cb();
  }
  s_probe_json += ']';
  uartClose();
  logSD("RS485: no cell answered on J7");
  return false;
}

// ---- running read --------------------------------------------------------

static void noteReading(const CellReading &r) {
  s_last = r;
  s_last_mg = cellMicroToMg(r.micro, RS485_UNIT_IS_KG);
  s_fresh = true;
  s_last_good_ms = millis();
  s_misses = 0;
  s_cnt.ok++;
  s_hist[s_hist_idx] = s_last_mg;
  s_hist_idx = (s_hist_idx + 1) % RS485_HISTORY;
  if (s_hist_n < RS485_HISTORY) s_hist_n++;
  if (rs485CaptureActive()) rs485CaptureAdd(s_last_mg, r.stable);
  if (sd_verbose && s_cnt.ok % RS485_VERBOSE_EVERY == 0) {
    logSDf("RS485 cell: %ld mg%s (ok %lu, bad %lu, timeout %lu, exc %lu)",
           (long)s_last_mg, r.stable ? " stable" : "", (unsigned long)s_cnt.ok,
           (unsigned long)s_cnt.bad, (unsigned long)s_cnt.timeout,
           (unsigned long)s_cnt.exception);
  }
}

static void takeAnswer() {
  memcpy(s_frame, s_rx, s_rx_len);
  s_frame_len = s_rx_len;
  if (s_link.proto == Proto::Modbus && s_rx_len >= 2 && (s_rx[1] & CELL_MB_EXCEPTION_BIT)) {
    s_cnt.exception++;
    s_misses++;
    return;
  }
  CellReading r;
  if (s_rx[0] != s_link.addr || !parseWeight(s_link.proto, s_rx, s_rx_len, &r)) {
    s_cnt.bad++;
    s_misses++;
    return;
  }
  noteReading(r);
}

static void sendNext() {
  s_req_len = buildWeightRequest(s_link.proto, s_link.addr, s_req);
  sendRequest(s_req, s_req_len);
  s_rx_len = 0;
  s_waiting = true;
  s_sent_ms = millis();
}

// Collects what arrived, settles the request it answers, and sends the next
// one once nothing is pending. The answer then waits in the UART until the
// next call, up to 200 ms at the loop's pace: young enough for a scale.
static void pump() {
  if (s_link.proto == Proto::None) return;
  while (Serial1.available() && s_rx_len < RS485_RX_MAX) s_rx[s_rx_len++] = (uint8_t)Serial1.read();
  if (s_waiting && weightReplyComplete(s_link.proto, s_rx, s_rx_len)) {
    takeAnswer();
    s_waiting = false;
  } else if (s_waiting && millis() - s_sent_ms >= RS485_REPLY_TIMEOUT_MS) {
    if (s_rx_len) {
      memcpy(s_frame, s_rx, s_rx_len);
      s_frame_len = s_rx_len;
      s_cnt.bad++;
    } else {
      s_cnt.timeout++;
    }
    s_misses++;
    s_waiting = false;
  }
  if (!s_waiting) sendNext();
}

bool rs485CellFound() { return s_link.proto != Proto::None; }

bool rs485CellPresent() {
  pump();
  return s_link.proto != Proto::None && s_misses < RS485_MISSES_FOR_LOSS;
}

bool rs485CellAvailable() {
  pump();
  return s_fresh;
}

int32_t rs485CellReadRaw() {
  s_fresh = false;
  return s_last_mg;
}

uint32_t rs485CellSampleMs() { return s_sample_ms; }
uint8_t rs485CellFilterSize() { return s_filter_n; }

void rs485CellSetPace(uint32_t sample_ms, uint8_t filter_size) {
  s_sample_ms = std::min(std::max(sample_ms, RS485_SAMPLE_MS_MIN), RS485_SAMPLE_MS_MAX);
  s_filter_n = std::min(std::max(filter_size, (uint8_t)1), (uint8_t)SCALE_FILTER_SIZE);
  logSDf("RS485 pace: a reading every %lu ms, average over %u", (unsigned long)s_sample_ms,
         s_filter_n);
}

void rs485CellTick() {
  if (rs485CaptureActive()) pump();
}

// ---- survey ----------------------------------------------------------------

static const char *answerState(const Exchange &ex) {
  if (!ex.len) return "none";
  if (ex.proto == Proto::Own) return cellOwnFrameOk(ex.rx, ex.len) ? "ok" : "sum";
  if (!cellMbFrameOk(ex.rx, ex.len)) return "crc";
  return (ex.rx[1] & CELL_MB_EXCEPTION_BIT) ? "exception" : "ok";
}

// What a documented Modbus register's four data bytes mean, for the log.
static String mbRegisterNote(uint16_t reg, const uint8_t *d) {
  const uint32_t v = ((uint32_t)d[0] << 24) | ((uint32_t)d[1] << 16) | ((uint32_t)d[2] << 8) | d[3];
  char b[48];
  switch (reg) {
    case CELL_MB_REG_GRAVITY:
      snprintf(b, sizeof(b), "gravity %lu.%04lu", (unsigned long)(v / RS485_GRAVITY_SCALE),
               (unsigned long)(v % RS485_GRAVITY_SCALE));
      break;
    case CELL_MB_REG_DISCRIM:
      snprintf(b, sizeof(b), "version 0x%02X, discrimination %u", d[0], d[3]);
      break;
    case CELL_MB_REG_FILTER:  snprintf(b, sizeof(b), "filter %lu", (unsigned long)v); break;
    case CELL_MB_REG_ADDRESS: snprintf(b, sizeof(b), "address %lu", (unsigned long)v); break;
    default: return String();
  }
  return String(b);
}

static void noteRegister(String &j, const char *reg, const Exchange &ex, const String &note) {
  const char *state = answerState(ex);
  const String rx = hexOf(ex.rx, ex.len);
  logSDf("RS485 reg %s: %s %s %s", reg, state, rx.c_str(), note.c_str());
  if (j.length() > 1) j += ',';
  j += F("{\"reg\":\"");  j += reg;
  j += F("\",\"state\":\""); j += state;
  j += F("\",\"rx\":\"");   j += rx;
  j += F("\",\"note\":\""); j += note;
  j += F("\"}");
}

static String surveyModbusRegisters() {
  String j = "[";
  for (uint16_t reg = 0; reg <= RS485_SURVEY_LAST_MB_REG; reg++) {
    Exchange ex;
    ex.proto = Proto::Modbus;
    ex.weight = false;
    ex.req_len = CELL_MB_REQUEST_LEN;
    cellMbBuildRead(s_link.addr, reg, ex.req);
    exchange(&ex);
    const bool ok = strcmp(answerState(ex), "ok") == 0 && ex.len >= CELL_MB_REPLY_LEN;
    char name[8];
    snprintf(name, sizeof(name), "%04X", reg);
    noteRegister(j, name, ex, ok ? mbRegisterNote(reg, ex.rx + 3) : String());
  }
  return j + ']';
}

static String surveyOwnRegisters() {
  String j = "[";
  for (uint8_t reg : RS485_SURVEY_OWN_REGS) {
    Exchange ex;
    ex.proto = Proto::Own;
    ex.weight = false;
    ex.req_len = CELL_OWN_REQUEST_LEN;
    cellOwnBuildRead(s_link.addr, reg, ex.req);
    exchange(&ex);
    char name[8];
    snprintf(name, sizeof(name), "%02X", reg);
    noteRegister(j, name, ex, String());
  }
  return j + ']';
}

struct BurstStats {
  uint8_t  got;
  uint8_t  stable;
  int32_t  lo_mg;
  int32_t  hi_mg;
  int64_t  sum_mg;
  uint32_t lat_min_us;
  uint32_t lat_max_us;
  uint64_t lat_sum_us;
};

static void burstAdd(BurstStats &s, int32_t mg, bool stable, uint32_t latency_us) {
  if (s.got == 0 || mg < s.lo_mg) s.lo_mg = mg;
  if (s.got == 0 || mg > s.hi_mg) s.hi_mg = mg;
  if (s.got == 0 || latency_us < s.lat_min_us) s.lat_min_us = latency_us;
  if (latency_us > s.lat_max_us) s.lat_max_us = latency_us;
  s.sum_mg += mg;
  s.lat_sum_us += latency_us;
  s.got++;
  if (stable) s.stable++;
}

static String burstJson(const BurstStats &s, uint32_t elapsed_ms) {
  const long mean_mg = s.got ? (long)(s.sum_mg / s.got) : 0;
  const unsigned long lat_avg = s.got ? (unsigned long)(s.lat_sum_us / s.got) : 0;
  const unsigned long rate_x10 = elapsed_ms ? (unsigned long)s.got * 10000UL / elapsed_ms : 0;
  logSDf("RS485 burst: %u/%u answers, %lu.%lu per s, latency %lu-%lu us (avg %lu), "
         "%ld..%ld mg, mean %ld mg, stable %u", s.got, RS485_BURST, rate_x10 / 10, rate_x10 % 10,
         (unsigned long)s.lat_min_us, (unsigned long)s.lat_max_us, lat_avg,
         (long)s.lo_mg, (long)s.hi_mg, mean_mg, s.stable);
  char b[256];
  snprintf(b, sizeof(b),
           "{\"asked\":%u,\"got\":%u,\"ms\":%lu,\"per_s_x10\":%lu,\"lat_us\":[%lu,%lu,%lu],"
           "\"min_mg\":%ld,\"max_mg\":%ld,\"mean_mg\":%ld,\"stable\":%u}",
           RS485_BURST, s.got, (unsigned long)elapsed_ms, rate_x10, (unsigned long)s.lat_min_us,
           lat_avg, (unsigned long)s.lat_max_us, (long)s.lo_mg, (long)s.hi_mg, mean_mg, s.stable);
  return String(b);
}

// Weight readings back to back, as fast as the cell answers: how long it
// takes to answer, how many a second it gives, and how far they scatter.
static String surveyBurst() {
  BurstStats s = {};
  const uint32_t started = millis();
  for (uint8_t i = 0; i < RS485_BURST; i++) {
    Exchange ex;
    weightExchange(s_link.proto, s_link.addr, &ex);
    CellReading r;
    if (!ex.len || !parseWeight(s_link.proto, ex.rx, ex.len, &r)) continue;
    burstAdd(s, cellMicroToMg(r.micro, RS485_UNIT_IS_KG), r.stable, ex.latency_us);
  }
  return burstJson(s, millis() - started);
}

bool rs485CellSurvey() {
  if (s_link.proto == Proto::None) return false;
  // The running request's answer, if any, is dropped by the first exchange.
  s_waiting = false;
  logSDf("RS485 survey: %s, %lu baud, address %u", protoName(s_link.proto),
         (unsigned long)s_link.baud, s_link.addr);
  const String regs = s_link.proto == Proto::Modbus ? surveyModbusRegisters() : surveyOwnRegisters();
  const String burst = surveyBurst();
  s_survey_json = F("{\"regs\":");
  s_survey_json += regs;
  s_survey_json += F(",\"burst\":");
  s_survey_json += burst;
  s_survey_json += '}';
  return true;
}

// ---- status ------------------------------------------------------------------

static void appendLast(String &j) {
  char b[160];
  snprintf(b, sizeof(b),
           ",\"last\":{\"micro\":%lld,\"mg\":%ld,\"stable\":%s,\"decimals\":%u,\"age_ms\":%lu,\"rx\":\"",
           (long long)s_last.micro, (long)s_last_mg, s_last.stable ? "true" : "false",
           s_last.decimals, (unsigned long)(millis() - s_last_good_ms));
  j += b;
  appendHex(j, s_frame, s_frame_len);
  j += F("\"},\"history_mg\":[");
  for (uint8_t i = 0; i < s_hist_n; i++) {
    const uint8_t at = (s_hist_idx + RS485_HISTORY - s_hist_n + i) % RS485_HISTORY;
    if (i) j += ',';
    j += s_hist[at];
  }
  j += ']';
}

String rs485CellStatusJson() {
  String j;
  j.reserve(2048);
  char b[320];
  snprintf(b, sizeof(b),
           "{\"found\":%s,\"proto\":\"%s\",\"baud\":%lu,\"addr\":%u,\"unit\":\"%s\","
           "\"pace\":{\"ms\":%lu,\"n\":%u},\"capture\":\"%s\","
           "\"counts\":{\"ok\":%lu,\"bad\":%lu,\"timeout\":%lu,\"exception\":%lu}",
           s_link.proto != Proto::None ? "true" : "false", protoName(s_link.proto),
           (unsigned long)s_link.baud, s_link.addr, RS485_UNIT_IS_KG ? "kg" : "g",
           (unsigned long)s_sample_ms, s_filter_n, rs485CaptureStateName(),
           (unsigned long)s_cnt.ok, (unsigned long)s_cnt.bad, (unsigned long)s_cnt.timeout,
           (unsigned long)s_cnt.exception);
  j += b;
  appendLast(j);
  j += F(",\"probe\":");
  j += s_probe_json.length() ? s_probe_json : String("[]");
  j += F(",\"survey\":");
  j += s_survey_json.length() ? s_survey_json : String("null");
  j += '}';
  return j;
}
