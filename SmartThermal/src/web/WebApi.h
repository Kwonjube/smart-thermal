// WebApi.h — Section 17.
//
// Uses the ESP32 core's built-in synchronous WebServer rather than an async
// one. That is safe here precisely because of the queue: every handler
// validates, enqueues and returns in microseconds. Nothing in this file is
// allowed to touch the Printer directly.
//
// CORS is open, because the point of this API is that a PC script, a cron
// job or Home Assistant can hit it from anywhere on the LAN.

#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <WebServer.h>
#include "../core/Settings.h"
#include "../queue/PrintQueue.h"
#include "../printer/RasterPieces.h"
#include "../queue/JobStore.h"
#include "../printer/Printer.h"
#include "../printer/Transport.h"
#include "../items/Items.h"
#include "../items/Scheduler.h"

class WebApi {
public:
  WebApi(SettingsStore& settings,
         PrintQueue& queue,
         JobStore& store,
         Printer& printer,
         Transport& transport);

  void begin(uint16_t port = 80);
  void loop();                       // call from the Arduino loop

  // Reachability as decided by the printer task. This handler NEVER probes:
  // the printer accepts one TCP connection at a time, so a status poll
  // every few seconds was competing with prints for the only socket.
  bool printerReachable() const { return _queue.printerReachable(); }

  // Drafts, saved and scheduled prints (v0.19). Call before begin().
  void attachItems(ItemStore& items, Scheduler& sched);

  // --- For features (Feature.h) adding their own routes ----------------
  WebServer& server() { return _server; }
  bool   viaRelay();                 // came in through the outside link
  bool   localOnly();                // false (and 403 sent) if not local
  void   sendJson(int code, const String& body);
  void   sendError(int code, const char* message);
  String body();

private:
  SettingsStore& _settings;
  PrintQueue&    _queue;
  JobStore&      _store;
  Printer&       _printer;
  Transport&     _transport;      // Wi-Fi or W5500, chosen at build time
  WebServer      _server;

  // --- Raster upload state ---------------------------------------------
  // The body arrives in ~1.4 KB chunks, so it is accumulated here and then
  // handed to the queue by pointer. 96 KB at 576 dots wide is about 1365
  // rows, or 170 mm of paper — far longer than any sane receipt.
  //
  // v0.9.3: raised from 96 KB to 128 KB. The fixed cap was never the real
  // limit - memory is. /api/printer/status reports maxImageBytes from the
  // largest free block (minus a margin), and that is what the page uses.
  static const size_t MAX_RASTER_BYTES = 128 * 1024;
  // Compressed images (v0.25): only the compressed
  // bytes are held, so the decoded image may be much longer. The relay's
  // body limit is 160 KB; 150 KB leaves room for the multipart wrapping.
  static const size_t MAX_RASTERZ_RAW   = 512 * 1024;   // ~910 mm at full width
  static const size_t MAX_RASTERZ_BYTES = 150 * 1024;

  uint8_t* _rasterBuf   = nullptr;
  // v0.24.6: used instead of _rasterBuf when no single block is big enough
  // (the online link leaves ~95 KB free but no block over ~45-53 KB).
  RasterPieces _rasterPieces{};
  size_t   _rasterLen   = 0;
  size_t   _rasterCap   = 0;
  uint16_t _rasterWidth = 0;
  uint16_t _rasterRows  = 0;
  // Black-dot percentage sent with the upload. 0 means the client did not
  // supply one, in which case the printer task counts the bits itself.
  uint8_t  _rasterCoverage = 0;
  bool     _rasterFail  = false;
  char     _rasterError[40] = {0};

  void resetRasterUpload();
  bool allocRaster(size_t need);     // v0.24.11: IRAM, one block or pieces
  size_t photoRoom();                // for status: room for one held image
  static const size_t KEEP_FREE = 16 * 1024;   // ordinary memory always left free
  // v0.24.7: the home photo printing while the online link is closed to make
  // room for it. loop() reopens the link (after 10 s) once it has finished.
  uint32_t _roomJob = 0;
  // This upload is /api/print/rasterz (v0.25), so
  // the buffer holds _rasterZBytes of compressed pixels (RasterZ.h).
  bool     _rasterZ = false;
  int      _rasterCode = 400;     // HTTP status for _rasterError
  size_t   _rasterZBytes = 0;

