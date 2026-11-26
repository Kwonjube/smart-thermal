// UpdateCheck.cpp - see UpdateCheck.h.
#include "UpdateCheck.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include "../core/Crypto.h"

namespace UpdateCheck {

bool sha256(const uint8_t* in, size_t len, uint8_t out[32]) { return Crypto::sha256(in, len, out); }

bool keyPresent(const uint8_t pub[65]) {
  if (pub[0] != 0x04) return false;
  for (int i = 1; i < 65; i++) if (pub[i]) return true;
  return false;
}

static void parseVersion(const char* v, long n[4]) {
  n[0] = n[1] = n[2] = 0;
  n[3] = LONG_MAX;                          // a release sorts after "-sN"
  const char* p = v;
  for (int i = 0; i < 3 && isdigit((unsigned char)*p); i++) {
    char* e;
    n[i] = strtol(p, &e, 10);
    p = e;
    if (*p != '.') break;
    p++;
  }
  while (*p && *p != '-') p++;
  if (*p == '-') {
    while (*p && !isdigit((unsigned char)*p)) p++;
    n[3] = *p ? strtol(p, nullptr, 10) : 0;
  }
}

int compareVersions(const char* a, const char* b) {
  long x[4], y[4];
  parseVersion(a, x);
  parseVersion(b, y);
  for (int i = 0; i < 4; i++) if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  return 0;
}

static bool verifySignature(const uint8_t* hdr, const uint8_t pub[65]) {
  uint8_t hash[32];
  return sha256(hdr, SIGNED, hash) && Crypto::p256Verify(pub, hash, hdr + SIGNED);
}

const char* checkHeader(const uint8_t* hdr, const uint8_t pub[65],
                        const char* current, const char* target,
                        uint32_t maxLen, Header& out) {
  if (memcmp(hdr, "STUPDT01", 8) != 0) return "not a SmartThermal update file";
  memcpy(out.version, hdr + 8, 16);  out.version[16] = 0;
  memcpy(out.target,  hdr + 24, 8);  out.target[8]   = 0;
  out.fwLen = (uint32_t)hdr[32] | ((uint32_t)hdr[33] << 8)
            | ((uint32_t)hdr[34] << 16) | ((uint32_t)hdr[35] << 24);
  memcpy(out.sha256, hdr + 36, 32);
  if (!keyPresent(pub)) return "this firmware has no update key (see docs/UPDATES.md)";
  // The signature first: nothing else in an unsigned file is believed.
  if (!verifySignature(hdr, pub)) return "not signed with this printer's update key";
  if (strcmp(out.target, target) != 0) return "made for a different chip";
  if (out.fwLen < 1024 || out.fwLen > maxLen) return "firmware size is wrong";
  if (compareVersions(out.version, current) <= 0) return "not newer than the version running";
  return nullptr;
}

}  // namespace UpdateCheck
