// TestBench.cpp - the Test bench (0.27.0-s5): measures the printer's and the
// unit's limits in a controlled way. An optional feature for testing: move
// this folder to feature-ignore/ when testing is done, and the unit no
// longer has it. Nothing else in the firmware refers to it.
//
//   Page:   TestBenchPage.h  Settings > Test bench (home network, Expert)
//   API:    GET /api/bench (state, memory, last results), POST /api/bench/run,
//           POST /api/bench/stop, GET /api/bench/log.csv, POST /api/bench/clear.
//           All home network only.
//   Files:  /bench.csv (one line per print), /bench.bin (storage route, deleted
//           after each print).
//   Needs:  no libraries beyond the firmware's own (ArduinoJson).
//
// A run prints a test pattern (BenchPattern.h) as one job, on the printer
// task with the printer to itself (PrintQueue::runOnPrinterTask), repeated
// with a chosen rest. One-test choices override the normal ones and are
// never saved: rows per command, white tail, rest between prints, where
// the picture is held (made as it prints, held in memory, stored in flash),
// a darkness command, and stopping on purpose part way through sending.
//
// It measures what the printer does: bytes sent and how fast, the longest
// wait for the printer to take data (and where, in mm), and the time from
// the first byte to the printer's "printed" reply (cut + ESC v).
//
// Exception to "only EscPos.cpp holds ESC/POS bytes": the darkness commands
// under test are listed here, so they leave the firmware with the bench.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "../../core/Config.h"
#include "../../core/Feature.h"
#include "../../core/Log.h"
#include "../../core/Mem.h"
#include "../../printer/Printer.h"
#include "../../printer/RasterPieces.h"
#include "../../queue/PrintQueue.h"
#include "../../web/WebApi.h"
#include "BenchPattern.h"
#include "TestBenchPage.h"

