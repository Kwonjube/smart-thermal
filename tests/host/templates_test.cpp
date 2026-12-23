// Runs Designer.cpp's own handlers: see templates_test.sh.
#include "web/WebApi.h"
#include "core/Feature.h"
#include <LittleFS.h>
#include <iostream>
std::string fake_root; FakeFS LittleFS; uint32_t fake_ms = 0; time_t fake_now = 1798000000;
static WebApi api; static int fails = 0;
static void check(bool ok, const std::string& m) { std::cout << (ok ? "ok   " : "FAIL ") << m << "\n"; if (!ok) fails++; }
typedef std::map<std::string, std::string> Q;
static int call(const char* what, Q q) { api.w.a = q; api.w.out = ""; api.w.r.at(what).first(); return api.w.code; }
static int save(Q q, const std::string& d, size_t cut = 0, bool abort = false) {
  if (!q.count("bytes")) q["bytes"] = std::to_string(d.size()); api.w.a = q; auto& h = api.w.r.at("POST /api/templates"); auto& u = api.w.u;
  u.status = UPLOAD_FILE_START; u.currentSize = 0; h.second(); const size_t end = cut ? cut : d.size();
  for (size_t o = 0; o < end; o += u.currentSize) { u.status = UPLOAD_FILE_WRITE; u.currentSize = std::min(sizeof(u.buf), end - o); memcpy(u.buf, d.data() + o, u.currentSize); h.second(); }
  u.status = abort ? UPLOAD_FILE_ABORTED : UPLOAD_FILE_END; h.second(); if (!abort) h.first(); return api.w.code; }
