// EmulatorBench.cpp - serial test keys for the Pro emulator tests
// (tests/emulator). Never on a real unit: the test scripts copy this folder
// into a scratch copy of the sketch and build with -DST_EMULATOR. Moved
// into src/features/ by hand it compiles to nothing.
//
//   }  three test prints     {  list the Waiting list
//   (  hold the first waiting           )  cancel the print in hand
//   <  move the last waiting to the front  >  release the first held
//   _  cancel the first waiting         |  hold the print in hand
//   ~  a .stu update: 4-byte little-endian length, then the file
//
// -DST_CRASH_AT_BOOT makes a "bad" version that crashes as it starts, to
// prove the bootloader goes back to the last good one.

#include <Arduino.h>
#include "../../core/Config.h"
#if defined(ST_EMULATOR) && PRO_BUILD
#include "../../core/Feature.h"
#include "../../core/Log.h"
#include "../../queue/PrintQueue.h"
#include "../../update/ProUpdate.h"

namespace {

class EmulatorBench : public Feature {
public:
  EmulatorBench() : Feature("emulator-bench") {}

  void begin(const FeatureContext& ctx) override {
    _q = &ctx.queue;
#ifdef ST_CRASH_AT_BOOT
    Log.println("[emu] this build crashes at boot on purpose");
    delay(200);
    abort();
#endif
  }

  const char* menu() const override { return "} { ( ) < > _ | queue bench   ~ update over serial"; }

  bool serialKey(int c) override {
    switch (c) {
      case '}': add(); return true;
      case '{': list(); return true;
      case '(': act(0,  PrintQueue::QAct::Hold);    return true;
      case ')': act(-1, PrintQueue::QAct::Cancel);  return true;
      case '<': act(-2, PrintQueue::QAct::First);   return true;
      case '>': act(-3, PrintQueue::QAct::Release); return true;
      case '_': act(0,  PrintQueue::QAct::Cancel);  return true;
      case '|': act(-1, PrintQueue::QAct::Hold);    return true;
      case '~': update(); return true;
    }
    return false;
  }

private:
  PrintQueue* _q = nullptr;
  uint8_t     _n = 0;

  void add() {
    for (int i = 0; i < 3; i++) {
      char t[40];
      snprintf(t, sizeof(t), "Waiting list test %u\n", (unsigned)++_n);
      const JobSource src = { "bench", IPAddress(0, 0, 0, 0), "bench1" };
      const uint32_t id = _q->submitText(t, src, 0, 1, false, false);
      Log.printf("[bench] queued test print %u as job #%lu\n", (unsigned)_n, (unsigned long)id);
    }
  }

  void list() {
    static PrintQueue::WaitInfo w[PrintQueue::WAIT_MAX];
    PrintQueue::WaitInfo cur; uint8_t st = 0;
    if (_q->currentJob(cur, st)) Log.printf("[bench] in hand: #%lu state %u\n", (unsigned long)cur.id, st);
    else Log.println("[bench] in hand: none");
    const uint8_t n = _q->waitingList(w, PrintQueue::WAIT_MAX);
    String line = "[bench] waiting:";
    for (uint8_t i = 0; i < n; i++) line += String(" #") + w[i].id + (w[i].held ? "(held)" : "");
    Log.println(n ? line : String("[bench] waiting: none"));
  }

  // which: 0 first waiting, -1 the job in hand, -2 last waiting, -3 first held
  void act(int which, PrintQueue::QAct a) {
    static PrintQueue::WaitInfo w[PrintQueue::WAIT_MAX];
    PrintQueue::WaitInfo cur; uint8_t st = 0;
    const uint8_t n = _q->waitingList(w, PrintQueue::WAIT_MAX);
    uint32_t id = 0;
    if (which == -1) { if (_q->currentJob(cur, st)) id = cur.id; }
    else if (which == -2) { if (n) id = w[n - 1].id; }
    else if (which == -3) { for (uint8_t i = 0; i < n; i++) if (w[i].held) { id = w[i].id; break; } }
    else if (n) id = w[0].id;
    if (!id) { Log.println("[bench] no such print"); return; }
    char err[48] = "";
    const bool ok = _q->queueAction(id, a, nullptr, err, sizeof(err));
    Log.printf("[bench] action %u on #%lu: %s\n", (unsigned)a, (unsigned long)id, ok ? "ok" : err);
    // A visitor's token that does not match must be refused.
    if (which == 0 && a == PrintQueue::QAct::Hold) {
      const bool v = _q->queueAction(id, PrintQueue::QAct::Release, "stranger", err, sizeof(err));
      Log.printf("[bench] stranger release on #%lu: %s\n", (unsigned long)id, v ? "ALLOWED (wrong)" : err);
    }
  }

  // A .stu file over serial, through the same path as an upload in Settings.
  void update() {
    uint8_t lb[4];
    Serial.setTimeout(10000);
    if (Serial.readBytes(lb, 4) != 4) { Log.println("[bench] update: no length"); return; }
    const uint32_t len = lb[0] | (lb[1] << 8) | (lb[2] << 16) | ((uint32_t)lb[3] << 24);
    String err;
    if (!ProUpdate::uploadStart(err)) { Log.printf("[bench] update: %s\n", err.c_str()); return; }
    static uint8_t buf[1024];
    uint32_t got = 0; bool ok = true;
    while (got < len) {
      const size_t n = Serial.readBytes(buf, len - got < sizeof(buf) ? len - got : sizeof(buf));
      if (!n) { err = "serial timeout"; ok = false; ProUpdate::uploadAbort(); break; }
      got += n;
      if (!ProUpdate::uploadData(buf, n, err)) {
        ok = false;
        while (got < len) {                         // drain the rest of the file
          const size_t k = Serial.readBytes(buf, len - got < sizeof(buf) ? len - got : sizeof(buf));
          if (!k) break;
          got += k;
        }
        break;
      }
    }
    if (ok) ok = ProUpdate::uploadEnd(err);
    Log.printf("[bench] update (%u bytes): %s\n", (unsigned)len, ok ? "installed" : err.c_str());
  }
};

EmulatorBench bench;      // registers the feature

}  // namespace
#endif
