// Crypto.h - the few crypto operations the firmware needs, through the PSA
// Crypto API: the one API in every Mbed TLS the unit can be built with -
// 2.28 (a PC, for the host tests), 3.6 (esp32 board package 3.3.x) and 4.x
// (board package 4.x, which removed the older mbedtls_ecdsa/ecp/sha calls).
//
// P-256 keys are the raw 32-byte private value d and the 65-byte
// uncompressed public point; signatures are raw r||s (64 bytes), as the
// browser's and the Worker's WebCrypto use. Unchanged from the older calls,
// so keys saved by earlier versions keep working.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <psa/crypto.h>

namespace Crypto {

bool sha1(const void* in, size_t len, uint8_t out[20]);
bool sha256(const void* in, size_t len, uint8_t out[32]);

// SHA-256 of data that arrives in pieces (an update being written to flash).
class Sha256 {
public:
  bool begin();
  bool update(const void* d, size_t n);
  bool finish(uint8_t out[32]);
  void abort();
private:
  psa_hash_operation_t _op = psa_hash_operation_init();
  bool _on = false;
};

bool p256Generate(uint8_t d[32]);
bool p256Public(const uint8_t d[32], uint8_t pub[65]);
bool p256Sign(const uint8_t d[32], const uint8_t hash[32], uint8_t sig[64]);
bool p256Verify(const uint8_t pub[65], const uint8_t hash[32], const uint8_t sig[64]);

}  // namespace Crypto
