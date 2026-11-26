// ProUpdate.cpp - signed updates over Wi-Fi (SmartThermal Pro). See ProUpdate.h.
#include "ProUpdate.h"
#if PRO_BUILD

#include <esp_ota_ops.h>
#include <esp_partition.h>
#include "../core/Crypto.h"
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include "UpdateCheck.h"
#include "UpdateKey.h"
#include "../queue/PrintQueue.h"
#include "../core/Log.h"

// The Arduino core marks a freshly installed firmware good straight away
// unless this says otherwise. We confirm it ourselves after 90 seconds of
// running, so a version that crashes or hangs early is undone by the
// bootloader (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE is on in the S3 core).
extern "C" bool verifyRollbackLater() { return true; }

namespace {

const uint32_t CONFIRM_AFTER_MS = 90UL * 1000UL;
const uint32_t FIRST_CHECK_MS   = 3UL * 60UL * 1000UL;
const uint32_t CHECK_EVERY_MS   = 24UL * 60UL * 60UL * 1000UL;

enum class St : uint8_t { Idle, Checking, Downloading, Installed, Failed };
const char* const ST_NAME[] = { "idle", "checking", "downloading", "installed", "failed" };

PrintQueue*       g_q = nullptr;
SemaphoreHandle_t g_busy = nullptr;        // one update at a time
volatile St       g_st = St::Idle;
char              g_avail[17] = "";        // newer version on the website
char              g_file[64]  = "";        // its .stu name (from latest.json)
char              g_err[72]   = "";
char              g_newVer[17] = "";       // installed, waiting to restart
volatile uint32_t g_got = 0, g_total = 0;
bool              g_checked = false;
uint32_t          g_lastCheckMs = 0;
time_t            g_lastCheckEpoch = 0;
bool              g_pendingVerify = false; // running a new version, not yet confirmed
bool              g_rolledBack = false;
uint32_t          g_installedMs = 0;
uint32_t          g_bootMs = 0;          // millis() at begin(): timings count from here

void setErr(const char* e) { strlcpy(g_err, e, sizeof(g_err)); }

// The .stu stream: header (checked first), then the firmware into the
// spare app slot while its SHA-256 is computed.
struct Sink {
  uint8_t  hdr[UpdateCheck::HEADER];
  size_t   hdrGot = 0;
  UpdateCheck::Header h{};
  const esp_partition_t* part = nullptr;
  esp_ota_handle_t ota = 0;
  bool     otaOpen = false;
  Crypto::Sha256 sha;
  uint32_t fwGot = 0;
  char     err[72] = "";

  void fail(const char* e) { strlcpy(err, e, sizeof(err)); }
  bool begin() {
    hdrGot = 0; fwGot = 0; otaOpen = false; err[0] = 0;
    part = esp_ota_get_next_update_partition(nullptr);
    if (!part) { fail("no spare app slot (wrong partition table?)"); return false; }
    return true;
  }
  bool feed(const uint8_t* d, size_t n) {
    while (n && hdrGot < UpdateCheck::HEADER) {
      hdr[hdrGot++] = *d++; n--;
      if (hdrGot == UpdateCheck::HEADER) {
        const char* bad = UpdateCheck::checkHeader(hdr, UPDATE_PUBKEY, FIRMWARE_VERSION,
                                                   "esp32s3", part->size, h);
        if (bad) { fail(bad); return false; }
        if (esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &ota) != ESP_OK) {
          fail("could not open the spare app slot"); return false;
        }
        otaOpen = true;
        if (!sha.begin()) { fail("could not start the hash"); return false; }
        g_total = h.fwLen;
        Log.printf("[update] %s is signed with this unit's key and newer: writing to %s\n",
                   h.version, part->label);
      }
    }
    if (!n) return true;
    if (fwGot + n > h.fwLen) { fail("more data than the file says"); return false; }
    if (!sha.update(d, n)) { fail("hash failed"); return false; }
    if (esp_ota_write(ota, d, n) != ESP_OK) { fail("writing to flash failed"); return false; }
    fwGot += n;
    g_got = fwGot;
    return true;
  }
  bool end() {
    if (hdrGot < UpdateCheck::HEADER) { fail("not a SmartThermal update file"); return false; }
    if (fwGot != h.fwLen) { fail("the file was cut short"); return false; }
    uint8_t hash[32];
    if (!sha.finish(hash) || memcmp(hash, h.sha256, 32) != 0) { fail("the firmware is damaged (hash does not match)"); return false; }
    const esp_err_t e = esp_ota_end(ota);
    otaOpen = false;
    if (e != ESP_OK) { fail(e == ESP_ERR_OTA_VALIDATE_FAILED ? "not a valid firmware image" : "could not finish writing"); return false; }
    if (esp_ota_set_boot_partition(part) != ESP_OK) { fail("could not switch to the new version"); return false; }
    return true;
  }
  void abort() {
    if (otaOpen) { esp_ota_abort(ota); otaOpen = false; }
    sha.abort();
  }
};
Sink g_sink;