namespace {

using BenchPattern::Kind;

enum class Route : uint8_t { Direct = 0, Memory = 1, Storage = 2 };
static const char* ROUTE_NAME[] = { "made as it prints", "held in memory", "stored in flash" };
static const char* KIND_NAME[]  = { "ruled grey", "grey", "solid" };

// Darkness and speed commands seen on ESC/POS printers. A printer that obeys
// one may KEEP it (its own saved setting); its utility puts it back.
struct Cmd { const char* name; uint8_t len; uint8_t b[7]; };
static const Cmd CMDS[] = {
  { "none",                 0, {} },
  { "GS ( K -6 (lighter)",  7, { 0x1D, '(', 'K', 0x02, 0x00, 0x31, 0xFA } },
  { "GS ( K +6 (darker)",   7, { 0x1D, '(', 'K', 0x02, 0x00, 0x31, 0x06 } },
  { "DC2 # 0",              3, { 0x12, '#', 0x00 } },
  { "DC2 # 15",             3, { 0x12, '#', 0x0F } },
  { "GS | 0",               3, { 0x1D, '|', 0x00 } },
};
static const uint8_t NCMDS = sizeof(CMDS) / sizeof(CMDS[0]);

struct Params {
  Kind     kind      = Kind::Ruled;
  uint8_t  coverage  = 30;     // %
  uint16_t mm        = 200;
  uint8_t  widthPct  = 100;
  uint8_t  repeats   = 1;
  int32_t  gapMs     = -1;     // -1: the normal rest (pacing table)
  uint16_t chunk     = 0;      // rows per command; 0: automatic
  bool     tail      = true;
  bool     cut       = true;
  Route    route     = Route::Direct;
  uint8_t  cmd       = 0;
  uint32_t stopAfter = 0;      // bytes; 0: send it all
};

struct Result {
  uint32_t run;  uint8_t rep;  Params p;
  uint16_t widthDots, chunk;  uint8_t coverage;
  uint32_t bytes, prepMs, sendMs, rateBps, longestMs, longestAtMm, doneMs;
  bool     ok;   char result[56];
};

enum Phase : uint8_t { IDLE, QUEUED, PREPARING, PRINTING, WAITING, RESTING, RECOVERING };
static const char* PHASE_NAME[] = { "idle", "waiting for the printer", "preparing",
                                    "printing", "waiting for the printed reply",
                                    "resting", "waiting to reconnect" };

const char*  LOG_PATH = "/bench.csv";
const char*  BIN_PATH = "/bench.bin";
const uint8_t KEEP    = 12;          // results kept for the page

struct State {
  volatile uint8_t  phase = IDLE;
  volatile bool     stop  = false;
  Params            p;
  volatile uint8_t  rep = 0;
  volatile uint32_t sent = 0, total = 0;
  uint32_t          run = 0;
  Result            res[KEEP];
  uint8_t           count = 0;       // results held (newest last)
} g;

SemaphoreHandle_t g_lock  = nullptr;
PrintQueue*       g_queue = nullptr;

void record(const Result& r) {
  xSemaphoreTake(g_lock, portMAX_DELAY);
  if (g.count == KEEP) { memmove(&g.res[0], &g.res[1], sizeof(Result) * (KEEP - 1)); g.count--; }
  g.res[g.count++] = r;
  xSemaphoreGive(g_lock);

  const bool fresh = !LittleFS.exists(LOG_PATH);
  File f = LittleFS.open(LOG_PATH, FILE_APPEND);
  if (!f) return;
  if (fresh)
    f.println("run,repeat,uptime_s,pattern,coverage_pct,mm,width_dots,rows_per_command,"
              "white_tail,cut,route,command,stop_after_kb,bytes,prepare_ms,send_ms,kb_per_s,"
              "longest_wait_ms,longest_wait_at_mm,printed_ms,free_ram,largest_block,result");
  f.printf("%lu,%u,%lu,%s,%u,%u,%u,%u,%s,%s,%s,\"%s\",%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,\"%s\"\n",
           (unsigned long)r.run, r.rep, (unsigned long)(millis() / 1000),
           KIND_NAME[(uint8_t)r.p.kind], r.coverage, r.p.mm, r.widthDots, r.chunk,
           r.p.tail ? "on" : "off", r.p.cut ? "on" : "off", ROUTE_NAME[(uint8_t)r.p.route],
           CMDS[r.p.cmd].name, (unsigned long)(r.p.stopAfter / 1024),
           (unsigned long)r.bytes, (unsigned long)r.prepMs, (unsigned long)r.sendMs,
           (unsigned long)(r.rateBps / 1024), (unsigned long)r.longestMs,
           (unsigned long)r.longestAtMm, (unsigned long)r.doneMs,
           (unsigned)Mem::free8(), (unsigned)Mem::block8(), r.result);
  f.close();
}

// Waits ms in small steps, giving up early on Stop.
void rest(uint32_t ms) {
  const uint32_t until = millis() + ms;
  while ((int32_t)(millis() - until) < 0 && !g.stop) vTaskDelay(pdMS_TO_TICKS(100));
}

// Where the picture is while it prints.
struct Source {
  Route route = Route::Direct;
  BenchPattern::Maker maker;
  File file;
  RasterPieces pieces = {};
  uint8_t* whole = nullptr;     // Pro: the whole picture in PSRAM
  bool     iram  = false;

  void release() {
    if (file) file.close();
    if (route == Route::Storage) LittleFS.remove(BIN_PATH);
    if (whole) { free(whole); whole = nullptr; }
    for (uint8_t i = 0; i < pieces.count; i++) {
      if (pieces.isWord(i)) Mem::release(pieces.buf[i]); else free(pieces.buf[i]);
    }
    pieces.count = 0;
  }