  // The sending browser's token (?c=), for the Pro Waiting list (v0.27).
  char     _client[12] = {0};
  // An online visitor's name (?n=, Pro v0.27.0-s3), printable ASCII only.
  char     _from[25] = {0};

#if PRO_BUILD
  // --- SmartThermal Pro (v0.27): images in PSRAM, sent in pieces ---------
  // An image of up to PRO_MAX_JOB bytes is one job, held in PSRAM. The page
  // sends it in pieces (each under the relay's 160 KB body limit) to
  // /api/print/raster with ?u=<upload id>&off=<offset>; the unit joins them
  // and queues the job when the last byte arrives. Same route at home and
  // online, so both behave the same.
  static const size_t PRO_MAX_JOB = 512 * 1024;   // ~910 mm at full width
  static const uint8_t PRO_UPS = 4;               // uploads in progress at once
  static const uint32_t PRO_UP_IDLE_MS = 120000;  // an abandoned upload is dropped
  struct ProUp {
    char     uid[12];
    uint8_t* buf;
    size_t   total, got;
    uint16_t width, rows;
    uint8_t  cov;
    uint32_t lastMs;
  };
  ProUp _proUp[PRO_UPS] = {};
  int   _proSlot = -1;              // the upload this request writes into
  void  proUpStart(size_t need);
  void  proUpWrite(const uint8_t* d, size_t n);
  void  proUpFinish();
  void  proUpDrop(int i);
  void  proUpExpire();
  // Waiting list: GET/POST /api/queue
  bool  queueControlAll();          // home network or an owner device
  void  sendQueue();
  void  handleQueuePost();
  // Signed updates (v0.27.0-s3), home network only: /api/system/update
  String _updErr;
  bool   _updOk = false;
  void   handleUpdateUpload();
  void   handleUpdateDone();
  void   sendUpdate();
#endif

  // --- Drafts, saved, scheduled (WebApiItems.cpp) -------------------------
  ItemStore* _items = nullptr;
  Scheduler* _sched = nullptr;
  File       _upFile;
  String     _upPath, _upOwner;
  uint32_t   _upWant = 0, _upLen = 0, _upId = 0, _upOff = 0;
  bool       _upFail = false, _upPic = false;
  char       _upErr[48] = {0};
  void itemRoutes();
  bool itemKind(ItemStore::Kind& k);
  void itemCounts(JsonObject o);
  bool checkSched(JsonDocument& doc, uint32_t& bytes, char* err, size_t errLen);
  void handleItemList();
  void handleItemCreate();
  void handleItemDelete();
  void handleItemOne();
  void handleItemUpdate();
  void handleItemRun();
  void handleFileUpload(bool pic);
  void handleFileDone();
  void handlePicGet();
  void handleClock();
  void handleOnline();
  void sendSavedLog();

  void routes();

  // Handlers
  void handleIndex();
  void handleStatus();
  void handleGetSettings();
  void handlePostSettings();
  void handlePrintText();
  void handlePrintRaster();        // completion handler
  void handleRasterUpload();       // streaming body handler
  void handlePrintRaw();
  void handleJobs();
  void handleJobsClear();
  void handleFactoryReset();
  void handleReboot();
  void handleStorage();            // GET /api/system/storage (v0.26)
  void handleClearStorage();       // POST /api/system/storage/clear
  void handleQr();                 // GET /api/qr.svg?t= (v0.26)
  void handleNotFound();

  // Helpers
  bool pausedOnline();             // true (and 503 sent) if online printing is paused
  void sendJobAccepted(uint32_t id);
  void cors();

  static uint8_t parseAlign(const char* s);

  // Builds the provenance label for an incoming request: the client's IP
  // plus a device name derived from the User-Agent.
  JobSource requestSource(char* buf, size_t bufLen);
  static void deviceLabel(const String& userAgent, char* out, size_t outLen);
  static void formatLocal(uint32_t epoch, char* out, size_t outLen);
};
