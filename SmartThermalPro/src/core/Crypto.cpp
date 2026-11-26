// Crypto.cpp - see Crypto.h.
#include "Crypto.h"
#include <string.h>

namespace Crypto {

// psa_crypto_init() may be called any number of times; the first does the work.
static bool ready() { return psa_crypto_init() == PSA_SUCCESS; }

static bool hash(psa_algorithm_t alg, const void* in, size_t len, uint8_t* out, size_t outLen) {
  size_t n = 0;
  return ready() &&
         psa_hash_compute(alg, static_cast<const uint8_t*>(in), len, out, outLen, &n) == PSA_SUCCESS &&
         n == outLen;
}

bool sha1(const void* in, size_t len, uint8_t out[20])   { return hash(PSA_ALG_SHA_1, in, len, out, 20); }
bool sha256(const void* in, size_t len, uint8_t out[32]) { return hash(PSA_ALG_SHA_256, in, len, out, 32); }

bool Sha256::begin() {
  abort();
  _op = psa_hash_operation_init();
  _on = ready() && psa_hash_setup(&_op, PSA_ALG_SHA_256) == PSA_SUCCESS;
  return _on;
}
bool Sha256::update(const void* d, size_t n) {
  return _on && psa_hash_update(&_op, static_cast<const uint8_t*>(d), n) == PSA_SUCCESS;
}
bool Sha256::finish(uint8_t out[32]) {
  if (!_on) return false;
  size_t n = 0;
  const bool ok = psa_hash_finish(&_op, out, 32, &n) == PSA_SUCCESS && n == 32;
  _on = false;
  if (!ok) psa_hash_abort(&_op);
  return ok;
}
void Sha256::abort() {
  if (_on) psa_hash_abort(&_op);
  _on = false;
}

static const psa_algorithm_t ECDSA = PSA_ALG_ECDSA(PSA_ALG_SHA_256);

// A key in PSA's keystore for one operation; destroyed when it goes.
struct Key {
  psa_key_id_t id = 0;
  ~Key() { if (id) psa_destroy_key(id); }
};

static void attrs(psa_key_attributes_t& a, psa_key_type_t type, psa_key_usage_t usage) {
  a = psa_key_attributes_init();
  psa_set_key_type(&a, type);
  psa_set_key_bits(&a, 256);
  psa_set_key_usage_flags(&a, usage);
  psa_set_key_algorithm(&a, ECDSA);
}

static bool importPrivate(const uint8_t d[32], psa_key_usage_t usage, Key& k) {
  psa_key_attributes_t a;
  attrs(a, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1), usage);
  const bool ok = ready() && psa_import_key(&a, d, 32, &k.id) == PSA_SUCCESS;
  psa_reset_key_attributes(&a);
  return ok;
}

bool p256Generate(uint8_t d[32]) {
  if (!ready()) return false;
  psa_key_attributes_t a;
  attrs(a, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1), PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_EXPORT);
  Key k;
  size_t n = 0;
  const bool ok = psa_generate_key(&a, &k.id) == PSA_SUCCESS &&
                  psa_export_key(k.id, d, 32, &n) == PSA_SUCCESS && n == 32;
  psa_reset_key_attributes(&a);
  return ok;
}

bool p256Public(const uint8_t d[32], uint8_t pub[65]) {
  Key k;
  size_t n = 0;
  return importPrivate(d, 0, k) &&
         psa_export_public_key(k.id, pub, 65, &n) == PSA_SUCCESS && n == 65;
}

bool p256Sign(const uint8_t d[32], const uint8_t h[32], uint8_t sig[64]) {
  Key k;
  size_t n = 0;
  return importPrivate(d, PSA_KEY_USAGE_SIGN_HASH, k) &&
         psa_sign_hash(k.id, ECDSA, h, 32, sig, 64, &n) == PSA_SUCCESS && n == 64;
}

bool p256Verify(const uint8_t pub[65], const uint8_t h[32], const uint8_t sig[64]) {
  if (!ready()) return false;
  psa_key_attributes_t a;
  attrs(a, PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1), PSA_KEY_USAGE_VERIFY_HASH);
  Key k;
  const bool ok = psa_import_key(&a, pub, 65, &k.id) == PSA_SUCCESS &&
                  psa_verify_hash(k.id, ECDSA, h, 32, sig, 64) == PSA_SUCCESS;
  psa_reset_key_attributes(&a);
  return ok;
}

}  // namespace Crypto