  // n bytes of the picture from byte offset at, into out (whole rows).
  bool read(uint8_t* out, size_t at, size_t n) {
    const uint16_t rb = maker.rowBytes();
    switch (route) {
      case Route::Direct:  maker.rows(out, at / rb, n / rb); return true;
      case Route::Storage: return file.read(out, n) == n;
      case Route::Memory:
        if (whole) { memcpy(out, whole + at, n); return true; }
        { size_t o = 0;
          return pieces.each(at, n, [&](const uint8_t* p, size_t k) { memcpy(out + o, p, k); o += k; }); }
    }
    return false;
  }
};

// Holds total bytes the way an uploaded picture is held: Pro in PSRAM,
// the original unit in pure IRAM plus ordinary memory, keeping 16 KB free.
bool holdInMemory(Source& s, size_t total, char* why, size_t whyLen) {
#if PRO_BUILD
  if (Mem::hasPsram()) {
    s.whole = static_cast<uint8_t*>(heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!s.whole) { snprintf(why, whyLen, "no room: PSRAM largest %u KB", (unsigned)(Mem::psramBlock8() / 1024)); return false; }
    return true;
  }
#endif
  const size_t KEEP_FREE = 16 * 1024;
  size_t left = total;
  if (Mem::iramFree() >= 4096 && s.pieces.count < RasterPieces::MAX) {
    const size_t k = min(left, Mem::iramFree());
    uint8_t* p = Mem::iramTake(k);
    if (p) { s.pieces.buf[s.pieces.count] = p; s.pieces.len[s.pieces.count] = (k + 3) & ~(size_t)3;
             s.pieces.word |= 1 << s.pieces.count; s.pieces.count++; left -= min(left, (k + 3) & ~(size_t)3); }
  }
  while (left && s.pieces.count < RasterPieces::MAX) {
    const size_t f = Mem::free8(), b = Mem::block8();
    if (f <= KEEP_FREE + 4096 || b < 4096) break;
    size_t k = min(left, min(b, f - KEEP_FREE));
    k -= k % 4;
    uint8_t* p = static_cast<uint8_t*>(malloc(k));
    if (!p) break;
    s.pieces.buf[s.pieces.count] = p; s.pieces.len[s.pieces.count] = k; s.pieces.count++;
    left -= k;
  }
  if (left) {
    snprintf(why, whyLen, "no room: held %u of %u KB", (unsigned)((total - left) / 1024), (unsigned)(total / 1024));
    return false;
  }
  return true;
}

// One print of the pattern. Returns false if the run should stop.
bool printOnce(Printer& pr, const Params& p, uint8_t rep, Result& r) {
  memset(&r, 0, sizeof(r));
  r.run = g.run; r.rep = rep; r.p = p;
  const uint16_t printable = pr.printableDots();
  uint16_t w = (uint16_t)((uint32_t)printable * p.widthPct / 100) & ~7u;
  if (w < 64) w = 64;
  const uint32_t rows = (uint32_t)p.mm * 8;
  r.widthDots = w;
  r.coverage  = p.kind == Kind::Solid ? 100
              : p.kind == Kind::Ruled ? (uint8_t)min<uint32_t>(100, p.coverage + (100 - p.coverage) / 40)
              : p.coverage;
  const uint16_t chunk = p.chunk ? p.chunk : pr.chunkRowsFor(w, rows > 65535 ? 65535 : rows);
  r.chunk = chunk;
  const uint16_t tail = p.tail ? g_queue->whiteTailRows(w, rows > 65535 ? 65535 : rows) : 0;

  Source s;
  s.route = p.route;
  s.maker.begin(p.kind, w, p.coverage);
  const uint16_t rb = s.maker.rowBytes();
  const size_t total = (size_t)rb * rows;
  g.total = total; g.sent = 0;

  // A slice of whole rows: big writes keep delivery at full speed.
  const size_t SLICE = (size_t)rb * max<size_t>(1, (PRO_BUILD ? 32768 : 8192) / rb);
  uint8_t* buf = static_cast<uint8_t*>(malloc(SLICE));
  if (!buf) { strlcpy(r.result, "out of memory (slice)", sizeof(r.result)); return false; }

  // Prepare the picture where the route says.
  g.phase = PREPARING;
  const uint32_t t0p = millis();
  bool okPrep = true;
  if (p.route == Route::Storage) {
    const size_t freeFs = LittleFS.totalBytes() - LittleFS.usedBytes();
    if (total + 64 * 1024 > freeFs) {
      snprintf(r.result, sizeof(r.result), "storage: needs %u KB, %u KB free",
               (unsigned)(total / 1024), (unsigned)(freeFs / 1024));
      okPrep = false;
    } else {
      File f = LittleFS.open(BIN_PATH, FILE_WRITE);
      for (size_t at = 0; f && at < total; at += SLICE) {
        const size_t n = min(SLICE, total - at);
        s.maker.rows(buf, at / rb, n / rb);
        if (f.write(buf, n) != n) { strlcpy(r.result, "storage write failed", sizeof(r.result)); okPrep = false; break; }
        vTaskDelay(1);
      }
      if (f) f.close(); else { strlcpy(r.result, "storage open failed", sizeof(r.result)); okPrep = false; }
      if (okPrep) s.file = LittleFS.open(BIN_PATH, FILE_READ);
      if (okPrep && !s.file) { strlcpy(r.result, "storage read failed", sizeof(r.result)); okPrep = false; }
    }
  } else if (p.route == Route::Memory) {
    if (!holdInMemory(s, total, r.result, sizeof(r.result))) okPrep = false;
    for (size_t at = 0; okPrep && at < total; at += SLICE) {
      const size_t n = min(SLICE, total - at);
      s.maker.rows(buf, at / rb, n / rb);
      if (s.whole) memcpy(s.whole + at, buf, n); else s.pieces.put(at, buf, n);
    }
  }
  r.prepMs = millis() - t0p;
  if (!okPrep) { free(buf); s.release(); return false; }

  // The printer: there, with paper, cover shut.
  g.phase = PRINTING;
  if (!pr.begin()) { strlcpy(r.result, "printer not answering", sizeof(r.result)); free(buf); s.release(); return false; }
  uint8_t st;
  if (pr.status(4, st, 400) && Printer::statusValid(st) && (st & 0x60)) {
    pr.end(); strlcpy(r.result, "out of paper (E04)", sizeof(r.result)); free(buf); s.release(); return false;
  }
  if (pr.status(2, st, 400) && Printer::statusValid(st) && (st & 0x04)) {
    pr.end(); strlcpy(r.result, "cover open (E05)", sizeof(r.result)); free(buf); s.release(); return false;
  }

  char label[64];
  snprintf(label, sizeof(label), "Bench %lu.%u  %s %u%%  %u mm  chunk %u  %s",
           (unsigned long)g.run, rep, KIND_NAME[(uint8_t)p.kind], p.coverage, p.mm, chunk,
           p.route == Route::Direct ? "" : (p.route == Route::Memory ? "memory" : "storage"));
  pr.align(Align::Left).font(Font::B).line(label).normal();
  if (p.cmd && p.cmd < NCMDS) pr.escpos().raw(CMDS[p.cmd].b, CMDS[p.cmd].len);
  pr.align(Align::Center);

  const uint32_t t0 = millis();
  size_t sent = 0;
  bool stoppedOnPurpose = false, ok = true;
  for (uint32_t y = 0; y < rows && ok && !stoppedOnPurpose; y += chunk) {
    const uint16_t n = (uint16_t)min<uint32_t>(chunk, rows - y);
    if (!pr.ok() || !pr.escpos().rasterHeader(RasterMode::Normal, rb, n)) {
      strlcpy(r.result, "raster band rejected", sizeof(r.result)); ok = false; break;
    }
    size_t left = (size_t)n * rb;
    while (left) {
      const size_t k = min(left, SLICE);
      if (!s.read(buf, sent, k)) { strlcpy(r.result, "could not read the picture", sizeof(r.result)); ok = false; break; }
      const uint32_t tw = millis();
      pr.escpos().raw(buf, k);
      const uint32_t dt = millis() - tw;
      if (dt > r.longestMs) { r.longestMs = dt; r.longestAtMm = (uint32_t)(sent / rb / 8); }
      sent += k; left -= k; g.sent = sent;
      if (pr.writeFailed()) { strlcpy(r.result, pr.writeError(), sizeof(r.result)); ok = false; break; }
      if (p.stopAfter && sent >= p.stopAfter) {
        // Stopped on purpose part way through a command: the printer still
        // expects `left` bytes. Recorded as owed, as a real failure would be.
        pr.link().addShortfall(left);
        pr.disconnect();
        stoppedOnPurpose = true;
        break;
      }
    }
  }
  r.bytes  = sent;
  r.sendMs = millis() - t0;
  r.rateBps = r.sendMs ? (uint32_t)((uint64_t)sent * 1000 / r.sendMs) : 0;
  free(buf);
  s.release();

  if (stoppedOnPurpose) {
    // The printer's own recovery takes ~35 s; then pay what it is owed and
    // see whether it answers. If it doesn't, it needs switching off and on.
    g.phase = RECOVERING;
    rest(40000);
    const bool back = pr.recoverStream();
    if (back) pr.end(); else pr.disconnect();
    snprintf(r.result, sizeof(r.result), "stopped at %u KB on purpose; %s",
             (unsigned)(sent / 1024), back ? "printer answered again" : "printer NOT answering");
    r.ok = back;
    return false;
  }

  if (ok) {
    if (tail) pr.escpos().rasterBlank(rb, tail);
    pr.align(Align::Left);
    if (p.cut) pr.feed(1).cut(); else pr.feed(3);
    g.phase = WAITING;
    // Long enough for the slowest printer plus a soft pause or two.
    const uint32_t timeout = 30000 + rows * 2 + 90000;
    uint32_t waited = 0;
    const bool printed = pr.waitPrinted(timeout, &waited);
    r.doneMs = millis() - t0;
    if (!pr.end()) ok = false;
    if (!printed) {
      snprintf(r.result, sizeof(r.result), "no printed reply in %lu s", (unsigned long)(timeout / 1000));
      ok = false;
    } else if (!ok) {
      strlcpy(r.result, "stream not drained", sizeof(r.result));
    } else {
      strlcpy(r.result, "printed", sizeof(r.result));
    }
  } else {
    pr.end();
    // A band that failed part way leaves the printer mid-command.
    if (pr.recoverStream()) pr.end(); else pr.disconnect();
  }
  r.ok = ok;
  return ok;
}

void runBench(Printer& pr, void*) {
  const Params p = g.p;
  Log.printf("[bench] run %lu: %s %u%%, %u mm, %u%% wide, x%u, %s\n",
             (unsigned long)g.run, KIND_NAME[(uint8_t)p.kind], p.coverage, p.mm,
             p.widthPct, p.repeats, ROUTE_NAME[(uint8_t)p.route]);
  uint8_t coverage = p.coverage;
  for (uint8_t rep = 1; rep <= p.repeats && !g.stop; rep++) {
    g.rep = rep;
    Result r;
    const bool more = printOnce(pr, p, rep, r);
    coverage = r.coverage;
    record(r);
    Log.printf("[bench] %lu.%u: %s, %lu KB at %lu KB/s, longest wait %lu ms at %lu mm, printed in %lu ms\n",
               (unsigned long)r.run, rep, r.result, (unsigned long)(r.bytes / 1024),
               (unsigned long)(r.rateBps / 1024), (unsigned long)r.longestMs,
               (unsigned long)r.longestAtMm, (unsigned long)r.doneMs);
    if (!more) break;
    if (rep < p.repeats) {
      g.phase = RESTING;
      rest(p.gapMs >= 0 ? (uint32_t)p.gapMs : g_queue->restMsFor(r.coverage, (uint32_t)p.mm * 8));
    }
  }
  // Normal prints after it rest as if it had been a normal print.
  g_queue->restAfter(coverage, (uint32_t)p.mm * 8);
  g.phase = IDLE;
  g.stop  = false;
}

// --- Web ----------------------------------------------------------------

void addResult(JsonArray a, const Result& r) {
  JsonObject o = a.add<JsonObject>();
  o["run"] = r.run; o["rep"] = r.rep;
  o["pattern"] = KIND_NAME[(uint8_t)r.p.kind]; o["coverage"] = r.coverage;
  o["mm"] = r.p.mm; o["width"] = r.widthDots; o["chunk"] = r.chunk;
  o["tail"] = r.p.tail; o["route"] = ROUTE_NAME[(uint8_t)r.p.route];
  o["command"] = CMDS[r.p.cmd].name;
  o["bytes"] = r.bytes; o["prepMs"] = r.prepMs; o["sendMs"] = r.sendMs;
  o["kbps"] = r.rateBps / 1024; o["longestMs"] = r.longestMs; o["longestAtMm"] = r.longestAtMm;
  o["printedMs"] = r.doneMs; o["ok"] = r.ok; o["result"] = r.result;
}

bool parse(JsonObjectConst in, Params& p, char* err, size_t errLen) {
  const char* k = in["pattern"] | "ruled";
  p.kind = !strcmp(k, "grey") ? Kind::Grey : !strcmp(k, "solid") ? Kind::Solid : Kind::Ruled;
  p.coverage = constrain((int)(in["coverage"] | 30), 1, 100);
  p.mm       = constrain((int)(in["mm"] | 200), 5, 3000);
  p.widthPct = constrain((int)(in["width"] | 100), 10, 100);
  p.repeats  = constrain((int)(in["repeats"] | 1), 1, 20);
  const int gap = in["gap"] | -1;                  // seconds; -1 normal rest
  p.gapMs    = gap < 0 ? -1 : (int32_t)constrain(gap, 0, 600) * 1000;
  const int chunk = in["chunk"] | 0;
  p.chunk    = chunk <= 0 ? 0 : (uint16_t)constrain(chunk, 8, 4096);
  p.tail     = in["tail"] | true;
  p.cut      = in["cut"] | true;
  const char* rt = in["route"] | "direct";
  p.route    = !strcmp(rt, "memory") ? Route::Memory : !strcmp(rt, "storage") ? Route::Storage : Route::Direct;
  p.cmd      = constrain((int)(in["command"] | 0), 0, NCMDS - 1);
  const int stopKB = in["stopAfterKB"] | 0;
  p.stopAfter = stopKB > 0 ? (uint32_t)stopKB * 1024 : 0;
  if (p.stopAfter && !(in["risk"] | false)) {
    strlcpy(err, "stopping part way needs the tick that says the printer may need switching off and on", errLen);
    return false;
  }
  if (p.route == Route::Storage && p.mm > 1500) { strlcpy(err, "stored in flash: up to 1500 mm", errLen); return false; }
  return true;
}

class TestBench : public Feature {
public:
  TestBench() : Feature("test-bench") {}

