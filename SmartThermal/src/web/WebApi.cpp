#include "../core/Mem.h"
#include <esp_memory_utils.h>
#include "WebApi.h"
#include "../core/Config.h"
#include "page/WebUI.h"
#include "page/WebUIImage.h"
#include "page/WebUITemplate.h"
#include "page/WebUIFuture.h"
#include "page/WebUIPro.h"
#include "../update/ProUpdate.h"
#include "../online/Online.h"
#include "../printer/RasterZ.h"
#include "LogPage.h"
#include "../queue/Alerts.h"
#include "../core/Feature.h"
#include <Preferences.h>
#include <nvs_flash.h>
#include "../lib/qrcode/stqr.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <time.h>

// Text jobs are buffered in RAM before queueing, so cap them. 8 KB is
// roughly 170 full lines of Font A text — far more than any receipt.
static const size_t MAX_TEXT_BYTES = 8192;
static const size_t MAX_RAW_BYTES  = 4096;

WebApi::WebApi(SettingsStore& settings, PrintQueue& queue, JobStore& store,
               Printer& printer, Transport& transport)
  : _settings(settings), _queue(queue), _store(store), _printer(printer),
    _transport(transport), _server(80) {}

void WebApi::begin(uint16_t port) {
  // Content-Type is not retained by default, and the text/plain shortcut
  // in handlePrintText depends on seeing it.
  // User-Agent is needed to label where a job came from; Content-Type for
  // the text/plain shortcut. Neither is retained by default.
  // X-Via-Relay marks a request that came in through the outside link
  // (v0.20): such requests may print and use drafts, but not Settings.
  const char* wanted[] = { "Content-Type", "User-Agent", "X-Via-Relay" };
  _server.collectHeaders(wanted, 3);

  routes();
  _server.begin(port);
}

void WebApi::loop() {
  _server.handleClient();

  // The photo that the online link made room for has printed (or failed):
  // give the next photo 10 s to arrive, then the link reconnects by itself.
  static uint32_t lastCheck = 0;
  if (_roomJob && millis() - lastCheck > 1000) {
    lastCheck = millis();
    StoredJob r;
    if (_store.get(_roomJob, r) &&
        (r.status == static_cast<uint8_t>(JobStatus::Done) ||
         r.status == static_cast<uint8_t>(JobStatus::Failed))) {
      Online::makeRoom(10000);
      _roomJob = 0;
    }
  }
}

// ----------------------------------------------------------------------
// Routing
// ----------------------------------------------------------------------

void WebApi::routes() {
  _server.on("/",                    HTTP_GET,  [this]{ handleIndex(); });

  _server.on("/api/printer/status",  HTTP_GET,  [this]{ handleStatus(); });
  itemRoutes();                       // drafts, saved, scheduled (v0.19)
  // Settings belong to the unit and are changed only from its own network
  // (v0.20). Preferences live in each browser and need nothing here.
  _server.on("/api/online",          HTTP_GET,  [this]{ if (localOnly()) handleOnline(); });
  _server.on("/api/online",          HTTP_POST, [this]{ if (localOnly()) handleOnline(); });
  _server.on("/api/online/newlink",  HTTP_POST, [this]{ if (localOnly()) { Online::newLink(); handleOnline(); } });
  _server.on("/api/online/newowner", HTTP_POST, [this]{ if (localOnly()) { Online::newOwnerCode(); handleOnline(); } });
  _server.on("/api/settings",        HTTP_GET,  [this]{ if (localOnly()) handleGetSettings(); });
  _server.on("/api/settings",        HTTP_POST, [this]{ if (localOnly()) handlePostSettings(); });
  _server.on("/api/print/text",      HTTP_POST, [this]{ handlePrintText(); });
  _server.on("/api/print/raster",    HTTP_POST,
             [this]{ handlePrintRaster(); },
             [this]{ handleRasterUpload(); });
  // Same handlers; the path tells them the body is compressed (v0.25).
  _server.on("/api/print/rasterz",   HTTP_POST,
             [this]{ handlePrintRaster(); },
             [this]{ handleRasterUpload(); });
  _server.on("/api/print/raw",       HTTP_POST, [this]{ if (localOnly()) handlePrintRaw(); });
#if PRO_BUILD
  // Waiting list (v0.27): home and online alike (not a Settings path).
  _server.on("/api/queue",           HTTP_GET,  [this]{ sendQueue(); });
  _server.on("/api/queue",           HTTP_POST, [this]{ handleQueuePost(); });
  // Signed updates (v0.27.0-s3): home network only, like all of /api/system.
  _server.on("/api/system/update",   HTTP_GET,  [this]{ if (localOnly()) sendUpdate(); });
  _server.on("/api/system/update",   HTTP_POST, [this]{ if (localOnly()) handleUpdateDone(); },
                                                [this]{ handleUpdateUpload(); });
  _server.on("/api/system/update/check", HTTP_POST, [this]{
    if (!localOnly()) return;
    String e; if (!ProUpdate::checkNow(e)) { sendError(409, e.c_str()); return; }
    sendUpdate(); });
  _server.on("/api/system/update/install", HTTP_POST, [this]{
    if (!localOnly()) return;
    String e; if (!ProUpdate::installNow(e)) { sendError(409, e.c_str()); return; }
    sendUpdate(); });
#endif
  _server.on("/api/jobs",            HTTP_GET,  [this]{ handleJobs(); });
  _server.on("/api/jobs/clear",      HTTP_POST, [this]{ if (localOnly()) handleJobsClear(); });
  _server.on("/api/system/reset",    HTTP_POST, [this]{ if (localOnly()) handleFactoryReset(); });
  _server.on("/api/system/reboot",   HTTP_POST, [this]{ if (localOnly()) handleReboot(); });
  // Storage (how full, clear) and QR codes.
  _server.on("/api/system/storage",  HTTP_GET,  [this]{ if (localOnly()) handleStorage(); });
  _server.on("/api/system/storage/clear", HTTP_POST, [this]{ if (localOnly()) handleClearStorage(); });
  _server.on("/api/qr.svg",          HTTP_GET,  [this]{ handleQr(); });
  _server.on("/log",     HTTP_GET, [this]{ if (localOnly()) _server.send_P(200, "text/html", LOG_PAGE); });
  _server.on("/log.txt", HTTP_GET, [this]{
    if (!localOnly()) return;
    if (_server.hasArg("saved")) sendSavedLog(); else sendLogText(_server); });

  // The features built in (src/features/) add their own.
  Features::routes(*this);

  // Browsers preflight any JSON POST from a different origin.
  _server.onNotFound([this]{
    if (_server.method() == HTTP_OPTIONS) { cors(); _server.send(204); }
    else handleNotFound();
  });
}

// ----------------------------------------------------------------------
// Handlers
// ----------------------------------------------------------------------

void WebApi::handleIndex() {
  // Sent in parts so the page can live in a few readable PROGMEM blocks
  // rather than one enormous literal. Chunked, because the total length is
  // not worth computing.
  cors();
  _server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  _server.send(200, "text/html", "");
  _server.sendContent_P(WEB_UI_HEAD);
  _server.sendContent_P(WEB_UI_TEMPLATE);
  _server.sendContent_P(WEB_UI_FUTURE);
  _server.sendContent_P(WEB_UI_IMAGE);
  _server.sendContent_P(WEB_UI_PRO);     // Pro parts and What's new (v0.27)
  for (Feature* f = Features::first(); f; f = f->next())
    if (f->page()) _server.sendContent_P(f->page());
  _server.sendContent_P(WEB_UI_TAIL);
  _server.sendContent("");
}

