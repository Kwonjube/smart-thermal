#include "../core/Log.h"
#include "Transport.h"

void Transport::fail(const char* why) {
  _failed = true;
  strlcpy(_error, why ? why : "transport error", sizeof(_error));
  Log.printf("[tx] FAILED: %s (after %lu bytes)\n",
                _error, (unsigned long)_txBytes);
}

bool Transport::writeAll(const uint8_t* data, size_t len) {
  // Once a write has failed the stream is desynchronised. Sending more
  // would print garbage, so every later call is refused until clearError().
  //
  // Refused bytes still count as shortfall: the printer declared a length
  // in its raster header and is waiting for every one of them, including
  // the ones we never got to attempt.
  if (_failed) { _shortfall += len; return false; }
  if (!data || len == 0) return true;

  if (_trace) {
    char hex[TRACE_PREFIX * 3 + 1] = {0};
    const size_t show = len < TRACE_PREFIX ? len : TRACE_PREFIX;
    for (size_t i = 0; i < show; i++) sprintf(hex + i * 3, "%02X ", data[i]);
    Log.printf("[tx] %u bytes: %s%s\n",
                  (unsigned)len, hex, len > show ? "..." : "");
  }

  if (_rateEpochMs == 0) beginRateWindow();

  size_t   sent  = 0;
  uint32_t moved = millis();

  while (sent < len) {
    if (!isOpen()) {
      noteStall(false);
      fail("connection dropped");
      _shortfall += (len - sent) + unacked();
      return false;
    }

    // Hand the whole remaining buffer to the transport. Capping each write
    // turns one 72 KB image into ~50 separate TCP segments, and with NoDelay
    // set that roughly HALVES throughput on this hardware (measured 100 KB/s
    // against 36-41 KB/s); the printer consumes about 45 KB/s while printing.
    const size_t n = write(data + sent, len - sent);

    if (n > 0) {
      sent  += n;
      moved  = millis();
      noteStall(false);
      _rateBytes += n;
    } else {
      // A zero-length write means the socket buffer is full, which is
      // normal under backpressure — the printer is simply slower than the
      // network. Only give up if nothing moves at all for the timeout.
      if (millis() - moved > _writeTimeoutMs) {
        noteStall(false);
        fail("write timeout");
        _shortfall += (len - sent) + unacked();   // closed next: lost too
        return false;
      }
      // Buffer-full waits of a few ms are normal backpressure, not a stall.
      if (millis() - moved > 1000) noteStall(true);
      delay(2);
    }
  }

  noteStall(false);
  _txBytes += len;
  return true;
}

// ----------------------------------------------------------------------
// Reading
// ----------------------------------------------------------------------

void Transport::discardInput() {
  // Bounded, so a printer streaming something unexpected cannot hold the
  // printer task here forever.
  for (uint16_t n = 0; n < 512 && available() > 0; n++) readRaw();
}

bool Transport::readByte(uint8_t& out, uint32_t timeoutMs) {
  const uint32_t start = millis();
  for (;;) {
    // Checked before isOpen(): a socket the printer has just closed can
    // still hold the reply it sent on the way out.
    if (available() > 0) {
      const int b = readRaw();
      if (b >= 0) { out = static_cast<uint8_t>(b); return true; }
    }
    if (!isOpen())                     return false;
    if (millis() - start >= timeoutMs) return false;
    delay(2);
  }
}
