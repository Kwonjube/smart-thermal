#include "OnlineKey.h"
#include "../core/B64.h"
#include <string.h>
#include "../core/Crypto.h"

#if defined(ESP_PLATFORM)
#include <esp_random.h>
void OnlineKey::fill(uint8_t* out, size_t n) { esp_fill_random(out, n); }
#else
#include <stdio.h>
void OnlineKey::fill(uint8_t* out, size_t n) {
  FILE* f = fopen("/dev/urandom", "rb");
  if (!f || fread(out, 1, n, f) != n) memset(out, 0x5a, n);
  if (f) fclose(f);
}
#endif

bool OnlineKey::generate(uint8_t d[32]) { return Crypto::p256Generate(d); }

bool OnlineKey::publicKey(const uint8_t d[32], uint8_t pub[65]) { return Crypto::p256Public(d, pub); }

bool OnlineKey::sign(const uint8_t d[32], const char* msg, uint8_t sig[64]) {
  uint8_t h[32];
  return Crypto::sha256(msg, strlen(msg), h) && Crypto::p256Sign(d, h, sig);
}

void OnlineKey::sha256hex(const char* msg, char out[65]) {
  uint8_t h[32];
  if (!Crypto::sha256(msg, strlen(msg), h)) memset(h, 0, sizeof(h));
  hexencode(h, 32, out);
}