void WebApi::handleStatus() {
  const Settings& s = _settings.get();

  JsonDocument doc;
  doc["connected"]     = printerReachable();
  // Online visitors are not told the home network's addresses (v0.23.2).
  const bool away = viaRelay();
  if (!away) {
    doc["ip"]          = _transport.ip().toString();
    doc["port"]        = _transport.port();
  }
  // Cached text, never a live query: on the W5500 a live query is an SPI
  // transaction, and this runs on the web task.
  doc["link"]          = _transport.linkState();
  // Discovery state, for setup and error messages: searching the cable,
  // or no cable link at all (printer off or unplugged).
  doc["searching"]     = _queue.printerSearching();
  {
    const AlertText a = alertText(_queue.alert());
    JsonObject al = doc["alert"].to<JsonObject>();
    al["code"]    = a.code;
    al["message"] = a.message;
  }
  // Not an error: the head is resting before the next queued print.
  doc["restingMs"]     = _queue.restingMs();
  doc["linkDown"]      = _queue.printerLinkDown();

  JsonObject paper     = doc["paper"].to<JsonObject>();
  paper["name"]        = _printer.paper().name;
  paper["index"]       = s.paperIndex;
  paper["widthMM"]     = _printer.paper().widthMM;
  paper["printableDots"] = _printer.printableDots();
  paper["offsetDots"]  = _printer.originDots();
  paper["charsPerLine"] = _printer.charsPerLine();

  JsonObject q         = doc["queue"].to<JsonObject>();
  q["pending"]         = _queue.pending();
  q["busy"]            = _queue.busy();
  q["completed"]       = _queue.completed();
  q["failed"]          = _queue.failed();
  q["faults"]          = _queue.faults();

  // Thermal pacing. coolingMs is non-zero only while the printer is inside
  // the ~30 s window after a fault, when it answers nothing at all — the UI
  // shows it so a silent queue has a visible reason.
  JsonObject pace      = doc["pacing"].to<JsonObject>();
  pace["thermalLimit"] = _queue.thermalLimit();
  pace["coverage"]     = _queue.lastCoverage();
  pace["printMs"]      = _queue.lastPrintMs();
  pace["gapMs"]        = _queue.lastGapMs();
  pace["coolingMs"]    = _queue.coolingMs();

  char nowStr[24];
  const time_t tnow = time(nullptr);
  formatLocal(tnow > 1609459200 ? (uint32_t)tnow : 0, nowStr, sizeof(nowStr));

  JsonObject sys       = doc["system"].to<JsonObject>();
  sys["version"]       = FIRMWARE_VERSION;
  sys["built"]         = FIRMWARE_DATE;
  // SmartThermal Pro (v0.26.3). The page shows Pro features only when the
  // unit lists them here, so the same page serves both units and the relay
  // needs no change. "pro" is true only when the PSRAM is really there.
  JsonArray f = sys["features"].to<JsonArray>();
#if PRO_BUILD
  if (Mem::hasPsram()) {
    sys["pro"] = true;
    f.add("psram");
    f.add("bigimage");            // pieced uploads into PSRAM (v0.27)
    f.add("queue");               // the Waiting list (v0.27)
    f.add("names");               // visitors' names on online prints (v0.27.0-s3)
    sys["proMaxJob"] = PRO_MAX_JOB;
    f.add("update");              // signed updates (v0.27.0-s3)
    // A newer version on the owner's website: the home page offers it.
    if (!viaRelay() && ProUpdate::available()[0]) sys["update"] = ProUpdate::available();
    JsonObject ps = sys["psram"].to<JsonObject>();
    ps["total"] = Mem::psramTotal();
    ps["free"]  = Mem::psramFree8();
  }
#endif
  // The optional features built in (src/features/, Feature.h).
  for (Feature* x = Features::first(); x; x = x->next()) f.add(x->name());
  sys["localTime"]     = nowStr;
  sys["clockSet"]      = tnow > 1609459200;
  sys["historyStored"] = _store.count();
  itemCounts(doc["items"].to<JsonObject>());     // the Future box and Saved bar
  doc["local"] = !viaRelay();                    // Settings shown only when true
  {
    // Photo defaults, readable through the website too (v0.22): the photo
    // card used to read them from /api/settings, which is home-only.
    JsonObject im = doc["image"].to<JsonObject>();
    im["threshold"]  = s.defaultThreshold;  im["gamma"]    = s.defaultGamma;
    im["brightness"] = s.defaultBrightness; im["contrast"] = s.defaultContrast;
  }
  {
    JsonObject on = doc["online"].to<JsonObject>();
    on["state"] = Online::stateKey();
    on["text"]  = Online::stateText();
    on["paused"] = Online::paused();
#if PRO_BUILD
    on["names"]  = Online::config().names;   // visitors must give a name (v0.27.0-s3)
#endif
    if (!viaRelay()) on["url"] = Online::link();
  }
  sys["hostname"]      = s.hostname;
  if (!away) {
    sys["ip"]          = WiFi.localIP().toString();
    sys["rssi"]        = WiFi.RSSI();
  }
  sys["freeHeap"]      = Mem::free8();
  sys["largestBlock"]  = Mem::block8();
  // An image needs ONE contiguous allocation, so the largest free block —
  // not total free heap — is the real ceiling. Reported with a margin so
  // the browser can warn before the upload fails.
  {
    const size_t block = Mem::block8();
    // Online, the secure link to the website needs room of its own while a
    // photo arrives, so the margin is larger (v0.23.1).
    const size_t margin = (viaRelay() ? 24 : 12) * 1024;
    size_t usable = block > margin ? block - margin : 0;
    if (usable > MAX_RASTER_BYTES) usable = MAX_RASTER_BYTES;
    sys["maxImageBytes"] = usable;
  }
  sys["rasterz"]       = true;          // the page may send compressed images
  sys["photoRoom"]     = photoRoom();   // what one image may hold now (v0.25)
  sys["debug"]         = _queue.debug();
  sys["uptimeSec"]     = millis() / 1000;

  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

void WebApi::handleGetSettings() {
  const Settings& s = _settings.get();

  JsonDocument doc;
  doc["hostname"]      = s.hostname;
  doc["wifiSsid"]      = s.wifiSsid;
  // Deliberately never returned. The UI shows a blank field; an empty
  // value on POST means "leave unchanged".
  doc["wifiPassSet"]   = strlen(s.wifiPass) > 0;
  doc["printerIp"]     = s.printerAddress().toString();
  doc["printerPort"]   = s.printerPort;
  doc["paperIndex"]    = s.paperIndex;
  doc["autoCut"]       = s.autoCut;
  doc["feedBeforeCut"] = s.feedBeforeCut;
  doc["dither"]        = ditherName(s.defaultDither);
  doc["debug"]         = s.debugMode;
  doc["threshold"]     = s.defaultThreshold;
  doc["gamma"]         = s.defaultGamma;
  doc["brightness"]    = s.defaultBrightness;
  doc["contrast"]      = s.defaultContrast;

  JsonArray papers = doc["papers"].to<JsonArray>();
  for (uint8_t i = 0; i < Papers::COUNT; i++) {
    JsonObject p = papers.add<JsonObject>();
    p["index"]         = i;
    p["name"]          = Papers::TABLE[i]->name;
    p["widthMM"]       = Papers::TABLE[i]->widthMM;
    p["printableDots"] = Papers::TABLE[i]->printableDots;
  }

  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

// Applied by the printer task between jobs — see PrintQueue::requestReconfig.
struct ReconfigCtx {
  Printer*      printer;
  PrintQueue*   queue;
  Transport*    transport;
  uint8_t       paperIndex;
  IPAddress     ip;
  uint16_t      port;
  bool          autoCut;
  uint8_t       feedBeforeCut;
};
static ReconfigCtx g_reconfig;

static void applySettingsOnPrinterTask(void* ctx) {
  ReconfigCtx* c = static_cast<ReconfigCtx*>(ctx);
  c->printer->setPaper(Papers::byIndex(c->paperIndex));
  c->printer->setAutoCut(c->autoCut);
  c->printer->setFeedBeforeCut(c->feedBeforeCut);
  c->transport->setTarget(c->ip, c->port);
}

void WebApi::handlePostSettings() {
  const String raw = body();
  if (raw.isEmpty()) { sendError(400, "empty body"); return; }

  JsonDocument doc;
  if (deserializeJson(doc, raw)) { sendError(400, "invalid json"); return; }

  Settings& s = _settings.get();

  if (doc["hostname"].is<const char*>())
    strlcpy(s.hostname, doc["hostname"], sizeof(s.hostname));
  if (doc["wifiSsid"].is<const char*>())
    strlcpy(s.wifiSsid, doc["wifiSsid"], sizeof(s.wifiSsid));

  // An empty or absent password means "keep the stored one".
  if (doc["wifiPass"].is<const char*>()) {
    const char* p = doc["wifiPass"];
    if (p && *p) strlcpy(s.wifiPass, p, sizeof(s.wifiPass));
  }

  if (doc["printerIp"].is<const char*>()) {
    IPAddress ip;
    if (!ip.fromString(doc["printerIp"].as<const char*>())) {
      sendError(400, "invalid printerIp"); return;
    }
    for (uint8_t i = 0; i < 4; i++) s.printerIp[i] = ip[i];
  }

  if (doc["printerPort"].is<uint16_t>()) s.printerPort = doc["printerPort"];

  if (doc["paperIndex"].is<uint8_t>()) {
    const uint8_t idx = doc["paperIndex"];
    if (idx >= Papers::COUNT) { sendError(400, "invalid paperIndex"); return; }
    s.paperIndex = idx;
  }

  if (doc["autoCut"].is<bool>())          s.autoCut       = doc["autoCut"];
  if (doc["feedBeforeCut"].is<uint8_t>()) s.feedBeforeCut = doc["feedBeforeCut"];
  if (doc["threshold"].is<uint8_t>())     s.defaultThreshold = doc["threshold"];
  if (doc["gamma"].is<uint8_t>())         s.defaultGamma  = doc["gamma"];
  if (doc["brightness"].is<int8_t>())     s.defaultBrightness = doc["brightness"];
  if (doc["contrast"].is<int8_t>())       s.defaultContrast = doc["contrast"];

  // Dither arrives as a NAME, never an index. Indices drifted once already
  // when the ordering changed and a stored 1 silently became a different
  // algorithm; see the DitherMode comment in Settings.h.
  if (doc["dither"].is<const char*>())
    s.defaultDither = ditherIndex(doc["dither"]);

  // thermalLimit is no longer a setting (v0.9.4): pacing comes from the
  // fixed table in PrintQueue.cpp. A value sent by an old page is ignored.

  if (doc["debug"].is<bool>()) {
    s.debugMode = doc["debug"];
    // A plain bool, safe to apply immediately — unlike the paper and target
    // changes, which must wait for a gap between jobs.
    _queue.setDebug(s.debugMode);
  }

  if (!_settings.save()) { sendError(500, "nvs write failed"); return; }

  // Hand the printer-affecting parts to the printer task.
  g_reconfig = { &_printer, &_queue, &_transport, s.paperIndex,
                 s.printerAddress(), s.printerPort,
                 s.autoCut, s.feedBeforeCut };
  _queue.requestReconfig(applySettingsOnPrinterTask, &g_reconfig);

  JsonDocument res;
  res["saved"]          = true;
  res["rebootRequired"] = _settings.rebootRequired();

  String out;
  serializeJson(res, out);
  sendJson(200, out);
}

void WebApi::handlePrintText() {
  if (pausedOnline()) return;
  String text;
  uint8_t align = 0, scale = 1, font = 0;
  bool    bold  = false, cut = true;

  const String ctype = _server.hasHeader("Content-Type")
                     ? _server.header("Content-Type") : String();

  if (ctype.startsWith("text/plain")) {
    // Convenience path for shell scripts:
    //   curl -X POST --data-binary @note.txt http://receipt.local/api/print/text
    text = body();
  } else {
    const String raw = body();
    if (raw.isEmpty()) { sendError(400, "empty body"); return; }

    JsonDocument doc;
    if (deserializeJson(doc, raw)) { sendError(400, "invalid json"); return; }

    if (!doc["text"].is<const char*>()) { sendError(400, "missing text"); return; }
    text = doc["text"].as<const char*>();

    if (doc["align"].is<const char*>()) align = parseAlign(doc["align"]);
    else if (doc["align"].is<uint8_t>()) align = doc["align"];

    if (doc["size"].is<uint8_t>()) scale = doc["size"];
    // "b" selects the smaller Font B cell; anything else is Font A.
    if (doc["font"].is<const char*>())
      font = (tolower(doc["font"].as<const char*>()[0]) == 'b') ? 1 : 0;
    if (doc["bold"].is<bool>())    bold  = doc["bold"];
    if (doc["cut"].is<bool>())     cut   = doc["cut"];
  }

  // An empty body with cut=true is a legitimate "feed and cut" request,
  // which is how the UI's cut button works.
  if (text.isEmpty() && !cut)         { sendError(400, "empty text"); return; }
  if (text.length() > MAX_TEXT_BYTES) { sendError(413, "text too long"); return; }

  char label[24];
  const JobSource src = requestSource(label, sizeof(label));

  const uint32_t id = _queue.submitText(text, src, align, scale, bold, cut, font);
  if (!id) { sendError(503, "queue full"); return; }

  sendJobAccepted(id);
}

void WebApi::resetRasterUpload() {
  free(_rasterBuf);
  _rasterBuf   = nullptr;
  for (uint8_t i = 0; i < _rasterPieces.count; i++) Mem::release(_rasterPieces.buf[i]);
  _rasterPieces = RasterPieces{};
  _rasterLen   = 0;
  _rasterCap   = 0;
  _rasterWidth = 0;
  _rasterRows  = 0;
  _rasterCoverage = 0;
  _rasterFail  = false;
  _rasterError[0] = 0;
  _rasterZ = false;
  _rasterZBytes = 0;
  _rasterCode = 400;
#if PRO_BUILD
  _proSlot = -1;                 // the slot itself lives on for the next piece
#endif
}

// Runs repeatedly as the multipart body streams in. Geometry comes from the
// query string rather than form fields, so it is known before the first
// byte of pixel data arrives and the buffer can be sized exactly once.
void WebApi::handleRasterUpload() {
  HTTPUpload& up = _server.upload();

  if (up.status == UPLOAD_FILE_START) {
    resetRasterUpload();

    _rasterWidth = strtoul(_server.arg("width").c_str(), nullptr, 10);
    _rasterRows  = strtoul(_server.arg("rows").c_str(),  nullptr, 10);

    // Percentage of black dots, counted by the browser while it packed the
    // buffer. It decides how long the printer rests afterwards. Absent or
    // zero is not an error — the printer task counts the bits itself — but
    // sending it saves the ESP32 a pass over 72 KB.
    if (_server.hasArg("coverage")) {
      const unsigned long c = strtoul(_server.arg("coverage").c_str(), nullptr, 10);
      _rasterCoverage = c > 100 ? 100 : static_cast<uint8_t>(c);
    }

    if (!_rasterWidth || !_rasterRows) {
      _rasterFail = true;
      strlcpy(_rasterError, "missing width or rows", sizeof(_rasterError));
      return;
    }
    if (_rasterWidth > _printer.printableDots()) {
      _rasterFail = true;
      strlcpy(_rasterError, "wider than loaded paper", sizeof(_rasterError));
      return;
    }
    if (_rasterWidth % 8) {
      _rasterFail = true;
      strlcpy(_rasterError, "width must be a multiple of 8", sizeof(_rasterError));
      return;
    }

    size_t need = static_cast<size_t>(_rasterWidth / 8) * _rasterRows;
#if PRO_BUILD
    // Pro: an image sent in pieces into PSRAM (?u=). See WebApi.h.
    if (_server.hasArg("u") && _server.uri() == "/api/print/raster") { proUpStart(need); return; }
#endif
    _rasterZ = _server.uri() == "/api/print/rasterz";
    // A compressed image is never held decoded, so it may be far longer:
    // only its compressed bytes need memory.
    const size_t rawCap = _rasterZ ? MAX_RASTERZ_RAW : MAX_RASTER_BYTES;
    if (need > rawCap) {
      _rasterFail = true;
      strlcpy(_rasterError, "image too tall", sizeof(_rasterError));
      return;
    }
    // Compressed: the page says how many compressed bytes follow (z=). Only
    // those are held; the decoded size is checked before the job is queued.
    if (_rasterZ) {
      _rasterZBytes = strtoul(_server.arg("z").c_str(), nullptr, 10);
      if (!_rasterZBytes || _rasterZBytes > need + need / 8 + 64 || _rasterZBytes > MAX_RASTERZ_BYTES) {
        _rasterFail = true;
        strlcpy(_rasterError, "bad compressed size", sizeof(_rasterError));
        return;
      }
      need = _rasterZBytes;
    }

    // Where the image waits (v0.24.11): the spare IRAM if it fits there
    // alone; else one ordinary block, as in v0.18, if that leaves room for
    // everything else; else IRAM plus ordinary pieces. Printed the same way
    // whichever it is.
    if (!allocRaster(need)) {
      _rasterFail = true;
      // v0.24.7: on the home network, close the online link to free the
      // ~40-50 KB it holds. The page retries in 3 s and then fits.
      const bool room = !viaRelay() && Online::config().en;
      if (room && !Online::makingRoom()) {
        Log.printf("[raster] %u KB photo: no room (%uK free, %uK block) - "
                   "closing the online link for it\n", (unsigned)(need / 1024),
                   (unsigned)(Mem::free8() / 1024),
                   (unsigned)(Mem::block8() / 1024));
      }
      if (room) Online::makeRoom(60000);
      if (room)
        strlcpy(_rasterError, "out of memory - making room", sizeof(_rasterError));
      else
        snprintf(_rasterError, sizeof(_rasterError),
                 "out of memory (%uK free, iram %uK)",
                 (unsigned)(Mem::free8() / 1024),
                 (unsigned)(Mem::iramFree() / 1024));
      return;
    }
    _rasterCap = need;

  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (_rasterFail) return;
#if PRO_BUILD
    if (_proSlot >= 0) { proUpWrite(up.buf, up.currentSize); return; }
#endif
    if (!_rasterBuf && !_rasterPieces.count) return;

    if (_rasterLen + up.currentSize > _rasterCap) {
      _rasterFail = true;
      strlcpy(_rasterError, "more data than declared", sizeof(_rasterError));
      return;
    }
    if (_rasterBuf) memcpy(_rasterBuf + _rasterLen, up.buf, up.currentSize);
    else            _rasterPieces.put(_rasterLen, up.buf, up.currentSize);
    _rasterLen += up.currentSize;
  }
  // UPLOAD_FILE_END needs nothing: handlePrintRaster runs next and submits.
}

void WebApi::handlePrintRaster() {
  if (pausedOnline()) { resetRasterUpload(); return; }
  if (_rasterFail) {
    // Copy the reason first: resetRasterUpload() clears _rasterError, and
    // sending the pointer afterwards gave the page {"error":""} (v0.23.1).
    char msg[sizeof(_rasterError)];
    strlcpy(msg, _rasterError[0] ? _rasterError : "upload failed", sizeof(msg));
    const int code = _rasterCode;
    resetRasterUpload();
    sendError(code, msg);
    return;
  }
#if PRO_BUILD
  if (_proSlot >= 0) { proUpFinish(); return; }
#endif
  if ((!_rasterBuf && !_rasterPieces.count) || _rasterLen == 0) {
    resetRasterUpload();
    sendError(400, "no image data");
    return;
  }
  if (_rasterLen != _rasterCap) {
    char msg[48];
    snprintf(msg, sizeof(msg), "expected %u bytes, got %u",
             (unsigned)_rasterCap, (unsigned)_rasterLen);
    resetRasterUpload();
    sendError(400, msg);
    return;
  }

  const bool cut = _server.arg("cut") != "0";

  char label[24];
  const JobSource src = requestSource(label, sizeof(label));

  // Ownership passes to the queue here. Do not free _rasterBuf (or the
  // pieces) afterwards, and do not call resetRasterUpload() — just drop our
  // references.
  uint8_t* buf = _rasterBuf;
  const RasterPieces pieces = _rasterPieces;
  const size_t   len   = _rasterLen;
  const uint16_t width = _rasterWidth;
  const uint16_t rows  = _rasterRows;
  const uint8_t  cov   = _rasterCoverage;

  _rasterBuf = nullptr;
  _rasterPieces = RasterPieces{};
  _rasterLen = _rasterCap = 0;
  _rasterCoverage = 0;

  // tail=0: skip the white tail (templates are text-light; see
  // PrintQueue::tailRowsFor). Photos leave it on.
  const bool tail = _server.arg("tail") != "0";
  const uint16_t trim = constrain(_server.arg("trim").toInt(), 0L, 400L);   // "No gaps"
  uint32_t id;
  if (_rasterZ) {
    // Check the whole compressed image decodes to exactly width x rows
    // before it becomes a job: malformed, cut-short or oversized data is
    // refused here, never found mid-print.
    RasterPieces zp = pieces;
    if (buf) { zp = RasterPieces{}; zp.buf[0] = buf; zp.len[0] = len; zp.count = 1; }
    _rasterZ = false;
    uint8_t* win = static_cast<uint8_t*>(malloc(RasterZ::WINDOW));
    uint8_t zcov = 0;
    const char* bad = win ? RasterZ::verify(zp, static_cast<size_t>(width / 8) * rows, win, &zcov)
                          : "out of memory (decoder)";
    free(win);
    if (bad) {
      for (uint8_t i = 0; i < zp.count; i++) Mem::release(zp.buf[i]);
      sendError(400, bad);
      return;
    }
    id = _queue.submitRasterPieces(zp, width, rows, src, cut, zcov, tail, true, trim);
  } else {
    id = buf ? _queue.submitRasterOwned(buf, len, width, rows, src,
                                        cut, cov, tail, trim)
             : _queue.submitRasterPieces(pieces, width, rows, src, cut, cov, tail, false, trim);
  }
  // Room was made for this photo: keep the link closed until it has
  // printed (10 min at most); loop() then lets it reconnect.
  if (id && !viaRelay() && Online::makingRoom()) {
    _roomJob = id;
    Online::makeRoom(600000);
  }
  if (!id) { sendError(503, "queue full"); return; }

  sendJobAccepted(id);
}

// Takes room for `need` bytes of image, measured in memory that malloc can
// really give (Mem.h). Ordinary free memory never falls below KEEP_FREE
// (the online link, Wi-Fi, replies and the log need it).
//   1. Pure IRAM alone, if it fits: 32-bit access only, otherwise idle.
//   2. One ordinary block (_rasterBuf), as in v0.18.
//   3. Pure IRAM first, then ordinary pieces, biggest block first.
// All or nothing: on failure everything taken is given back.
bool WebApi::allocRaster(size_t need) {
  auto addIram = [this](size_t want) -> size_t {
    const size_t sz = want < Mem::iramFree() ? want : Mem::iramFree();
    uint8_t* p = sz >= 4096 || sz == want ? Mem::iramTake(sz) : nullptr;
    if (!p) return 0;
    const uint8_t i = _rasterPieces.count;
    _rasterPieces.buf[i] = p;
    _rasterPieces.len[i] = sz;
    _rasterPieces.word |= 1u << i;           // pure IRAM: 32-bit access only
    _rasterPieces.count++;
    return sz;
  };
  auto giveBack = [this]() {
    for (uint8_t i = 0; i < _rasterPieces.count; i++) Mem::release(_rasterPieces.buf[i]);
    _rasterPieces = RasterPieces{};
  };

  // 1. Pure IRAM alone.
  if (need <= Mem::iramFree() && addIram(need) == need) return true;
  giveBack();

  // 2. One ordinary block that still leaves KEEP_FREE.
  if (Mem::block8() >= need + 64 && Mem::free8() >= need + KEEP_FREE) {
    _rasterBuf = static_cast<uint8_t*>(malloc(need));
    if (_rasterBuf && Mem::free8() >= KEEP_FREE) return true;
    free(_rasterBuf);
    _rasterBuf = nullptr;
  }

  // 3. Pure IRAM, then ordinary pieces.
  size_t left = need;
  left -= addIram(left);
  while (left && _rasterPieces.count < RasterPieces::MAX) {
    const size_t freeNow = Mem::free8();
    if (freeNow <= KEEP_FREE + 1024) break;
    const size_t budget = freeNow - KEEP_FREE - 1024;  // headers and slack
    const size_t block  = Mem::block8();
    size_t take = block > 1024 ? block - 1024 : 0;
    if (take > budget) take = budget;
    if (take > left)   take = left;
    if (!take || (take < 1024 && take < left)) break;  // no crumbs
    uint8_t* p = static_cast<uint8_t*>(malloc(take));
    if (!p) break;
    _rasterPieces.buf[_rasterPieces.count] = p;
    _rasterPieces.len[_rasterPieces.count] = take;
    _rasterPieces.count++;
    left -= take;
  }

  if (left || Mem::free8() < KEEP_FREE) { giveBack(); return false; }
  return true;
}

// Roughly how big one held image (compressed, for /api/print/rasterz) may be
// right now, for the page to warn before sending (v0.25). Through the
// website the request itself holds ~24 KB while it arrives.
size_t WebApi::photoRoom() {
  const size_t f = Mem::free8(), extra = KEEP_FREE + (viaRelay() ? 24 * 1024 : 0);
  return Mem::iramFree() + (f > extra ? f - extra : 0);
}

void WebApi::handlePrintRaw() {
  // Section 17: hidden from the normal interface. Lets arbitrary ESC/POS
  // sequences be tested without reflashing.
  const String raw = body();
  if (raw.isEmpty())                 { sendError(400, "empty body"); return; }
  if (raw.length() > MAX_RAW_BYTES)  { sendError(413, "too long"); return; }

  char label[24];
  const JobSource src = requestSource(label, sizeof(label));

  const uint32_t id = _queue.submitRaw(
    reinterpret_cast<const uint8_t*>(raw.c_str()), raw.length(), src);
  if (!id) { sendError(503, "queue full"); return; }

  sendJobAccepted(id);
}

void WebApi::handleJobs() {
  JsonDocument doc;
  char when[24];

  if (_server.hasArg("id")) {
    const uint32_t id = strtoul(_server.arg("id").c_str(), nullptr, 10);
    StoredJob r;
    if (!_store.get(id, r)) { sendError(404, "unknown job"); return; }

    doc["id"]         = r.id;
    doc["type"]       = jobTypeName(static_cast<JobType>(r.type));
    doc["status"]     = jobStatusName(static_cast<JobStatus>(r.status));
    doc["bytes"]      = r.bytes;
    doc["durationMs"] = r.durationMs;
    doc["source"]     = r.source;
    doc["epoch"]      = r.epoch;
    formatLocal(r.epoch, when, sizeof(when));
    doc["localTime"]  = when;
    doc["ip"] = IPAddress(r.sourceIp[0], r.sourceIp[1],
                          r.sourceIp[2], r.sourceIp[3]).toString();
    if (r.error[0]) doc["error"] = r.error;
    if (viaRelay()) { doc.remove("ip"); doc["source"] = !strncmp(r.source, "online", 6) ? "online" : "home"; }
  } else {
    // Default to a screenful; ?limit=100 returns the whole ring.
    uint16_t limit = 20;
    if (_server.hasArg("limit"))
      limit = strtoul(_server.arg("limit").c_str(), nullptr, 10);
    if (limit == 0 || limit > JobStore::CAPACITY) limit = JobStore::CAPACITY;

    // ~8 KB of records would be a large stack frame on a 6 KB task, so this
    // is heap-allocated and freed before the response is serialised.
    StoredJob* recs = static_cast<StoredJob*>(malloc(sizeof(StoredJob) * limit));
    if (!recs) { sendError(500, "out of memory"); return; }

    const uint16_t n = _store.recent(recs, limit);

    JsonArray arr = doc["jobs"].to<JsonArray>();
    for (uint16_t i = 0; i < n; i++) {
      JsonObject o = arr.add<JsonObject>();
      o["id"]     = recs[i].id;
      o["type"]   = jobTypeName(static_cast<JobType>(recs[i].type));
      o["status"] = jobStatusName(static_cast<JobStatus>(recs[i].status));
      o["bytes"]  = recs[i].bytes;
      if (recs[i].durationMs) o["durationMs"] = recs[i].durationMs;
      o["epoch"]  = recs[i].epoch;
      formatLocal(recs[i].epoch, when, sizeof(when));
      o["localTime"] = when;
      if (viaRelay()) {
        // Through the website: where a print came from, but not which home
        // device or address (v0.22).
        const char* src = recs[i].source;
        o["source"] = !strncmp(src, "online", 6) ? "online" : !strncmp(src, "schedule", 8) ? "schedule"
                    : (!strcmp(src, "system") || !strcmp(src, "unit")) ? src : "home";
      } else {
        o["source"] = recs[i].source;
        o["ip"] = IPAddress(recs[i].sourceIp[0], recs[i].sourceIp[1],
                            recs[i].sourceIp[2], recs[i].sourceIp[3]).toString();
      }
      if (recs[i].error[0]) o["error"] = recs[i].error;
    }

    free(recs);

    doc["pending"]  = _queue.pending();
    doc["stored"]   = _store.count();
    doc["capacity"] = JobStore::CAPACITY;
  }

  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

void WebApi::handleJobsClear() {
  _store.clear();
  sendJson(200, "{\"cleared\":true}");
}

// Factory reset (v0.26): everything, as new. All saved settings (Wi-Fi,
// printer, online identity, and anything a feature saved) are erased with the
// whole NVS partition, and storage is formatted on the way back up. The
// unit restarts into setup and, with a new identity key, joins the website
// as a new device.
void WebApi::handleFactoryReset() {
  Log.println("[reset] factory reset - erasing everything and restarting into setup");
  Log.save(true);
  sendJson(200, "{\"reset\":true,\"rebooting\":true}");
  delay(400);
  nvs_flash_deinit();
  nvs_flash_erase();
  nvs_flash_init();
  { Preferences p; if (p.begin("unit", false)) { p.putBool("fmt", true); p.end(); } }
  ESP.restart();
}

// Clear storage (v0.26): formats LittleFS on the next start (nothing is
// open then), keeping every setting. Drafts, saved and scheduled prints,
// history and the saved log go.
void WebApi::handleClearStorage() {
  Log.println("[storage] clear requested - formatting on restart");
  { Preferences p; if (p.begin("unit", false)) { p.putBool("fmt", true); p.end(); } }
  sendJson(200, "{\"cleared\":true,\"rebooting\":true}");
  delay(400);
  ESP.restart();
}

void WebApi::handleStorage() {
  const size_t t = LittleFS.totalBytes(), u = LittleFS.usedBytes();
  JsonDocument doc;
  doc["total"] = t; doc["used"] = u; doc["free"] = u < t ? t - u : 0;
  String out; serializeJson(doc, out);
  sendJson(200, out);
}

// A QR code as SVG, for the links the page shows (v0.26). Through the
// website too (the owner's approval page shows one). Text up to 200 chars.
void WebApi::handleQr() {
  const String t = _server.arg("t");
  if (t.isEmpty() || t.length() > 200) { sendError(400, "text missing or too long"); return; }
  uint8_t qr[stqr_BUFFER_LEN_FOR_VERSION(10)], tmp[stqr_BUFFER_LEN_FOR_VERSION(10)];
  if (!stqr_encodeText(t.c_str(), tmp, qr, stqr_Ecc_MEDIUM, 1, 10, stqr_Mask_AUTO, true)) {
    sendError(400, "too long for a QR code"); return;
  }
  const int n = stqr_getSize(qr), q = 4, w = n + 2 * q;
  String svg;
  svg.reserve(4096);
  svg += "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 ";
  svg += w; svg += ' '; svg += w;
  svg += "\" shape-rendering=\"crispEdges\"><rect width=\"100%\" height=\"100%\" fill=\"#fff\"/><path fill=\"#000\" d=\"";
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; ) {
      if (!stqr_getModule(qr, x, y)) { x++; continue; }
      int e = x; while (e < n && stqr_getModule(qr, e, y)) e++;
      svg += 'M'; svg += x + q; svg += ' '; svg += y + q;
      svg += 'h'; svg += e - x; svg += "v1h-"; svg += e - x; svg += 'z';
      x = e;
    }
  svg += "\"/></svg>";
  _server.sendHeader("Cache-Control", "max-age=86400");
  _server.send(200, "image/svg+xml", svg);
}

void WebApi::handleReboot() {
  sendJson(200, "{\"rebooting\":true}");
  delay(250);
  ESP.restart();
}

bool WebApi::viaRelay() { return _server.hasHeader("X-Via-Relay"); }

// Online printing paused (v0.23): refuses a print that came through the
// website. Returns true (and has answered) when it refused.
bool WebApi::pausedOnline() {
  if (!viaRelay() || !Online::paused()) return false;
  sendError(503, "Printing is paused by the printer's owner");
  return true;
}

// True for a request from the unit's own network. Otherwise answers 403
// and returns false, so a route reads: if (localOnly()) handler();
bool WebApi::localOnly() {
  if (!viaRelay()) return true;
  sendError(403, "Settings can only be changed on the printer's own network");
  return false;
}

void WebApi::handleNotFound() {
  sendError(404, "not found");
}

// ----------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------

void WebApi::cors() {
  _server.sendHeader("Access-Control-Allow-Origin",  "*");
  _server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  _server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

String WebApi::body() {
  if (_server.hasArg("plain")) return _server.arg("plain");
  return String();
}

void WebApi::sendJson(int code, const String& payload) {
  cors();
  _server.send(code, "application/json", payload);
}

void WebApi::sendError(int code, const char* message) {
  // Every refusal is logged (v0.22, troubleshooting): what, why, and whether
  // it came through the website. Browsers' favicon misses are not news.
  if (!(code == 404 && _server.uri() == "/favicon.ico"))
    Log.printf("[http] %d %s %s%s: %s\n", code, _server.method() == HTTP_POST ? "POST" : "GET",
               _server.uri().c_str(), viaRelay() ? " (online)" : "", message);
  JsonDocument doc;
  doc["error"] = message;
  String out;
  serializeJson(doc, out);
  sendJson(code, out);
}

void WebApi::sendJobAccepted(uint32_t id) {
  JsonDocument doc;
  doc["jobId"]   = id;
  doc["status"]  = "queued";
  doc["pending"] = _queue.pending();
  String out;
  serializeJson(doc, out);
  sendJson(202, out);          // Accepted, not Created: it has not printed yet
}

// Coarse device identification. A full User-Agent is far too long for a
// receipt log and mostly noise; what matters is "which of my devices".
void WebApi::deviceLabel(const String& ua, char* out, size_t outLen) {
  const char* name = "web";

  if (ua.isEmpty())                       name = "api";
  else if (ua.indexOf("iPhone")    >= 0)  name = "iPhone";
  else if (ua.indexOf("iPad")      >= 0)  name = "iPad";
  else if (ua.indexOf("Android")   >= 0)  name = "Android";
  else if (ua.indexOf("Windows")   >= 0)  name = "Windows";
  else if (ua.indexOf("Macintosh") >= 0)  name = "Mac";
  else if (ua.indexOf("Linux")     >= 0)  name = "Linux";
  else if (ua.indexOf("curl")      >= 0)  name = "curl";
  else if (ua.indexOf("PowerShell")>= 0 ||
           ua.indexOf("WindowsPowerShell") >= 0) name = "PowerShell";
  else if (ua.indexOf("python")    >= 0 ||
           ua.indexOf("Python")    >= 0)  name = "python";
  else if (ua.indexOf("HomeAssistant") >= 0) name = "HomeAssistant";

  strlcpy(out, name, outLen);
}

JobSource WebApi::requestSource(char* buf, size_t bufLen) {
  const String ua = _server.hasHeader("User-Agent")
                  ? _server.header("User-Agent") : String();
  deviceLabel(ua, buf, bufLen);
  // The browser's random token (?c=, v0.27): letters and digits only.
  {
    const String c = _server.arg("c");
    size_t n = 0;
    for (size_t i = 0; i < c.length() && n < sizeof(_client) - 1; i++)
      if (isalnum(static_cast<unsigned char>(c[i]))) _client[n++] = c[i];
    _client[n] = 0;
  }
  const char* client = _client[0] ? _client : nullptr;
  // Through the website the connection comes from the unit itself
  // (127.0.0.1): label it, and keep no address.
  if (viaRelay()) {
    const char* from = nullptr;
#if PRO_BUILD
    // The visitor's name (v0.27.0-s3): printable ASCII, spaces squeezed,
    // at most 24 characters. Only online prints carry one.
    {
      const String nm = _server.arg("n");
      size_t k = 0; bool sp = true;
      for (size_t i = 0; i < nm.length() && k < sizeof(_from) - 1; i++) {
        const char ch = nm[i];
        if (ch < 0x20 || ch > 0x7E) continue;
        if (ch == ' ') { if (sp) continue; sp = true; } else sp = false;
        _from[k++] = ch;
      }
      while (k && _from[k - 1] == ' ') k--;
      _from[k] = 0;
      if (k) from = _from;
    }
#endif
    char tmp[24];
    if (from) snprintf(tmp, sizeof(tmp), "%s, online", from);   // history shows who
    else      snprintf(tmp, sizeof(tmp), "online %s", buf);
    strlcpy(buf, tmp, bufLen);
    return { buf, IPAddress(0, 0, 0, 0), client, from };
  }
  return { buf, _server.client().remoteIP(), client };
}

#if PRO_BUILD
// ----------------------------------------------------------------------
// SmartThermal Pro (v0.27): images sent in pieces into PSRAM
// ----------------------------------------------------------------------

void WebApi::proUpDrop(int i) {
  if (i < 0 || i >= PRO_UPS) return;
  free(_proUp[i].buf);
  _proUp[i] = ProUp{};
}

void WebApi::proUpExpire() {
  for (int i = 0; i < PRO_UPS; i++)
    if (_proUp[i].buf && millis() - _proUp[i].lastMs > PRO_UP_IDLE_MS) {
      Log.printf("[pro] upload %s abandoned at %u of %u bytes - dropped\n",
                 _proUp[i].uid, (unsigned)_proUp[i].got, (unsigned)_proUp[i].total);
      proUpDrop(i);
    }
}

// FILE_START of one piece. off=0 starts an image; later pieces must
// continue exactly where the last one ended.
void WebApi::proUpStart(size_t need) {
  auto fail = [this](int code, const char* why) {
    _rasterFail = true; _rasterCode = code;
    strlcpy(_rasterError, why, sizeof(_rasterError));
  };
  proUpExpire();
  char uid[12]; size_t n = 0;
  const String u = _server.arg("u");
  for (size_t i = 0; i < u.length() && n < sizeof(uid) - 1; i++)
    if (isalnum(static_cast<unsigned char>(u[i]))) uid[n++] = u[i];
  uid[n] = 0;
  if (!n) { fail(400, "bad upload id"); return; }
  const size_t off = strtoul(_server.arg("off").c_str(), nullptr, 10);

  int slot = -1;
  for (int i = 0; i < PRO_UPS; i++) if (_proUp[i].buf && !strcmp(_proUp[i].uid, uid)) slot = i;

  if (off == 0) {
    if (slot >= 0) proUpDrop(slot);           // sent again from the start
    if (need > PRO_MAX_JOB) { fail(413, "image too tall for one print"); return; }
    if (_queue.waitingBytes() + need > PrintQueue::WAIT_BYTES_MAX) {
      fail(503, "waiting list full"); return;
    }
    slot = -1;
    for (int i = 0; i < PRO_UPS; i++) if (!_proUp[i].buf) { slot = i; break; }
    if (slot < 0) { fail(503, "printer busy"); return; }
    // Keep 256 KB of PSRAM spare for everything else that may use it.
    if (Mem::psramBlock8() < need + 256 * 1024) { fail(503, "out of memory"); return; }
    uint8_t* b = static_cast<uint8_t*>(heap_caps_malloc(need, MALLOC_CAP_SPIRAM));
    if (!b) { fail(503, "out of memory"); return; }
    ProUp& p = _proUp[slot];
    strlcpy(p.uid, uid, sizeof(p.uid));
    p.buf = b; p.total = need; p.got = 0;
    p.width = _rasterWidth; p.rows = _rasterRows; p.cov = _rasterCoverage;
  } else {
    if (slot < 0) { fail(410, "upload expired - send it again"); return; }
    ProUp& p = _proUp[slot];
    if (p.width != _rasterWidth || p.rows != _rasterRows) { proUpDrop(slot); fail(400, "piece does not match"); return; }
    if (off != p.got) { proUpDrop(slot); fail(400, "pieces out of order"); return; }
  }
  _proUp[slot].lastMs = millis();
  _proSlot = slot;
}

void WebApi::proUpWrite(const uint8_t* d, size_t n) {
  ProUp& p = _proUp[_proSlot];
  if (p.got + n > p.total) {
    proUpDrop(_proSlot); _proSlot = -1;
    _rasterFail = true; _rasterCode = 400;
    strlcpy(_rasterError, "more data than declared", sizeof(_rasterError));
    return;
  }
  memcpy(p.buf + p.got, d, n);
  p.got += n;
  p.lastMs = millis();
}

// After each piece: more to come (200), or the whole image becomes a job.
void WebApi::proUpFinish() {
  const int slot = _proSlot;
  _proSlot = -1;
  ProUp& p = _proUp[slot];
  if (p.got < p.total) {
    char out[48];
    snprintf(out, sizeof(out), "{\"received\":%u}", (unsigned)p.got);
    resetRasterUpload();
    sendJson(200, out);
    return;
  }
  char label[24];
  const JobSource src = requestSource(label, sizeof(label));
  const bool cut  = _server.arg("cut")  != "0";
  const bool tail = _server.arg("tail") != "0";
  const uint16_t trim = constrain(_server.arg("trim").toInt(), 0L, 400L);   // "No gaps"
  uint8_t* buf = p.buf;                         // the queue owns it from here
  const size_t len = p.total;
  const uint16_t w = p.width, r = p.rows;
  const uint8_t cov = p.cov;
  _proUp[slot] = ProUp{};
  resetRasterUpload();
  const uint32_t id = _queue.submitRasterOwned(buf, len, w, r, src, cut, cov, tail, trim);
  if (!id) { sendError(503, "waiting list full"); return; }
  Log.printf("[pro] image %u x %u (%u KB) from PSRAM as job #%lu\n",
             w, r, (unsigned)(len / 1024), (unsigned long)id);
  sendJobAccepted(id);
}

// ----------------------------------------------------------------------
// Signed updates (v0.27.0-s3). See ProUpdate.h.
// ----------------------------------------------------------------------

void WebApi::sendUpdate() {
  JsonDocument d;
  ProUpdate::status(d.to<JsonObject>());
  String out; serializeJson(d, out);
  _server.sendHeader("Cache-Control", "no-store");
  sendJson(200, out);
}

// Streams a .stu file straight into ProUpdate: nothing is held in memory,
// and the header's signature is checked before anything is written.
void WebApi::handleUpdateUpload() {
  if (viaRelay()) return;                       // refused in handleUpdateDone
  HTTPUpload& up = _server.upload();
  if (up.status == UPLOAD_FILE_START) {
    _updErr = ""; _updOk = ProUpdate::uploadStart(_updErr);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (_updOk) _updOk = ProUpdate::uploadData(up.buf, up.currentSize, _updErr);
  } else if (up.status == UPLOAD_FILE_END) {
    if (_updOk) _updOk = ProUpdate::uploadEnd(_updErr);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    ProUpdate::uploadAbort(); _updOk = false; _updErr = "the upload was interrupted";
  }
}

void WebApi::handleUpdateDone() {
  if (!_updOk) { sendError(400, _updErr.length() ? _updErr.c_str() : "no file"); return; }
  _updOk = false;
  sendUpdate();
}

// ----------------------------------------------------------------------
// Waiting list (v0.27)
// ----------------------------------------------------------------------

bool WebApi::queueControlAll() {
  return !viaRelay() || _server.header("X-Via-Relay") == "owner";
}

void WebApi::sendQueue() {
  char label[24];
  requestSource(label, sizeof(label));          // fills _client from ?c=
  const bool all = queueControlAll();
  static PrintQueue::WaitInfo list[PrintQueue::WAIT_MAX];
  const uint8_t n = _queue.waitingList(list, PrintQueue::WAIT_MAX);

  JsonDocument doc;
  doc["control"] = all ? "all" : "own";
  doc["max"] = PrintQueue::WAIT_MAX - 1;
  auto fill = [&](JsonObject o, const PrintQueue::WaitInfo& w) {
    o["id"] = w.id;
    o["kind"] = w.type == (uint8_t)JobType::Raster ? "picture" : w.type == (uint8_t)JobType::Text ? "text" : "other";
    if (w.rows)  o["mm"] = (w.rows + 4) / 8;
    if (w.chars) o["chars"] = w.chars;
    // Through the website, only where it came from - as /api/jobs does.
    o["from"] = viaRelay() ? (!strncmp(w.source, "online", 6) ? "online" : "home") : w.source;
    o["mine"] = _client[0] && !strcmp(w.client, _client);
  };
  PrintQueue::WaitInfo cur; uint8_t state = 0;
  if (_queue.currentJob(cur, state)) {
    JsonObject o = doc["now"].to<JsonObject>();
    fill(o, cur);
    static const char* const S[] = { "", "printing", "waiting", "paper", "cover", "resting" };
    o["state"] = S[state < 6 ? state : 0];
  }
  JsonArray a = doc["waiting"].to<JsonArray>();
  for (uint8_t i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    fill(o, list[i]);
    o["held"] = list[i].held;
  }
  String out; serializeJson(doc, out);
  sendJson(200, out);
}

void WebApi::handleQueuePost() {
  JsonDocument in;
  if (deserializeJson(in, body()) || !in["id"].is<uint32_t>() || !in["a"].is<const char*>()) {
    sendError(400, "bad JSON"); return;
  }
  char label[24];
  requestSource(label, sizeof(label));
  const char* a = in["a"];
  PrintQueue::QAct act;
  if      (!strcmp(a, "hold"))    act = PrintQueue::QAct::Hold;
  else if (!strcmp(a, "release")) act = PrintQueue::QAct::Release;
  else if (!strcmp(a, "cancel"))  act = PrintQueue::QAct::Cancel;
  else if (!strcmp(a, "up"))      act = PrintQueue::QAct::Up;
  else if (!strcmp(a, "down"))    act = PrintQueue::QAct::Down;
  else if (!strcmp(a, "first"))   act = PrintQueue::QAct::First;
  else { sendError(400, "unknown action"); return; }
  char err[48];
  // Home and owner devices may change any print; a visitor only their own.
  const char* client = queueControlAll() ? nullptr : _client;
  if (!_queue.queueAction(in["id"].as<uint32_t>(), act, client, err, sizeof(err))) {
    sendError(409, err); return;
  }
  sendQueue();
}
#endif

void WebApi::formatLocal(uint32_t epoch, char* out, size_t outLen) {
  if (!epoch) { strlcpy(out, "", outLen); return; }

  const time_t t = static_cast<time_t>(epoch);
  struct tm tm_local;
  localtime_r(&t, &tm_local);
  strftime(out, outLen, "%Y-%m-%d %H:%M:%S", &tm_local);
}

uint8_t WebApi::parseAlign(const char* s) {
  if (!s) return 0;
  if (!strcasecmp(s, "center") || !strcasecmp(s, "centre")) return 1;
  if (!strcasecmp(s, "right"))                              return 2;
  return 0;
}



// Online printing settings (v0.21), home network only. POST saves; both
// answer with the current settings and state, including the owner code.
void WebApi::handleOnline() {
  if (_server.method() == HTTP_POST && _server.uri() == "/api/online") {
    JsonDocument in;
    if (deserializeJson(in, body())) { sendError(400, "invalid json"); return; }
    Online::Config c = Online::config();
    c.en  = in["enabled"] | c.en;
    c.vis = in["visible"] | c.vis;
    c.sec = in["secure"]  | c.sec;
    c.paused = in["paused"] | c.paused;
    c.names  = in["names"]  | c.names;              // Pro (v0.27.0-s3)
    if (in["host"].is<const char*>())  strlcpy(c.host,  in["host"],  sizeof(c.host));
    String err;
    if (!Online::save(c, err)) { sendError(400, err.c_str()); return; }
  }
  const Online::Config c = Online::config();
  JsonDocument d;
  d["enabled"] = c.en; d["visible"] = c.vis; d["secure"] = c.sec; d["paused"] = c.paused;
  d["names"] = c.names;
  d["name"] = Online::name(); d["host"] = c.host;
  d["state"] = Online::stateKey(); d["text"] = Online::stateText();
  d["url"] = Online::link(); d["ownerCode"] = Online::ownerCode(); d["mac"] = Online::mac();
  String out;
  serializeJson(d, out);
  _server.sendHeader("Cache-Control", "no-store");
  sendJson(200, out);
}

// The saved log (survives power cuts): /trace.old then /trace.log.
void WebApi::sendSavedLog() {
  Log.save(true);
  _server.sendHeader("Cache-Control", "no-store");
  _server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  _server.send(200, "text/plain; charset=utf-8", "");
  char buf[1024];
  for (const char* path : { LogTee::SAVED_OLD, LogTee::SAVED }) {
    File f = LittleFS.open(path, "r");
    if (!f) continue;
    size_t n;
    while ((n = f.read(reinterpret_cast<uint8_t*>(buf), sizeof(buf))) > 0) _server.sendContent(buf, n);
    f.close();
  }
  _server.sendContent("");
}
