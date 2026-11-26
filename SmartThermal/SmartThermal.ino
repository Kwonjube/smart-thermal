// SmartThermal.ino - start-up and the main loop. Everything else is in src/.
//
// Board:   ESP32 Dev Module (original) or ESP32S3 Dev Module (Pro), with the
//          esp32 board package 4.x - see docs/PRO.md for the Tools settings.
// Serial:  115200 (type ? for the few keys there are)
// Library: ArduinoJson v7 (Library Manager -> "ArduinoJson")
// Options: features are folders - src/features/ is built in, feature-ignore/
//          is not. Move a folder to switch it (feature-ignore/README.md).
//
// The one rule: the Printer is owned by the print queue's task. Nothing
// else - not loop(), not the web handlers - may call it directly; all work
// goes through queue.submit*(). That stops two clients interleaving ESC/POS
// streams, and keeps web handlers from blocking for the seconds a print takes.

// 0.27.0-s4 moved every file into src/. Files from before then, left beside
// this one, would be built as well and clash: say so plainly instead.
#if __has_include("WebApi.h") || __has_include("PrintQueue.h")
#error "Old SmartThermal files are still in this sketch folder (from before 0.27.0-s4). Delete the whole folder, copy the new one in, and build again."
#endif
#if __has_include("UpdateKey.h")
#error "UpdateKey.h belongs in src/update/ now. Delete this one and run: node SmartThermal/tools/sign_update.js pubkey"
#endif

#include "src/core/Mem.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <time.h>

#include "src/core/Log.h"
#include "src/core/Config.h"
#include "src/core/Settings.h"
#include "src/printer/PrinterProfile.h"
#include "src/printer/PrinterLink.h"
#include "src/printer/Printer.h"
#include "src/queue/JobStore.h"
#include "src/queue/PrintQueue.h"
#include "src/web/WebApi.h"
#include "src/core/Unit.h"
#include "src/core/Net.h"
#include "src/slips/Slips.h"
#include "src/setup/SetupPortal.h"
#include "src/update/ProUpdate.h"
#include "src/online/Online.h"
#include "src/core/Feature.h"

SettingsStore settings;

// Constructed with placeholders; retargeted from NVS in setup(). The
// concrete type - Wi-Fi TCP or W5500 - is chosen in Config.h.
PrinterLink transport(IPAddress(0, 0, 0, 0), PRINTER_PORT,
                      PRINTER_CONNECT_TIMEOUT_MS);

Printer    printer(transport, Profiles::POS8370, Papers::MM80);
JobStore   jobStore;
PrintQueue queue;
WebApi     api(settings, queue, jobStore, printer, transport);
ItemStore  items;          // drafts, saved, scheduled
Scheduler  sched;
SlipDesk   desk;
SetupPortal portal(settings, queue, desk, printer);

// True when no network is saved: the unit runs its setup hotspot instead
// of joining a network, and the web API is not started.
static bool setupMode = false;

void forgetWifi();

// ======================================================================
// Start-up
// ======================================================================

// Non-blocking: the network may take a while, or be gone for good, and
// nothing else should wait on it. serviceWifi() watches from loop().
static void startWifi() {
  const Settings& s = settings.get();
  Log.printf("[wifi] joining %s\n", s.wifiSsid);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(s.hostname);
  WiFi.setSleep(false);            // sleep adds latency to every print
  WiFi.setAutoReconnect(true);
  WiFi.begin(s.wifiSsid, s.wifiPass);
}

static void startMdns() {
  const Settings& s = settings.get();
  if (!MDNS.begin(s.hostname)) { Log.println("[mdns] failed"); return; }
  MDNS.addService("http", "tcp", 80);
  Log.printf("[mdns] http://%s.local\n", s.hostname);
}

static void showMenu() {
  Log.println();
  Log.printf("  %s  |  %s, %u dots  |  queue %u pending, %lu done, %lu failed\n",
             transport.describe(), printer.paper().name, printer.printableDots(),
             queue.pending(), (unsigned long)queue.completed(), (unsigned long)queue.failed());
  Log.println("  W forget Wi-Fi and restart into setup (same as holding BOOT 5 s)");
  Log.println("  A reprint the welcome slip    h memory    ? this list");
  for (Feature* f = Features::first(); f; f = f->next())
    if (f->menu()) Log.printf("  %s\n", f->menu());
  Log.println();
}