  const char* page() const override { return TEST_BENCH_PAGE; }
  const char* menu() const override { return "b Test bench: state and last result"; }

  void begin(const FeatureContext& ctx) override {
    g_queue = &ctx.queue;
    if (!g_lock) g_lock = xSemaphoreCreateMutex();
    LittleFS.remove(BIN_PATH);                    // left by a restart mid-run
  }

  bool serialKey(int c) override {
    if (c != 'b') return false;
    Log.printf("[bench] %s; %u result(s) held\n", PHASE_NAME[g.phase], g.count);
    if (g.count) {
      const Result& r = g.res[g.count - 1];
      Log.printf("[bench] last: %lu.%u %s, %lu KB/s, printed in %lu ms\n",
                 (unsigned long)r.run, r.rep, r.result, (unsigned long)(r.rateBps / 1024),
                 (unsigned long)r.doneMs);
    }
    return true;
  }

  void routes(WebApi& api) override {
    WebServer& web = api.server();
    web.on("/api/bench", HTTP_GET, [&api] {
      if (!api.localOnly()) return;
      JsonDocument d;
      d["phase"] = PHASE_NAME[g.phase];
      d["running"] = g.phase != IDLE;
      d["run"] = g.run; d["rep"] = g.rep; d["repeats"] = g.p.repeats;
      d["sent"] = g.sent; d["total"] = g.total;
      JsonObject m = d["memory"].to<JsonObject>();
      m["free"] = Mem::free8(); m["largest"] = Mem::block8(); m["iram"] = Mem::iramFree();
#if PRO_BUILD
      if (Mem::hasPsram()) { m["psramFree"] = Mem::psramFree8(); m["psramLargest"] = Mem::psramBlock8(); }
#endif
      m["storageFree"] = LittleFS.totalBytes() - LittleFS.usedBytes();
      JsonArray cmds = d["commands"].to<JsonArray>();
      for (uint8_t i = 0; i < NCMDS; i++) cmds.add(CMDS[i].name);
      JsonArray a = d["results"].to<JsonArray>();
      xSemaphoreTake(g_lock, portMAX_DELAY);
      for (int i = g.count - 1; i >= 0; i--) addResult(a, g.res[i]);   // newest first
      xSemaphoreGive(g_lock);
      String out; serializeJson(d, out);
      api.sendJson(200, out);
    });
    web.on("/api/bench/run", HTTP_POST, [&api] {
      WebServer& web = api.server();
      if (!api.localOnly()) return;
      if (g.phase != IDLE || g_queue->taskPending()) { api.sendError(409, "a test is already running"); return; }
      JsonDocument in;
      if (deserializeJson(in, web.arg("plain"))) { api.sendError(400, "bad JSON"); return; }
      Params p; char err[96] = "";
      if (!parse(in.as<JsonObjectConst>(), p, err, sizeof(err))) { api.sendError(400, err); return; }
      g.p = p; g.stop = false; g.run++; g.rep = 0; g.sent = 0; g.total = 0;
      g.phase = QUEUED;
      if (!g_queue->runOnPrinterTask(runBench, nullptr)) { g.phase = IDLE; api.sendError(409, "the printer task is busy"); return; }
      api.sendJson(202, String("{\"run\":") + g.run + "}");
    });
    web.on("/api/bench/stop", HTTP_POST, [&api] {
      if (!api.localOnly()) return;
      g.stop = true;
      api.sendJson(200, "{\"stopping\":true}");
    });
    web.on("/api/bench/log.csv", HTTP_GET, [&api] {
      WebServer& web = api.server();
      if (!api.localOnly()) return;
      File f = LittleFS.open(LOG_PATH, FILE_READ);
      if (!f) { api.sendError(404, "no results yet"); return; }
      web.sendHeader("Content-Disposition", "attachment; filename=\"smartthermal-bench.csv\"");
      web.streamFile(f, "text/csv");
      f.close();
    });
    web.on("/api/bench/clear", HTTP_POST, [&api] {
      if (!api.localOnly()) return;
      if (g.phase != IDLE) { api.sendError(409, "a test is running"); return; }
      LittleFS.remove(LOG_PATH);
      xSemaphoreTake(g_lock, portMAX_DELAY); g.count = 0; xSemaphoreGive(g_lock);
      api.sendJson(200, "{\"cleared\":true}");
    });
  }
};

TestBench testBench;      // registers the feature

}  // namespace
