// Config.h — all site-specific values live here and nowhere else.
// Network settings live in NVS and are set on the setup page.

#pragma once
#include <Arduino.h>

// ---- Firmware ---------------------------------------------------------
// Board package: esp32 by Espressif Systems 4.x (built and tested on 4.0.0).
// 3.3.x still builds: the crypto goes through PSA (src/core/Crypto.h).
#if defined(ESP_PLATFORM)                // (not in the PC host tests)
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION_MAJOR < 3 || (ESP_ARDUINO_VERSION_MAJOR == 3 && ESP_ARDUINO_VERSION_MINOR < 3)
#error "SmartThermal needs the esp32 board package 4.x: Tools > Board > Boards Manager > esp32 by Espressif Systems > Install the latest 4.x."
#endif
#endif
#ifndef FIRMWARE_VERSION          // (the emulator update test builds other versions)
#define FIRMWARE_VERSION "0.27.0-s10"
#endif
// Set by the compiler at build time. Never edit this by hand.
#define FIRMWARE_DATE    __DATE__

// ---- Edition ----------------------------------------------------------
// SmartThermal Pro (v0.26.3): the same source built for an ESP32-S3 with
// 8 MB flash and 8 MB PSRAM (Freenove ESP32-S3 WROOM, module N8R8).
// Chosen by the board selected in the IDE, never by hand:
//   ESP32 Dev Module  -> PRO_BUILD 0, the original unit (sketch SmartThermal)
//   ESP32S3 Dev Module -> PRO_BUILD 1 (sketch SmartThermalPro, made by
//                         tools/make_pro.js with the 8 MB partition table)
// A Pro build is labelled "Pro" only when its PSRAM is actually found
// (Tools > PSRAM: "OPI PSRAM"); without it, it runs like the original.
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #define PRO_BUILD 1
  #define CHIP_NAME "ESP32-S3"
  // Wrong Tools settings stop the build here with a plain message, instead
  // of "Sketch too big" or a unit that boots without its PSRAM (8 Nov).
  // (ST_EMULATOR: the sandbox's S3 emulator build, which has only quad PSRAM.)
  #if (!defined(BOARD_HAS_PSRAM) || !defined(CONFIG_SPIRAM_MODE_OCT)) && !defined(ST_EMULATOR)
    #error "SmartThermal Pro: set Tools > PSRAM to \"OPI PSRAM\" (docs/PRO.md)."
  #endif
  // The Partition Scheme menu only sets the IDE's size limit; the real
  // layout is this sketch's own partitions.csv. "Default 4MB" (the board's
  // default) caps the firmware at 1.25 MB, which Pro does not fit.
  #if !defined(ARDUINO_PARTITION_default_8MB)
    #error "SmartThermal Pro: set Tools > Partition Scheme to \"8M with spiffs (3MB APP/1.5MB SPIFFS)\" and Tools > Flash Size to \"8MB (64Mb)\" (docs/PRO.md)."
  #endif
#else
  #define PRO_BUILD 0
  #define CHIP_NAME "ESP32"
  // Same for the original unit (owner, 25 Nov: "Sketch too big"). The board's
  // default "Default 4MB with spiffs" caps the firmware at 1.25 MB; the real
  // app slot (this sketch's partitions.csv) is 1.75 MB. Only the IDE's limit
  // is wrong, so "Huge APP" is the one setting that lets it through.
  #if defined(ESP_PLATFORM) && !defined(ARDUINO_PARTITION_huge_app)
    #error "SmartThermal: set Tools > Partition Scheme to \"Huge APP (3MB No OTA/1MB SPIFFS)\" (README.md, Arduino settings)."
  #endif
#endif

// ---- Wi-Fi ------------------------------------------------------------
// WROOM-32 is 2.4 GHz only. A 5 GHz-only SSID will never associate.
//
// No network is compiled in. A unit with no saved network starts in SETUP:
// its own hotspot, a setup slip with a QR code to join it, and a setup
// page that opens by itself. Holding BOOT for 5 s while running forgets
// the saved network and returns to setup.
#define WIFI_SSID     ""
#define WIFI_PASSWORD ""

