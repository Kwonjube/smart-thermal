#include <Arduino.h>
#include <iostream>
#include "core/Log.h"
#include "printer/Printer.h"
#include "printer/Raster.h"
#include "printer/RasterZ.h"
#include "queue/PrintJob.h"
uint32_t fake_ms = 0; void delay(uint32_t) {} time_t fake_now = 0;
struct Fake : Transport { std::vector<uint8_t> b; bool up = false; bool open() override { up = true; return true; } void flush() override {} void close() override { up = false; } bool isOpen() override { return up; }
  const char* describe() override { return "fake"; } size_t write(const uint8_t* d, size_t n) override { b.insert(b.end(), d, d + n); return n; } };
struct StoredJob { uint32_t bytes; char error[64]; };
struct PrintQueue { Printer* _printer; Raster* _raster; bool _debug = false; uint16_t tailRowsFor(uint16_t, uint16_t) const { return 0; } bool renderRaster(PrintJob*, StoredJob&); };
#include "render.inc"
static int fails = 0; static void check(bool ok, const std::string& m) { std::cout << (ok ? "ok   " : "FAIL ") << m << "\n"; if (!ok) fails++; }
struct Seen { int rows = 0; std::vector<int> cuts; std::vector<uint8_t> px; bool bad = false; };
static Seen read(const std::vector<uint8_t>& b, size_t from) { Seen s; for (size_t i = from; i < b.size();) {
  if (b[i] == 0x1D && b[i + 1] == 'v') { int w = b[i + 4] | b[i + 5] << 8, r = b[i + 6] | b[i + 7] << 8; i += 8; s.px.insert(s.px.end(), &b[i], &b[i] + w * r); i += w * r; s.rows += r; if (!r) s.bad = true; }
  else if (b[i] == 0x1D && b[i + 1] == 'V' && b[i + 2] == 1) { s.cuts.push_back(s.rows); i += 3; }
  else if (b[i] == 0x1B && b[i + 1] == 'a') i += 3; else { s.bad = true; break; } } return s; }
int main() {
  for (int pieces = 0; pieces < 2; pieces++) for (int rows : { 150, 176, 392, 2000 }) for (int trim : { 0, 136, 400 }) {
    Fake t; Printer p(t, Profiles::POS8370); Raster r(p); PrintQueue q; q._printer = &p; q._raster = &r; p.begin(); size_t from = t.b.size();
    std::vector<uint8_t> px(72 * rows); for (size_t i = 0; i < px.size(); i++) px[i] = i * 7 ^ i >> 8;
    PrintJob j; memset((void*)&j, 0, sizeof j); j.widthDots = 576; j.rows = rows; j.trimRows = trim; j.noTail = true; j.cut = true;
    if (pieces) { size_t a = 5000; j.pieces.buf[0] = px.data(); j.pieces.len[0] = a; j.pieces.buf[1] = px.data() + a; j.pieces.len[1] = px.size() - a; j.pieces.count = 2; } else j.payload = px.data();
    StoredJob rec{}; bool ok = q.renderRaster(&j, rec); Seen s = read(t.b, from); bool want = trim && trim + 40 <= rows;
    check(ok && !s.bad && s.px == px && s.cuts.size() == (want ? 1 : 0) && (!want || s.cuts[0] == trim), std::string(pieces ? "pieces" : "whole") + ", " + std::to_string(rows) + " rows, trim " + std::to_string(trim) + (want ? ": one cut, exactly there, every dot intact" : ": no extra cut, every dot intact")); }
  Fake t; Printer p(t, Profiles::POS8370); Raster r(p); PrintQueue q; q._printer = &p; q._raster = &r; p.setAutoCut(false); p.begin(); size_t from = t.b.size(); std::vector<uint8_t> px(72 * 392); PrintJob j; memset((void*)&j, 0, sizeof j); j.widthDots = 576; j.rows = 392; j.trimRows = 136; j.noTail = true; j.payload = px.data(); StoredJob rec{}; q.renderRaster(&j, rec);
  check(read(t.b, from).cuts.empty(), "Auto cut off in Settings: no cut here either");
  std::cout << (fails ? "failed\n" : "all passed\n"); return fails; }
