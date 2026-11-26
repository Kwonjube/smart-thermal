# SmartThermal Pro — wiring and flashing

SmartThermal Pro is the same firmware built for an ESP32-S3 with 8 MB flash and
8 MB PSRAM (Freenove ESP32-S3 WROOM, module N8R8). The original unit is not
affected: it keeps using the `SmartThermal/` sketch.

## Wiring (power off first)

| W5500 pin | ESP32-S3 board pin |
|---|---|
| 3.3V (V) | 3V3 (left header, top) |
| GND (G) | GND (right header, bottom) |
| CS (SCS) | 10 |
| MOSI | 11 |
| SCK (SCLK) | 12 |
| MISO | 13 |
| RST | 9 |
| INT, and 5V if the module has one | not connected |

Never power the W5500 from 5V. Pins 35, 36 and 37 belong to the PSRAM and 19/20 to
USB; don't use them. The Ethernet cable goes to the printer as before.

## Board package

Arduino IDE → Tools → Board → Boards Manager → **esp32 by Espressif Systems 4.x**
(built and tested on 4.0.0; 3.3.x also still builds). Library: ArduinoJson 7.

## Before compiling: your update key

Signed updates over Wi-Fi need your own key built in. In `C:\Git\smart-thermal`:

- **First time ever:** `node SmartThermal\tools\sign_update.js keygen`
- **You already made a key** (0.27.0-s3) and have just replaced the `SmartThermal`
  folder: `node SmartThermal\tools\sign_update.js pubkey`

then `node SmartThermal\tools\make_pro.js`. Keep the backup of the private key. Without
this step the unit works normally but takes updates by USB only. Full steps:
`docs/UPDATES.md`.

## Arduino IDE settings

(Both units side by side: `ARDUINO-SETTINGS.md`.)

Open **`SmartThermalPro/SmartThermalPro.ino`** (not `SmartThermal`). Then, in Tools:

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Disabled |
| Flash Size | 8MB (64Mb) |
| PSRAM | **OPI PSRAM** |
| Flash Mode | QIO 80MHz (default) |
| Partition Scheme | **8M with spiffs (3MB APP/1.5MB SPIFFS)** (this only sets the IDE's size limit; the real layout comes from the sketch's own `partitions.csv`) |
| Erase All Flash Before Sketch Upload | **Enabled for the first upload only**, then Disabled |
| Upload Speed | 921600 (115200 if uploads fail) |

Plug the USB cable into the port marked **USB-UART** and choose its port.

If a setting is wrong, the build stops with a message naming the setting to change
(PSRAM or Partition Scheme). "Sketch too big … Maximum is 1310720 bytes" means the
Partition Scheme was left on "Default 4MB".

**Flash Size can't be checked by the build.** If it is left on the board's default
4MB, the unit restarts over and over with
`partition 4 invalid - offset 0x3d0000 size 0x420000 exceeds flash chip size 0x400000`
and `boot: load partition table error!`. Set Tools > Flash Size to "8MB (64Mb)" and
upload again; nothing else needs changing.

`SmartThermalPro/` is generated: never edit it. Changes go into `SmartThermal/`, then
`node SmartThermal/tools/make_pro.js` remakes it.

## First boot: what to check

1. Serial Monitor at 115200 shows:
   - `Smart Thermal Pro 0.27.0-s4 (ESP32-S3)`
   - `[mem] PSRAM 8192 KB, … KB free` (if it says **NO PSRAM**, PSRAM was not set to OPI PSRAM)
   - `[mem] flash 8 MB`
   - a `[w5500]` line **without** "NOT FOUND" (otherwise check the wiring)
2. The setup slip prints. Join the hotspot **`SmartThermalPro-XXXX`** and set up as usual.
3. The page's heading reads **SMART THERMAL PRO** and the line under it ends **v… Pro**.
4. Print a text, a photo and a QR slip (Settings → Online: the welcome slip).
5. Online: the Pro unit is a new printer to the website, so it appears as a new join
   request in admin. Approve it; it gets its own link and owner code.
