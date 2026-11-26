// UpdateCheck.h - checks a signed update file's header (SmartThermal Pro,
// v0.27.0-s3). Plain C++ and PSA Crypto only, so tests/host/update_test.cpp
// runs the very same code on a PC against files made by
// tools/sign_update.js.
//
// A signed update (.stu) is a 132-byte header followed by the firmware:
//
//   offset size
//        0    8  magic "STUPDT01"
//        8   16  version, ASCII, NUL-padded ("0.27.1")
//       24    8  target chip, ASCII, NUL-padded ("esp32s3")
//       32    4  firmware length, little-endian
//       36   32  SHA-256 of the firmware
//       68   64  ECDSA P-256 signature (r || s) over SHA-256 of bytes 0..67
//      132    -  the firmware (.bin from Arduino's "Export Compiled Binary")
//
// The signature covers the firmware's hash, so checking the header first
// refuses an unsigned or altered file before anything is written to flash;
// the firmware's own hash is checked again as it arrives.

#pragma once
#include <stdint.h>
#include <stddef.h>

namespace UpdateCheck {

static const size_t HEADER = 132;
static const size_t SIGNED = 68;      // bytes covered by the signature

struct Header {
  char     version[17];
  char     target[9];
  uint32_t fwLen;
  uint8_t  sha256[32];
};

// SHA-256 of a whole buffer.
bool sha256(const uint8_t* in, size_t len, uint8_t out[32]);

// True when the 65-byte key is a real uncompressed P-256 point (not the
// all-zero placeholder in a build made without the owner's key).
bool keyPresent(const uint8_t pub[65]);

// Compares versions like "0.27.0", "0.27.0-s3": numbers first; a release
// is newer than any "-sN" build of the same number. <0, 0 or >0.
int compareVersions(const char* a, const char* b);

// Checks magic, target, length, signature and that the version is newer
// than `current`. Returns nullptr when the header is good (and fills
// `out`), otherwise a short reason for the page.
const char* checkHeader(const uint8_t* hdr, const uint8_t pub[65],
                        const char* current, const char* target,
                        uint32_t maxLen, Header& out);

}  // namespace UpdateCheck