bool claim(String& err) {
  if (!UpdateCheck::keyPresent(UPDATE_PUBKEY)) { err = "this firmware has no update key (see docs/UPDATES.md)"; return false; }
  if (g_st == St::Installed) { err = "an update is installed and waiting to restart"; return false; }
  if (!g_busy || xSemaphoreTake(g_busy, 0) != pdTRUE) { err = "an update is already in progress"; return false; }
  return true;
}

void installed() {
  strlcpy(g_newVer, g_sink.h.version, sizeof(g_newVer));
  g_installedMs = millis();
  g_avail[0] = 0;
  g_st = St::Installed;
  Log.printf("[update] %s installed; restarting when nothing is printing or waiting\n", g_newVer);
  Log.save(true);
  // g_busy stays taken: nothing else is installed before the restart.
}

void failed(const char* why) {
  g_sink.abort();
  setErr(why);
  g_st = St::Failed;
  Log.printf("[update] not installed: %s\n", why);
  xSemaphoreGive(g_busy);
}

// The address next to latest.json, for the .stu it names.
String sibling(const char* file) {
  String u = UPDATE_URL;
  return u.substring(0, u.lastIndexOf('/') + 1) + file;
}

bool fileNameOk(const char* f) {
  const size_t n = strlen(f);
  if (n < 5 || n > 60 || strcmp(f + n - 4, ".stu")) return false;
  for (size_t i = 0; i < n; i++)
    if (!isalnum((unsigned char)f[i]) && f[i] != '.' && f[i] != '-' && f[i] != '_') return false;
  return true;
}

void checkTask(void*) {
  NetworkClientSecure c;
  c.useBuiltinCACertBundle();
  HTTPClient http;
  http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  String err;
  if (!http.begin(c, UPDATE_URL)) err = "could not reach the website";
  else {
    const int code = http.GET();
    if (code != 200) err = "the website answered " + String(code);
    else {
      JsonDocument d;
      if (deserializeJson(d, http.getString())) err = "latest.json is not readable";
      else if (strcmp(d["product"] | "", "smartthermal-pro") != 0) err = "latest.json is for another product";
      else {
        const char* v = d["version"] | "";
        const char* f = d["file"] | "";
        if (!*v || strlen(v) > 16 || !fileNameOk(f)) err = "latest.json is incomplete";
        else if (UpdateCheck::compareVersions(v, FIRMWARE_VERSION) > 0) {
          strlcpy(g_avail, v, sizeof(g_avail)); strlcpy(g_file, f, sizeof(g_file));
          Log.printf("[update] %s is available (running %s)\n", v, FIRMWARE_VERSION);
        } else g_avail[0] = 0;
      }
    }
    http.end();
  }
  g_lastCheckMs = millis(); g_lastCheckEpoch = time(nullptr); g_checked = true;
  if (err.length()) { setErr(err.c_str()); g_st = St::Failed; Log.printf("[update] check: %s\n", err.c_str()); }
  else { g_err[0] = 0; g_st = St::Idle; }
  xSemaphoreGive(g_busy);
  vTaskDelete(nullptr);
}

void installTask(void*) {
  NetworkClientSecure c;
  c.useBuiltinCACertBundle();
  HTTPClient http;
  http.setTimeout(20000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  const String url = sibling(g_file);
  Log.printf("[update] downloading %s\n", url.c_str());
  if (!g_sink.begin()) { failed(g_sink.err); vTaskDelete(nullptr); return; }
  if (!http.begin(c, url)) { failed("could not reach the website"); vTaskDelete(nullptr); return; }
  const int code = http.GET();
  if (code != 200) { http.end(); failed(("the website answered " + String(code)).c_str()); vTaskDelete(nullptr); return; }
  NetworkClient* s = http.getStreamPtr();
  int left = http.getSize();                       // -1 when unknown
  uint8_t* buf = static_cast<uint8_t*>(malloc(4096));
  bool ok = buf != nullptr;
  uint32_t idle = millis();
  while (ok && (left > 0 || left == -1) && (http.connected() || s->available())) {
    const int a = s->available();
    if (a <= 0) {
      if (millis() - idle > 20000) { g_sink.fail("the download stalled"); ok = false; break; }
      vTaskDelay(pdMS_TO_TICKS(5)); continue;
    }
    const int n = s->read(buf, a > 4096 ? 4096 : a);
    if (n <= 0) continue;
    idle = millis();
    if (!g_sink.feed(buf, n)) { ok = false; break; }
    if (left > 0) left -= n;
  }
  free(buf);
  http.end();
  if (ok && g_sink.end()) installed();
  else failed(g_sink.err[0] ? g_sink.err : "the download failed");
  vTaskDelete(nullptr);
}

}  // namespace

