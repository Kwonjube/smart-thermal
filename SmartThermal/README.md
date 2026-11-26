# SmartThermal sketch — where things are

Open `SmartThermal.ino` in the Arduino IDE (board package **esp32 by Espressif
Systems 4.x**, library **ArduinoJson 7**). For SmartThermal Pro, run
`node SmartThermal/tools/make_pro.js` and open `SmartThermalPro/` instead.

**Tools settings for each unit: `docs/ARDUINO-SETTINGS.md`.** The original unit needs
Partition Scheme **Huge APP (3MB No OTA/1MB SPIFFS)**; otherwise "Sketch too big".

| Folder | What |
|---|---|
| `SmartThermal.ino` | Start-up, Wi-Fi, BOOT button, the main loop, serial keys (`W` `A` `h` `?`) |
| `partitions.csv` | The original unit's flash layout (Pro uses `tools/pro-partitions.csv`) |
| `src/core/` | `Config.h` (all site values and pins), settings, log, memory, unit identity, network, the feature registry (`Feature.h`), crypto (`Crypto.h`, PSA) |
| `src/printer/` | ESC/POS, the printer, its link (W5500 cable or Wi-Fi TCP), discovery, raster printing |
| `src/queue/` | The print queue (owns the printer), jobs, history, error codes |
| `src/web/` | The web API (`WebApi.*`) and the log page |
| `src/web/page/` | The page itself, in parts: `WebUI.h` (head and tail), `WebUITemplate.h` (Style menu), `WebUIFuture.h` (drafts, saved, scheduled), `WebUIImage.h` (photos), `WebUIPro.h` (Pro parts, What's new) |
| `src/online/` | Online printing through the website's relay; the unit's identity key |
| `src/setup/` | The setup hotspot and page |
| `src/slips/` | Setup, welcome, owner-code and knock slips |
| `src/items/` | Drafts, saved and scheduled prints |
| `src/update/` | Signed updates (Pro); `UpdateKey.h` holds the owner's public key |
| `src/lib/qrcode/` | QR code encoder (`stqr`, from Project Nayuki's QR Code generator, MIT) |
| `src/features/` | Optional features that are built in (now: `parking-fine/`, `test-bench/`) |
| `feature-ignore/` | Optional features that are **not** built (now: `kiosk/`). Move a folder between the two to switch it: see `feature-ignore/README.md` |
| `tools/` | Not built: page preview, Pro sketch maker, update signer |

`SmartThermalPro/` (next to this folder) is generated from this one: never edit it.
