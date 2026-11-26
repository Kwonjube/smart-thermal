// ProUpdate.h - signed updates over Wi-Fi (SmartThermal Pro, v0.27.0-s3).
//
// Two ways in, one check (UpdateCheck.h):
//   * Upload a .stu file in Settings > Updates (home network only:
//     POST /api/system/update, which the relay and the unit both refuse
//     from online).
//   * The unit checks UPDATE_URL (latest.json on the owner's website) a few
//     minutes after start and then daily; the home page then offers
//     "Update available - Install". Install downloads the .stu.
//
// Either way the header's signature is checked against UpdateKey.h BEFORE
// anything is written; the firmware goes into the spare app slot while its
// SHA-256 is computed; only if the hash matches and the image is valid does
// the unit switch slots. It restarts when the printer is idle. The new
// firmware must then run 90 seconds before it is marked good; if it
// crashes or hangs before that, the bootloader goes back to the old one.
//
// Compiled into Pro builds only; on the original unit every call is empty.

#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "../core/Config.h"

class PrintQueue;

namespace ProUpdate {
#if PRO_BUILD
  void begin(PrintQueue& queue);     // setup(): rollback bookkeeping
  void loop(bool online);            // loop(): confirm, daily check, restart when idle

  // Upload, fed by WebApi's multipart handler (one at a time).
  bool uploadStart(String& err);
  bool uploadData(const uint8_t* d, size_t n, String& err);
  bool uploadEnd(String& err);       // true: installed, restart pending
  void uploadAbort();

  bool checkNow(String& err);        // starts a check in the background
  bool installNow(String& err);      // downloads and installs what was found
  void status(JsonObject o);         // GET /api/system/update
  const char* available();           // newer version on the website, or ""
#else
  inline void begin(PrintQueue&) {}
  inline void loop(bool) {}
#endif
}