// Clear storage / factory reset: format before anything opens a file. The
// flag is set by /api/system/storage/clear and /api/system/reset.
static void formatIfAsked() {
  Preferences p;
  bool fmt = false;
  if (p.begin("unit", true)) { fmt = p.getBool("fmt", false); p.end(); }
  if (!fmt) return;
  Log.println("[storage] formatting (clear storage / factory reset)");
  LittleFS.begin(true);
  LittleFS.format();
  LittleFS.end();
  if (p.begin("unit", false)) { p.remove("fmt"); p.end(); }
}

void setup() {
  Serial.begin(115200);
  Log.begin();
  // Before Wi-Fi takes memory: find the spare 32-bit-only IRAM that holds
  // images on the original unit (Mem.h).
  Mem::probeIram();
  delay(400);
#if PRO_BUILD
  Log.println("\n\nSmart Thermal Pro " FIRMWARE_VERSION " (" CHIP_NAME ")");
  if (Mem::hasPsram())
    Log.printf("[mem] PSRAM %u KB, %u KB free\n",
               (unsigned)(Mem::psramTotal() / 1024), (unsigned)(Mem::psramFree8() / 1024));
  else
    Log.println("[mem] NO PSRAM found - Pro features are off. In the Arduino IDE set "
                "Tools > PSRAM to \"OPI PSRAM\" and flash again.");
  Log.printf("[mem] flash %u MB\n", (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)));
  if (ESP.getFlashChipSize() < 8u * 1024 * 1024)
    Log.println("[mem] WARNING: built for less than 8 MB of flash - set Tools > Flash Size "
                "to \"8MB (64Mb)\" and flash again, or storage will not work.");
#else
  Log.println("\n\nSmart Thermal " FIRMWARE_VERSION);
  Log.printf("[mem] %u KB of IRAM for images\n", (unsigned)(Mem::g_iramPure / 1024));
#endif

  if (!settings.begin()) Log.println("[nvs] load failed, using defaults");
  const Settings& s = settings.get();
  Unit::begin();

  // The Wi-Fi driver must not keep its own copy of the network in flash:
  // after BOOT forgets the network, that copy would quietly rejoin it.
  WiFi.persistent(false);
  Net::begin();
  pinMode(BOOT_PIN, INPUT_PULLUP);

  transport.setTarget(s.printerAddress(), s.printerPort);
#if PRINTER_LINK_W5500
  // Hardware bring-up happens HERE, before the printer task exists. After
  // this point only the printer task may touch the W5500 over SPI.
  if (!transport.begin())
    Log.println("[w5500] no chip on SPI - printing will fail until "
                "wiring is fixed, or set PRINTER_LINK_W5500 0 in Config.h");
#endif
  printer.setPaper(Papers::byIndex(s.paperIndex));
  printer.setAutoCut(s.autoCut);
  printer.setFeedBeforeCut(s.feedBeforeCut);
  Log.printf("[settings] host %s.local, printer %s:%u, paper %s, auto cut %s\n",
             s.hostname, s.printerAddress().toString().c_str(), s.printerPort,
             Papers::byIndex(s.paperIndex).name, s.autoCut ? "on" : "off");

  formatIfAsked();
  if (!jobStore.begin())
    Log.println("[history] LittleFS mount failed - history will not persist");
  else {
    Log.enableSave();                  // the log is also kept on flash
    Log.save(true);
  }

  // Logged before the queue starts so it takes an id below the first job,
  // and so a restart shows in the history instead of a gap in the numbers.
  {
    char note[40];
    snprintf(note, sizeof(note), "boot v%s", FIRMWARE_VERSION);
    jobStore.logEvent(static_cast<uint8_t>(JobType::Event), "system", note,
                      (uint32_t)(time(nullptr) > 1609459200 ? time(nullptr) : 0));
  }

  queue.setDebug(s.debugMode);
  if (!queue.begin(printer, jobStore, 8)) Log.println("[queue] FAILED TO START - nothing will print");

  desk.begin(queue, jobStore, printer.printableDots());
  const FeatureContext ctx = { queue, settings, desk };

#ifdef ST_EMULATOR
  // Test builds for the S3 emulator only (tests/emulator): it has no Wi-Fi,
  // so the queue and updates are driven from the serial port.
  Log.println("[emu] emulator build - no Wi-Fi");
  ProUpdate::begin(queue);
  Features::begin(ctx);
  return;