// Setup hotspot: this prefix plus the last four hex digits of the unit's
// MAC, so every unit's name differs. Its password is generated once per
// unit and kept in a namespace a factory reset does not touch, so the
// label on the case stays true for the life of the unit.
#if PRO_BUILD
  #define SETUP_AP_PREFIX "SmartThermalPro-"
#else
  #define SETUP_AP_PREFIX "SmartThermal-"
#endif

// The BOOT button (GPIO 0). Read only while the firmware is running:
// held during power-up it puts the ESP32 into its flashing mode instead.
#define BOOT_PIN      0
#define BOOT_HOLD_MS  5000

// ---- Printer ----------------------------------------------------------
// From the POS-8370 self-test slip: static IP, DHCP disabled, port 9100.
// Confirmed on hardware: printer 192.168.11.100, gateway 192.168.11.1.
#define PRINTER_IP_A 192
#define PRINTER_IP_B 168
#define PRINTER_IP_C 11
#define PRINTER_IP_D 100

#define PRINTER_PORT 9100

// How long to wait for the printer to accept a TCP connection.
#define PRINTER_CONNECT_TIMEOUT_MS 4000

// ---- Printer link -------------------------------------------------------
// 1 = W5500 Ethernet, cabled straight to the printer.
// 0 = Wi-Fi TCP through the router, as in every build before v0.7.1.
//
// A compile-time switch rather than a setting, because the two are
// different hardware and a unit is built for one of them. Flip to 0 to
// fall back if the W5500 is not wired yet.
//
// WHY THE W5500 NEEDS NO ROUTING WORK
// The Arduino Ethernet library drives the W5500's OWN hardware TCP/IP
// stack. It never touches the ESP32's lwIP stack or its routing table, so
// the Wi-Fi LAN and the printer cable are two networks that cannot see
// each other - even if their addresses overlap. The printer can keep
// whatever address it already has; nothing needs moving onto the Wi-Fi
// subnet. The W5500 simply takes a spare address on the printer's subnet.
#define PRINTER_LINK_W5500 1

// W5500 wiring.
#if PRO_BUILD
  // ESP32-S3: its default SPI pins, side by side on the Freenove board's
  // left header (9-13). The S3 has no GPIO 23; 35-37 belong to the PSRAM
  // and 19/20 to USB, so none of those may be used.
  #define W5500_CS   10
  #define W5500_MOSI 11
  #define W5500_SCK  12
  #define W5500_MISO 13
  #define W5500_RST  9
#else
  // ESP32: its default VSPI pins.
  #define W5500_CS   5
  #define W5500_RST  4
  #define W5500_SCK  18
  #define W5500_MISO 19
  #define W5500_MOSI 23
#endif

// ---- Time -------------------------------------------------------------
// POSIX TZ string. The sign is inverted by convention: UTC+8 is "-8".
// Perth (AWST) has no daylight saving, so a single offset is enough.
// Melbourne/Sydney would be "AEST-10AEDT,M10.1.0,M4.1.0/3".
#define TIMEZONE  "AWST-8"
#define NTP_SERVER_1 "au.pool.ntp.org"
#define NTP_SERVER_2 "pool.ntp.org"

// Online printing (v0.21): the website's printer relay. The unit connects
// out to wss://RELAY_HOST RELAY_PATH. Fixed since v0.26: Settings no longer
// has a relay address field, and an old saved host is ignored.
#define RELAY_HOST "print.justifiedsystems.com.au"
#define RELAY_PATH "/relay/connect"

// Signed updates (SmartThermal Pro, v0.27.0-s3): where the unit looks for
// a newer version, daily. Files there are made by tools/sign_update.js and
// accepted only if signed with the key in UpdateKey.h, so this address
// decides where updates come from, never whether they are trusted.
// Never the relay's admin host. See docs/UPDATES.md.
#define UPDATE_URL "https://justifiedsystems.com.au/lab/smart-thermal/updates/pro/latest.json"


