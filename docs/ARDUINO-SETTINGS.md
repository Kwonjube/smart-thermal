# Arduino IDE settings — original unit and Pro

Board package: **esp32 by Espressif Systems 4.x** (Tools → Board → Boards Manager).
Libraries: **ArduinoJson 7.x**, **Ethernet 2.x** (Library Manager). If a setting that
matters is wrong, the build stops with a message naming it.

**That is all it needs.** Everything else it uses (Wi-Fi, web server, HTTPS, storage,
updates, crypto) comes inside the esp32 board package. Other board packages, such as
"Arduino AVR Boards" (Uno, Nano, Mega), and other libraries can be removed.

## Original unit (ESP32-WROOM-32, 4 MB, no PSRAM)

Open **`SmartThermal/SmartThermal.ino`**.

| Tools setting | Value |
|---|---|
| Board | **ESP32 Dev Module** |
| CPU Frequency | 240MHz (WiFi/BT) |
| Core Debug Level | None |
| Erase All Flash Before Sketch Upload | **Disabled** (keeps Wi-Fi, settings and the online identity) |
| Events Run On | Core 1 |
| Flash Frequency | 80MHz |
| Flash Mode | QIO |
| Flash Size | 4MB (32Mb) |
| JTAG Adapter | Disabled |
| Arduino Runs On | Core 1 |
| Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** — the one change from the board's defaults |
| PSRAM | Disabled |
| Upload Speed | 921600 (115200 if uploads fail) |
| Zigbee Mode | Disabled |

"Sketch too big … Maximum is 1310720 bytes" means Partition Scheme is still "Default 4MB
with spiffs". That menu only sets the IDE's size limit; the real layout comes from the
sketch's own `partitions.csv` (1.75 MB app, 2.125 MB storage). The firmware is about
1.66 MB.

## Pro (ESP32-S3 N8R8: 8 MB flash, 8 MB PSRAM)

First, on the PC: `node SmartThermal/tools/sign_update.js pubkey` (or `keygen` the first
time ever, see `UPDATES.md`), then `node SmartThermal/tools/make_pro.js`.
Open **`SmartThermalPro/SmartThermalPro.ino`** (never `SmartThermal`).

| Tools setting | Value |
|---|---|
| Board | **ESP32S3 Dev Module** |
| USB CDC On Boot | Disabled |
| CPU Frequency | 240MHz (WiFi) |
| Core Debug Level | None |
| Erase All Flash Before Sketch Upload | Disabled. Enabled only for a brand-new board's first upload |
| Events Run On / Arduino Runs On | Core 1 |
| Flash Mode | QIO 80MHz |
| Flash Size | **8MB (64Mb)** |
| Partition Scheme | **8M with spiffs (3MB APP/1.5MB SPIFFS)** |
| PSRAM | **OPI PSRAM** |
| Upload Speed | 921600 (115200 if uploads fail) |

Plug into the port marked **USB-UART**. Flash Size can't be checked by the build: if it is
left on 4MB, the unit restarts over and over with `partition 4 invalid … exceeds flash
chip size 0x400000`. Set it to 8MB and upload again. Wiring and first-boot checks:
`PRO.md`.

## Upload fails ("Write timeout", "Failed to connect")

The build is fine; the computer can't talk to the board. In order:

1. Close the Serial Monitor and anything else using the port.
2. Unplug the board, plug it in, and pick its port again under Tools → Port: a new board
   often gets a different COM number. Windows Device Manager → Ports shows it.
3. No port appears, or it shows a warning: install the driver for the USB chip printed
   next to the board's USB socket: **CP2102** (Silicon Labs CP210x driver) or **CH340**
   (WCH CH340 driver).
4. Use a data cable (many are charge-only), straight into the computer, no hub.
5. Hold **BOOT**, press and release **EN**, then release BOOT, and upload again.
6. Tools → Upload Speed → 115200.

