// update_test.cpp - runs the firmware's UpdateCheck (SmartThermal Pro,
// v0.27.0-s3) on a PC against files made by tools/sign_update.js.
// Driven by update_test.sh. Usage:
//   update_test <UpdateKey.h> <current version> <file> <expect> [<file> <expect>]...
// expect: "ok", or a word that must appear in the refusal.
#include "../../SmartThermal/src/update/UpdateCheck.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <regex>

static std::vector<uint8_t> readAll(const char* f) {
  std::ifstream in(f, std::ios::binary);
  return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
}

int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "usage\n"); return 2; }
  std::ifstream kh(argv[1]); std::stringstream ss; ss << kh.rdbuf();
  std::smatch m; std::string s = ss.str();
  uint8_t pub[65] = {0};
  if (std::regex_search(s, m, std::regex("UPDATE_PUBKEY\\[65\\]\\s*=\\s*\\{([^}]*)\\}"))) {
    std::string body = m[1]; std::regex hx("0x([0-9a-fA-F]{2})"); int i = 0;
    for (auto it = std::sregex_iterator(body.begin(), body.end(), hx); it != std::sregex_iterator() && i < 65; ++it)
      pub[i++] = (uint8_t)strtol((*it)[1].str().c_str(), nullptr, 16);
  }
  int fails = 0;
  for (int a = 3; a + 1 < argc; a += 2) {
    const char* file = argv[a]; const char* want = argv[a + 1];
    std::vector<uint8_t> d = readAll(file);
    std::string got;
    if (d.size() < UpdateCheck::HEADER) got = "too short";
    else {
      UpdateCheck::Header h;
      const char* err = UpdateCheck::checkHeader(d.data(), pub, argv[2], "esp32s3", 0x1E0000, h);
      if (err) got = err;
      else if (d.size() - UpdateCheck::HEADER != h.fwLen) got = "length does not match";
      else {
        // As the unit does while the firmware arrives.
        uint8_t hash[32];
        UpdateCheck::sha256(d.data() + UpdateCheck::HEADER, h.fwLen, hash);
        got = memcmp(hash, h.sha256, 32) ? "firmware hash does not match" : "ok";
      }
    }
    const bool pass = !strcmp(want, "ok") ? got == "ok" : got.find(want) != std::string::npos;
    printf("%s %-28s -> %s\n", pass ? "PASS" : "FAIL", strrchr(file, '/') ? strrchr(file, '/') + 1 : file, got.c_str());
    if (!pass) fails++;
  }
  // Version order the firmware relies on.
  struct { const char *a, *b; int want; } v[] = {
    {"0.27.0", "0.27.0-s3", 1}, {"0.27.0-s3", "0.27.0-s2", 1}, {"0.27.1", "0.27.0", 1},
    {"0.26.3", "0.27.0-s2", -1}, {"1.0.0", "0.99.9", 1}, {"0.27.0-s3", "0.27.0-s3", 0} };
  for (auto& t : v) {
    int c = UpdateCheck::compareVersions(t.a, t.b); c = c > 0 ? 1 : c < 0 ? -1 : 0;
    printf("%s compare %s vs %s = %d\n", c == t.want ? "PASS" : "FAIL", t.a, t.b, c);
    if (c != t.want) fails++;
  }
  printf(fails ? "%d FAILED\n" : "ALL PASS\n", fails);
  return fails ? 1 : 0;
}