namespace ProUpdate {

void begin(PrintQueue& queue) {
  g_q = &queue;
  g_bootMs = millis();
  g_busy = xSemaphoreCreateMutex();
  const esp_partition_t* run = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    g_pendingVerify = true;
    Log.printf("[update] running new version %s from %s: confirmed after 90 s if all is well\n",
               FIRMWARE_VERSION, run->label);
  }
  if (esp_ota_get_last_invalid_partition()) {
    g_rolledBack = true;
    Log.println("[update] an earlier update did not start properly and was undone");
  }
  if (!UpdateCheck::keyPresent(UPDATE_PUBKEY))
    Log.println("[update] no update key in this firmware: updates over Wi-Fi are off (docs/UPDATES.md)");
}

void loop(bool online) {
  const uint32_t up = millis() - g_bootMs;
  if (g_pendingVerify && up > CONFIRM_AFTER_MS) {
    g_pendingVerify = false;
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK)
      Log.printf("[update] version %s confirmed\n", FIRMWARE_VERSION);
  }
  // A few minutes after start, then daily, while on Wi-Fi.
  if (online && g_st != St::Checking && g_st != St::Downloading && g_st != St::Installed
      && UpdateCheck::keyPresent(UPDATE_PUBKEY)
      && ((!g_checked && up > FIRST_CHECK_MS)
          || (g_checked && millis() - g_lastCheckMs > CHECK_EVERY_MS))) {
    String e;
    if (!checkNow(e)) { g_checked = true; g_lastCheckMs = millis(); }
  }
  // Restart into the new version once nothing is printing or waiting: a
  // restart would lose what is held in PSRAM.
  if (g_st == St::Installed && g_q && millis() - g_installedMs > 3000) {
    PrintQueue::WaitInfo w; uint8_t state = 0;
    if (g_q->pending() == 0 && !g_q->busy() && !g_q->currentJob(w, state)) {
      Log.printf("[update] restarting into %s\n", g_newVer);
      Log.save(true);
      delay(300);
      ESP.restart();
    }
  }
}

bool uploadStart(String& err) {
  if (!claim(err)) return false;
  g_st = St::Downloading; g_got = 0; g_total = 0; g_err[0] = 0;
  if (!g_sink.begin()) { err = g_sink.err; failed(g_sink.err); return false; }
  return true;
}

bool uploadData(const uint8_t* d, size_t n, String& err) {
  if (g_st != St::Downloading) { err = g_err; return false; }
  if (!g_sink.feed(d, n)) { err = g_sink.err; failed(g_sink.err); return false; }
  return true;
}

bool uploadEnd(String& err) {
  if (g_st != St::Downloading) { err = g_err[0] ? g_err : "nothing was sent"; return false; }
  if (!g_sink.end()) { err = g_sink.err; failed(g_sink.err); return false; }
  installed();
  return true;
}

void uploadAbort() {
  if (g_st == St::Downloading) failed("the upload was interrupted");
}

bool checkNow(String& err) {
  if (!UpdateCheck::keyPresent(UPDATE_PUBKEY)) { err = "this firmware has no update key (see docs/UPDATES.md)"; return false; }
  if (WiFi.status() != WL_CONNECTED) { err = "not on Wi-Fi"; return false; }
  if (!g_busy || xSemaphoreTake(g_busy, 0) != pdTRUE) { err = "an update is already in progress"; return false; }
  g_st = St::Checking;
  if (xTaskCreatePinnedToCore(checkTask, "updchk", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    g_st = St::Failed; setErr("no memory to check"); xSemaphoreGive(g_busy);
    err = g_err; return false;
  }
  return true;
}

bool installNow(String& err) {
  if (!g_avail[0]) { err = "no update to install - check first"; return false; }
  if (!claim(err)) return false;
  g_st = St::Downloading; g_got = 0; g_total = 0; g_err[0] = 0;
  if (xTaskCreatePinnedToCore(installTask, "updget", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    failed("no memory to download"); err = g_err; return false;
  }
  return true;
}

void status(JsonObject o) {
  o["version"]   = FIRMWARE_VERSION;
  o["key"]       = UpdateCheck::keyPresent(UPDATE_PUBKEY);
  o["state"]     = ST_NAME[static_cast<uint8_t>(g_st)];
  if (g_avail[0])  o["available"] = g_avail;
  if (g_err[0])    o["error"]     = g_err;
  if (g_newVer[0]) o["installed"] = g_newVer;
  if (g_total)     o["progress"]  = (uint32_t)((uint64_t)g_got * 100 / g_total);
  if (g_lastCheckEpoch > 1600000000) o["lastCheck"] = (uint32_t)g_lastCheckEpoch;
  o["confirming"] = g_pendingVerify;
  o["rolledBack"] = g_rolledBack;
  const esp_partition_t* run = esp_ota_get_running_partition();
  if (run) o["slot"] = run->label;
  o["source"] = UPDATE_URL;
}

const char* available() { return g_avail; }

}  // namespace ProUpdate
#endif  // PRO_BUILD