#endif
  setupMode = (s.wifiSsid[0] == 0);
  if (setupMode) {
    Log.println("[setup] no network saved - starting setup");
    portal.begin();
    desk.wantSetup();
  } else {
    startWifi();
    if (jobStore.mounted() && items.begin()) sched.begin(items, queue, jobStore);
    Online::begin(desk, queue);          // online printing, if switched on
    ProUpdate::begin(queue);             // signed updates (Pro)
    Features::begin(ctx);
    api.attachItems(items, sched);
    api.begin(80);
  }
  showMenu();
}

// ======================================================================
// Running
// ======================================================================

// Watches the saved network in normal mode. It retries for ever and never
// falls back to setup by itself: only BOOT does that (a decision, so a
// router outage can never turn a working unit into an open setup point).
static void serviceWifi() {
  static bool     online      = false;
  static bool     servicesUp  = false;
  static uint32_t downSince   = 0;
  static uint32_t lastKick    = 0;

  const Settings& s = settings.get();
  const uint32_t now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    if (online) return;
    online = true;
    const IPAddress ip = WiFi.localIP();
    Log.printf("[wifi] joined %s, ip %s\n", s.wifiSsid, ip.toString().c_str());
    if (!servicesUp) {
      Scheduler::startClock();          // local time for the history and schedules
      startMdns();
      servicesUp = true;
      Log.printf("[http] http://%s/ and http://%s.local/\n",
                 ip.toString().c_str(), s.hostname);
    }
    if (!Unit::announced(ip, s.hostname)) desk.wantAddresses(ip, s.hostname);
    return;
  }

  if (online) {
    online    = false;
    downSince = now;
    Log.println("[wifi] lost the network - retrying");
  }

  // The driver's own reconnect gives up after some failures; this does not.
  if (now - lastKick > 30000 && now - downSince > 30000) {
    lastKick = now;
    WiFi.disconnect();
    WiFi.begin(s.wifiSsid, s.wifiPass);
  }
}

// BOOT held for 5 s while running: forget the network, restart into setup.
// In setup mode the same hold restarts setup, which reprints the slip.
static void serviceBootButton() {
  static uint32_t downAt = 0;
  if (digitalRead(BOOT_PIN) != LOW) { downAt = 0; return; }

  const uint32_t now = millis();
  if (!downAt) {
    downAt = now ? now : 1;
    Log.println("[boot] BOOT pressed - hold 5 s to forget Wi-Fi");
  } else if (now - downAt >= BOOT_HOLD_MS) {
    forgetWifi();
  }
}

void forgetWifi() {
  Settings& st = settings.get();
  st.wifiSsid[0] = 0;
  st.wifiPass[0] = 0;
  settings.save();
  WiFi.disconnect(true, true);
  Log.println("[boot] Wi-Fi forgotten - restarting into setup");
  delay(300);
  ESP.restart();
}

static void serviceSerial() {
  if (!Serial.available()) return;
  const int c = Serial.read();
  switch (c) {
    case 'W': forgetWifi(); break;
    case 'A': if (!setupMode && WiFi.status() == WL_CONNECTED) {
                desk.wantAddresses(WiFi.localIP(), settings.get().hostname);
                Log.println("[slip] welcome slip queued");
              } else Log.println("[slip] not on a network yet");
              break;
    case 'h': Log.printf("[mem] free %u, largest %u\n", Mem::free8(), Mem::block8()); break;
    case '?': showMenu(); break;
    case '\r': case '\n': case ' ': break;
    default:  Features::serialKey(c); break;
  }
}

void loop() {
#ifdef ST_EMULATOR
  ProUpdate::loop(false);               // no network, and GPIO 0 reads as pressed
#else
  if (setupMode) portal.loop();
  else {
    api.loop();
    serviceWifi();
    sched.loop();
    Online::loop();
    ProUpdate::loop(WiFi.status() == WL_CONNECTED);
  }
  serviceBootButton();
#endif
  if (!setupMode) Features::loop();
  Log.save();
  desk.loop();

  // The printer task found the printer somewhere new. Settings belong to
  // this task, so the save happens here rather than on the printer task.
  IPAddress moved;
  if (queue.takeNewPrinterAddress(moved)) {
    Settings& st = settings.get();
    for (uint8_t i = 0; i < 4; i++) st.printerIp[i] = moved[i];
    settings.save();
    Log.printf("[find] saved printer address %s\n", moved.toString().c_str());
  }

  serviceSerial();
  delay(2);
}