static bool has(const std::string& s) { return api.w.out.find(s) != std::string::npos; }
int main() {
  char t[] = "/tmp/tplXXXXXX"; fake_root = mkdtemp(t); Features::routes(api);
  check(call("GET /api/templates", {}) == 200 && has("\"list\":[]") && has("\"max\":20"), "empty to begin with: " + api.w.out);
  std::string big(90000, 'x'); for (size_t i = 0; i < big.size(); i++) big[i] = 32 + i * 7 % 90; big[500] = '\n';
  check(save({{"name", "Caf\xc3\xa9 \"one\"\nline"}}, big) == 200 && has("\"id\":1,\"rev\":1"), "a 90 KB template is saved");
  check(call("GET /api/templates/one", {{"id", "1"}}) == 200 && api.w.out == big && api.w.len == big.size(), "and comes back byte for byte");
  check(call("GET /api/templates", {}) == 200 && has("Caf\xc3\xa9 \\\"one\\\"\\nline"), "a name with quotes and a line break is kept safely");
  check(save({{"name", "B"}, {"id", "1"}, {"rev", "1"}}, "{\"v\":2}") == 200 && has("\"rev\":2") && call("GET /api/templates/one", {{"id", "1"}}) == 200 && api.w.out == "{\"v\":2}", "replaced in place");
  check(save({{"name", "C"}, {"id", "1"}, {"rev", "1"}}, "{}") == 409, "an older copy cannot overwrite it: " + api.w.out);
  check(save({{"name", "C"}, {"id", "1"}, {"rev", "2"}, {"bytes", "5000"}}, std::string(5000, 'a'), 3000) == 400 && call("GET /api/templates/one", {{"id", "1"}}) == 200 && api.w.out == "{\"v\":2}", "an incomplete upload leaves the old version alone");
  save({{"name", "C"}, {"id", "1"}, {"rev", "2"}, {"bytes", "5000"}}, std::string(5000, 'a'), 3000, true);
  check(save({{"name", "D"}}, "{}") == 200 && has("\"id\":2"), "an interrupted upload does not spoil the next one");
  check(save({{"name", "E"}, {"bytes", "5"}}, std::string(5000, 'a')) == 400, "more data than declared is refused");
  check(save({{"name", "F"}, {"bytes", "200000"}}, "a") == 413 && save({{"name", " "}}, "a") == 400 && save({{"name", "G"}, {"id", "77"}}, "a") == 404, "too big, no name, no such template");
  check(call("GET /api/templates/one", {{"id", "../../x"}}) == 404 && call("GET /api/templates/file", {{"n", "../hidden.txt"}}) == 404, "paths cannot be steered");
  check(call("GET /api/templates/file", {{"n", "clear.woff2"}}) == 200 && api.w.out.substr(0, 4) == "wOF2", "fonts are served");
  check(call("GET /api/templates/file", {{"n", "designer.js.gz"}}) == 200 && (uint8_t)api.w.out[0] == 0x1f, "the script is served");
  call("POST /api/templates/starter", {{"key", "coupon-movie"}, {"show", "0"}}); call("POST /api/templates/starter", {{"key", "coupon-iou"}, {"show", "0"}}); call("POST /api/templates/starter", {{"key", "coupon-movie"}, {"show", "0"}});
  call("GET /api/templates", {}); check(has("\"hidden\":[\"coupon-iou\",\"coupon-movie\"]"), "deleted starters are remembered once each");
  check(call("POST /api/templates/starter", {{"key", "a,b"}, {"show", "0"}}) == 400, "odd starter names are refused");
  call("POST /api/templates/starter", {{"key", "*"}}); call("GET /api/templates", {}); check(has("\"hidden\":[]"), "bring back the starters");
  int n = 2; while (save({{"name", "N"}}, "{}") == 200) n++; check(n == 20 && api.w.code == 409, "stops at 20: " + api.w.out);
  check(call("POST /api/templates/delete", {{"id", "2"}}) == 200 && call("POST /api/templates/delete", {{"id", "2"}}) == 404 && save({{"name", "N"}}, "{}") == 200 && has("\"id\":21"), "delete makes room; numbers are not reused while newer ones exist");
  for (int i = 3; i < 22; i++) call("POST /api/templates/delete", {{"id", std::to_string(i)}}); std::string pad(80000, 'p'); int k = 0; while (save({{"name", "P"}}, pad) == 200) k++;
  check(api.w.code == 507 && LittleFS.totalBytes() - LittleFS.usedBytes() >= 64 * 1024, "stops before the storage is full, 64 KB always left (" + std::to_string(k) + " more fitted)");
  // Who sees what (0.27.0-s8).
  for (int i = 1; i < 60; i++) call("POST /api/templates/delete", {{"id", std::to_string(i)}});
  for (const char* n : {"Mine", "Ours", "Everyones"}) save({{"name", n}}, std::string("{\"n\":\"") + n + "\"}");
  check(call("GET /api/templates", {}) == 200 && has("\"name\":\"Mine\"") && has("\"s\":1") && !has("\"s\":0") && !has("\"s\":2"), "a new template is Visible");
  check(call("POST /api/templates/share", {{"id", "1"}, {"s", "0"}}) == 200 && call("POST /api/templates/share", {{"id", "3"}, {"s", "2"}}) == 200 && call("POST /api/templates/share", {{"key", "coupon-kinky"}, {"s", "0"}}) == 200, "one made Private, one Public, a starter Private");
  call("GET /api/templates", {}); check(has("Mine") && has("\"s\":0") && has("\"s\":2") && has("\"starters\":{\"coupon-kinky\":0}") && has("\"hidden\":[]"), "at home: all of them, with their settings");
  api.away = true;
  call("GET /api/templates", {}); check(!has("Mine") && has("Ours") && has("Everyones") && !has("\"s\":") && has("\"hidden\":[\"coupon-kinky\"]"), "online: the private ones are gone: " + api.w.out);
  check(call("GET /api/templates/one", {{"id", "1"}}) == 404 && !has("Mine") && call("GET /api/templates/one", {{"id", "2"}}) == 200, "online: a private one cannot be opened by number");
  check(call("POST /api/templates/delete", {{"id", "1"}}) == 404 && save({{"name", "X"}, {"id", "1"}, {"rev", "1"}}, "{}") == 404, "online: nor deleted or overwritten");
  check(call("POST /api/templates/share", {{"id", "1"}, {"s", "2"}}) == 403, "online: settings are refused");
  check(call("GET /api/templates/public", {}) == 200 && has("Everyones") && !has("Ours") && !has("Mine"), "other printers get the Public list only: " + api.w.out);
  check(call("GET /api/templates/public", {{"id", "3"}}) == 200 && has("Everyones") && call("GET /api/templates/public", {{"id", "2"}}) == 404 && call("GET /api/templates/public", {{"id", "1"}}) == 404, "and only Public designs");
  api.away = false;
  check(call("POST /api/templates/share", {{"id", "9"}, {"s", "2"}}) == 404 && call("POST /api/templates/share", {{"id", "1"}, {"s", "3"}}) == 400 && call("POST /api/templates/share", {{"key", "a,b"}, {"s", "0"}}) == 400 && call("POST /api/templates/share", {{"key", "coupon-iou"}, {"s", "2"}}) == 400, "nonsense is refused");
  call("POST /api/templates/share", {{"id", "1"}, {"s", "1"}}); call("POST /api/templates/share", {{"id", "1"}, {"s", "2"}}); call("POST /api/templates/share", {{"id", "1"}, {"s", "0"}}); check(call("GET /api/templates/public", {{"id", "1"}}) == 404, "changed back and forth: the last one counts");
  call("POST /api/templates/delete", {{"id", "3"}}); save({{"name", "New"}}, "{}"); check(has("\"id\":3") && call("GET /api/templates/public", {{"id", "3"}}) == 404, "a deleted Public template's number starts again as Visible");
  call("GET /api/templates", {}); check(has("\"gap\":152"), "the gap above a print is 19 mm to begin with");
  check(call("POST /api/templates/share", {{"gap", "120"}}) == 200 && call("GET /api/templates", {}) == 200 && has("\"gap\":120"), "and can be set for this printer");
  check(call("POST /api/templates/share", {{"gap", "20"}}) == 400 && call("POST /api/templates/share", {{"gap", "999"}}) == 400 && call("POST /api/templates/share", {{"gap", "x"}}) == 400, "within 8 to 40 mm");
  api.away = true; check(call("POST /api/templates/share", {{"gap", "160"}}) == 403, "online: refused"); api.away = false; call("GET /api/templates", {}); check(has("\"gap\":120"), "and unchanged");
  std::filesystem::remove_all(fake_root); std::cout << (fails ? "failed\n" : "all passed\n"); return fails; }
