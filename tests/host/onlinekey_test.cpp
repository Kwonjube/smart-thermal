// onlinekey_test.cpp - the unit's online identity after the move to PSA
// Crypto (v0.27.0-s4). A key made by the old mbedtls_ecp code (what every
// unit in use has saved) must give the same public key, and signatures the
// old code - and the relay's WebCrypto - accept. Built by onlinekey_test.sh.
#include <stdio.h>
#include <string.h>
#include <mbedtls/ecp.h>
#include <mbedtls/ecdsa.h>
#include <mbedtls/sha256.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include "../../SmartThermal/src/online/OnlineKey.h"

static int fails = 0;
static void check(bool ok, const char* m) { printf("%s %s\n", ok ? "PASS" : "FAIL", m); if (!ok) fails++; }

int main() {
  mbedtls_entropy_context ent; mbedtls_ctr_drbg_context drbg;
  mbedtls_entropy_init(&ent); mbedtls_ctr_drbg_init(&drbg);
  mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &ent, nullptr, 0);
  for (int round = 0; round < 20; round++) {
    // An identity key as the old firmware made it.
    mbedtls_ecp_group g; mbedtls_mpi k; mbedtls_ecp_point q;
    mbedtls_ecp_group_init(&g); mbedtls_mpi_init(&k); mbedtls_ecp_point_init(&q);
    mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_SECP256R1);
    mbedtls_ecp_gen_keypair(&g, &k, &q, mbedtls_ctr_drbg_random, &drbg);
    uint8_t d[32], oldPub[65]; size_t olen = 0;
    mbedtls_mpi_write_binary(&k, d, 32);
    mbedtls_ecp_point_write_binary(&g, &q, MBEDTLS_ECP_PF_UNCOMPRESSED, &olen, oldPub, 65);
    uint8_t pub[65];
    const bool same = OnlineKey::publicKey(d, pub) && memcmp(pub, oldPub, 65) == 0;
    // A signature by the new code, checked by the old.
    const char* msg = "challenge:4f1c2a9b:printer-kitchen";
    uint8_t sig[64], h[32];
    const bool signedOk = OnlineKey::sign(d, msg, sig);
    mbedtls_sha256_ret((const unsigned char*)msg, strlen(msg), h, 0);
    mbedtls_mpi r, s; mbedtls_mpi_init(&r); mbedtls_mpi_init(&s);
    mbedtls_mpi_read_binary(&r, sig, 32); mbedtls_mpi_read_binary(&s, sig + 32, 32);
    const bool verified = signedOk && mbedtls_ecdsa_verify(&g, h, 32, &q, &r, &s) == 0;
    if (round == 0 || !same || !verified) {
      check(same, "an old key gives the same public key");
      check(verified, "a new signature verifies with the old code");
    }
    mbedtls_mpi_free(&r); mbedtls_mpi_free(&s);
    mbedtls_ecp_group_free(&g); mbedtls_mpi_free(&k); mbedtls_ecp_point_free(&q);
  }
  // A fresh key from the new code: well-formed and usable.
  uint8_t d[32], pub[65], sig[64];
  check(OnlineKey::generate(d) && OnlineKey::publicKey(d, pub) && pub[0] == 4 &&
        OnlineKey::sign(d, "x", sig), "a new key is made, has a public key and signs");
  char hex[65]; OnlineKey::sha256hex("abc", hex);
  check(!strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), "sha256hex(abc)");
  printf(fails ? "%d FAILED\n" : "ALL PASS (20 old keys)\n", fails);
  return fails ? 1 : 0;
}
