# Smart Thermal — Handover

**State on 23 Dec 2026:**
- **0.27.0-s10 (23 Dec, night), built and tested in the sandbox, with the owner to publish and flash (both units):** "No gaps" and direction on the paper. Section 20.2. **Not yet proven on paper: the extra cut uses `GS V 1`, a command never sent to these printers before.**
- **Confirmed by the owner (23 Dec, 17:22):** s9 is flashed and "working as expected"; the Movie coupon is clear on paper (photo). It measured 19 mm of blank paper above it (ruler photo). s9 is published on GitHub (1c35d71), followed by the website chat's relay review (bb90baf).
- **Relay 0.28 is live** (website chat's notes, 23 Dec: `check-live.mjs` 15 passed), so 0.26 and 0.27 are live too. The review added `SHARE_QUEUE = 2`: at most 2 template requests wait at one printer. It is in this repository from s10; **don't deploy an older copy.**
- **From the website chat's notes (23 Dec):** `admin.justifiedsystems.com.au` is now the `site-admin` Worker (v1.0.3), which reaches the relay through a private service binding; the relay code stays in this repository. A demo release is one file: replace `lab/smart-thermal/demo/index.html` through GitHub or the desktop, **never "Upload to Lab"** (it would delete the project page and screenshot).
- **Open, reported in those notes: "The printer restarting every 3 minutes (printalotl) belongs to the printer chat."** Not looked into: no log seen. The firmware restarts itself only on request (reset, clear storage, setup, an update), never on a timer. Ask the owner for `/log` (the `===== start:` lines give the reason).
- **0.27.0-s9 (23 Dec, evening), flashed and published. Contains s6 to s8.**
  - **Test bench removed** (owner, 23 Dec: limit tests complete): moved to `feature-ignore/test-bench/`. Its core hooks (`runOnPrinterTask()`, `restMsFor()`, `restAfter()`) stay, unused, so it can come back.
  - **Fixed from s8:** through the website, reopening a photo already in a design ("Change look or outline", "Cut out or trace") was blocked by the relay's page rules (`connect-src 'self'` refuses `fetch()` of a `data:` address). It now loads as an image. **Rule: never `fetch()` a `data:` or `blob:` address in the page.** New `tests/csp_test.js` runs the designer under the relay's and the demo's real page rules.
  - **Sizes (4.0.0):** original 1,796,878 of 1,835,008, about 37 KB left.
  - **Release steps given to the owner (23 Dec):** 1 publish the zip with GitHub Desktop; 2 send `website-handoff-0_27_0-s9.zip` (relay 0.28 + demo) to the website chat; 3 deploy the relay; 4 flash both units; 5 the paper checks in section 20 and 20.1.
  - **Pipeline after that (order proposed, not yet approved):** 1 long online photos on the original unit (split or store, end of section 19); 2 settings backup and restore, simple and entire (section 17); 3 Waiting list and names on the original unit (section 17); 4 remote management from the admin portal (section 17); 5 Pro: Extract text by OCR; 6 speech palm cards, dated templates drawn by the Pro, kiosk decorations. Decision still open: Wi-Fi updates on the original unit (section 17, A).
  - **Discrepancies (23 Dec):** `docs/PROTOCOL.md` still gives `print…/admin` as the admin page (lines 30 and 196) and lacks `/_r/templates`; the owner has not yet said to correct it. `UpdateKey.h` in the repository holds the owner's real public key, not the empty placeholder that section 16 describes, so no `pubkey` step is needed before building the Pro.
- **0.27.0-s8 (23 Dec), replaced by s9 the same day:** designer zoom, photos as symbols with eight looks, Private/Visible/Public templates, templates from other printers. Section 20.1. Contains s7. **Sharing between printers also needs print relay 0.28 deployed** (in `relay/`, not deployed; the website chat should review it first).
- **0.27.0-s7 (23 Dec), replaced by s8 before the owner reported back: templates and the designer.** Seven coupon starters, Reminder, Recipe and Photo strip; a full designer; templates kept on the printer. Section 20. Not yet seen on paper or on real hardware.
- **Admin portal (owner, 23 Dec: "I believe that's done"):** not checked from here. The brief is `claude/ADMIN-PORTAL-BRIEF.md`; confirm what was built before relying on it.
- **Public repository:** `https://github.com/Kwonjube/smart-thermal`. On 23 Dec it held 0.27.0-s5 (commit 58ed9ea); **s6 was not there.** s7 was built from s5 with s6's change put back from the 26 Nov chat.

**Earlier (26 Nov):**
- **0.27.0-s6 (26 Nov), built and tested in the sandbox:** "Try anyway" tick on the photo card after an online "too long for the printer" (original unit): the unit decides instead of the page's guess. Owner's first bench results and the sharpened understanding of the online limit: section 19.
- **0.27.0-s5 (25 Nov, evening), built and tested in the sandbox:** the **Test bench** feature (`src/features/test-bench/`, Settings → Test bench) for the limit tests in the checklist Sheet. Section 19. To move to `feature-ignore/` when testing is done.
- **Owner, 25 Nov 17:11:** the new original unit is set up; the Pro is being upgraded (SmartThermalPro folder replaced). The owner publishes to GitHub himself (GitHub Desktop; routine in section 1). Deliver one full zip per version; commit bundles are no longer sent (26 Nov). Never push from here. **26 Nov:** both units flashed with 0.27.0-s5; s5 published by the owner.
- **0.27.0-s4 (25 Nov), built and tested in the sandbox, with the owner for preview then flash (both units):** test-only code culled, sources in named `src/` folders, optional features as folders (`src/features/` built in, `feature-ignore/` not built; **kiosk moved to `feature-ignore/`**), crypto ported to PSA so it builds on **esp32 board package 4.x** (4.0.0 tested; 3.3.x still builds). Photo dials reduced to Brightness. See section 18. The owner must replace the `SmartThermal` folder (not merge) and, if a Pro key was made, run `sign_update.js pubkey` before building Pro.

**Earlier state (26 Oct–25 Nov):**
- **Firmware:** v0.26.2 = 0.26.0 + Flip + QR last on slips (0.26.1's printer command reverted), built and tested in the sandbox, with the owner for preview review (`dist/preview.html`) before flashing. 0.25.0 confirmed working on paper ("Great, we got there").
- **Relay:** 0.24 live. **Relay 0.26 written and tested locally** (`SmartThermal-relay-0_26.zip`, 26 Oct): knock device and location, the "Information collected" note, the owner page with the printer link QR and Turn off. Waiting for the website chat's review, then the owner deploys. Use Turn off only once the printer runs 0.26.
- **In the wild (5 Nov):** the owner's printer shows "online · v0.26.2", so 0.26.2 is flashed. Relay 0.26 deploy still to confirm.
- **SmartThermal Pro (started 5 Nov):** a second build for the ESP32-S3 N8R8 (8 MB flash + 8 MB PSRAM). Anything that needs PSRAM is labelled **Pro**. The 4 MB unit must not be disturbed. See section 16.
- **Repository received 8 Nov** (`git_repo.zip`): last commit a6dd016 (26 Oct, 0.26.0 firmware + relay 0.26); 0.26.1/0.26.2 files copied in but not committed; stale `Audit.cpp/.h` (removed in 0.25) still committed and compiled; relay 0.26 committed without its CHANGELOG entry; `docs/AUDIT.md` missing. The stage 1b package fixes all four (the owner deletes the two Audit files in GitHub Desktop). Whether relay 0.26 is **deployed** is still unconfirmed.
- **Relay 0.27 prepared (8 Nov), not deployed:** adds `'wasm-unsafe-eval'` to the printer-page CSP for Pro OCR. Tested in Chromium (old policy blocks WebAssembly, new allows it in page and worker, eval still blocked). For the website chat to review; deploy with the OCR release.
- **Pro stage 1 flashed and working (owner, 8 Nov):** "printalotl · online · v0.26.3 Pro".
- **Pro stage 2 confirmed on paper (owner, 14 Nov):** online photo 576 × 1268 (159 mm, 89.2 KB) and a 576 × 3200 picture (400 mm, 225 KB), each printed as one job "without issue at all". Names and signed updates (stage 3) not yet reported.
- **14 Nov:** the owner is building a second **original (non-Pro)** unit, wired with the original pins (section 5).
- **25 Nov, owner's new requests (discussed, not built):** (1) back-port to the original unit the Pro improvements that fit its memory; (2) config export/import/load in Settings and remotely from the admin portal, as a "simple config" and an "entire config"; (3) remote upgrade from admin, and whether the original unit can update over the air; (4) whether an entire config can include the partition table; (5) comparison tests between the two units; (6) templates and the designer on both units. Proposed answers and order in section 17; three decisions asked of the owner. Comparison charts made: `docs/test-charts/T1-159mm.png` (576 × 1268), `T2-400mm.png` (576 × 3200), `T3-910mm.png` (576 × 7280, 511.9 KB, just under Pro's 512 KB), with the original unit's 96 KB part breaks marked.
- **8 Nov, 20:01:** the owner copied stage 3 into the local repository and will flash and test, then push. The public GitHub copy is only a showcase of the basic unit: don't spend effort on it. Relay 0.27 is **not** needed until Pro extract (stage 5); names, Waiting list and updates work with the current relay. The website update folder is not needed to test updates (Settings → Updates → Install a file).
- **Pro stage 3 = v0.27.0-s3 (8 Nov), with the owner for preview, then flash:** signed updates over Wi-Fi (`docs/UPDATES.md`; the owner must run `sign_update.js keygen` once before compiling, and the website chat must host `/lab/smart-thermal/updates/pro/`), names on online prints (owner's request, 8 Nov), Preferences "Show my name on prints" and a "More settings" note online.
- **Pro stage 2 = v0.27.0-s2 (8 Nov), with the owner for preview, then flash:** pictures held whole in PSRAM (one job up to 512 KB, about 90 cm, sent in 96 KB pieces, home and online), the **Waiting list** (hold, release, cancel, move up; `/api/queue`; see section 16), prints wait up to 24 h for paper/cover/power, **What's new** link, firmware `CHANGELOG.md`. Tests: all repository page tests, new `tests/pro_test.js` (Playwright, 23 checks) and the emulator queue scenario (`tests/emulator/`) pass; the pieced HTTP upload and `/api/queue` handlers are untested on hardware (no Wi-Fi in the emulator) — first paper test.
- **Pro stage 1 = v0.26.3 (8 Nov):** 0.26.2 on the S3 with no new features. Both builds compile; the Pro build boots in the S3 emulator (PSRAM 8 MB found, storage mounted, setup mode). With the owner to wire and flash (`docs/PRO.md`). The 4 MB unit does not need 0.26.3.
- **Demo:** live at `justifiedsystems.com.au/lab/smart-thermal/demo/` (0.24.0 build). It can be refreshed from `dist/demo.html`.

- **Repository:** `smart-thermal` on GitHub, published with GitHub Desktop; the owner is new to git (owner's PC: `C:\Git\smart-thermal`). First commit 24 Oct ("Smart Thermal 0.24.2", 122 files, includes the owner's `partitions.csv`). MIT licence (Justified Systems). The README has a clickable demo screenshot (`docs/images/demo.png`).
- **Relay secrets:** the first deploy from the repo moves `ADMIN_EMAIL`, `ACCESS_TEAM_DOMAIN` and `ACCESS_AUD` to Worker secrets (`cd relay`, `npx wrangler deploy`, then three `npx wrangler secret put`). Check this was done before any other relay work.

To start a new chat, give it this file and the repository.

---

## 1. The owner and how to work

- **Brief, in the owner's words:** the purpose is *to quickly print clear physical lists*. Keep designs simple and easy to follow; be cautious about changing the UI or drifting from that purpose.
- **Replies:** brief, concise, executive style. The owner asks for detail when needed. Ask when a choice is genuinely the owner's; otherwise take the sensible default and say so.
- **Work in small, tested steps.** Every UI change goes to the owner as `dist/preview.html` first. The owner flashes only after approving it. Paper tests come last.
- **When the owner asks for a revert, revert;** don't reinvent (lesson of 24 Oct).
- **Owner:** in Perth (AWST, UTC+8). Printer name "printalotl".
- **Owner's visual taste, learned the hard way:** plain controls that match the page. Tabs were tried and rejected ("ugly"). The level and Future buttons are styled like the page's drop-downs. Avoid designs that read as "an accommodation for my words".

**Division of work**
- **This project:** the firmware, the printer's web page (the same page visitors see online), the preview/demo generator, and the relay code (`relay/`).
- **The website chat** (a separate chat; Cloudflare Pages): the main site, hosting the demo, and Pages headers. It reviews relay changes before the owner deploys.
- **The owner:** uploads the raw sketch files with the Arduino IDE (GitHub is only a public copy for people who want to build it themselves; deliver zips, don't push). **Owner's repository routine (26 Nov):** `C:\Git\smart-thermal` with GitHub Desktop; no command-line git. Per version: delete everything there except `.git`, extract the whole zip's contents in, commit in GitHub Desktop, push when ready to publish. So send **one full zip per version**; commit bundles and patches are not used. Flashes the ESP32, deploys the relay (`npx wrangler deploy`), and passes `dist/demo.html` to the website chat, renaming it to `index.html`.

**Workflow**
1. Change the code in `SmartThermal/` (page = `src/web/page/WebUI*.h`; map in `SmartThermal/README.md`).
2. `node SmartThermal/tools/build_pages.js` builds `dist/preview.html` and `dist/demo.html`.
3. The owner reviews `preview.html`. It opens by double-click, with a Home/Online view switch and virtual paper.
4. Compile and run the tests (section 12).
5. The owner flashes the firmware and gives `demo.html` to the website chat. Deploy the relay only if `relay/` changed.

---

## 2. Open items, in order

1. **Review and flash 0.26.0**, then check on paper:
   - Settings: no relay address field; Kiosk sits below Online; QR codes show for "Anyone with the link" and "Owner page".
   - Future → Drafts: the **QR** button shows the draft link as a QR code.
   - On a phone: **Take photo** opens the camera.
   - **Storage and reset:** the storage line shows real figures. Expect it near full (open item 3).
2. **Relay 0.26: review, then deploy** (`relay/src/index.js`; the CHANGELOG entry and review note are in the relay zip):
   - The `device-request` notice adds `dev` (`deviceKind(ua)`, e.g. "iPhone, Safari", stored in the new `devices.kind` column) and `loc` (Cloudflare city, region and country).
   - The ask page has the "Information collected" note.
   - Owner page `/p/<code>-a` (already worked without Extra secure):
     - the device type is shown on each row;
     - the printer link and its QR (`/p/<code>/api/qr.svg`; this page alone allows `img-src 'self' data:`);
     - **Turn off online printing**, with a confirm page and a one-time form token. It sends `{"t":"owner","a":"off"}`, sets `paused = 1` and is logged. If the printer is offline it says so instead.
   - Known limit: iPadOS reports itself as a Mac.
   - Tested with a local SQLite stand-in for the ask → knock notice, owner login, owner page, confirm, and Turn off flows. Not yet run under `wrangler dev`.
2a. **Selfies printed mirrored:** the phone saves them that way (iPhone "Mirror Front Camera", Samsung "Save selfies as previewed"); the page already applied EXIF orientation. **0.26.1 adds a per-photo Flip button** next to Crop. It mirrors after rotation, a crop follows it, it applies to Extract text too, and Reset clears it. Owner to confirm.
2b. **PP-7600X (80 mm) prints slip QR codes blank; photos of QR codes print.**
   - 0.26.1 tried `ESC J 0` after every image. It made no difference, the owner saw the connection drop, and it was **reverted in 0.26.2**. Printer code is now byte-identical to 0.26.0. (Note: link resets with that printer also appear in the 0.26.0 log at 20:01, before the change.)
   - 0.26.2 prints the QR exactly as a photo is printed: as the **last job of every slip, with the feed and cut**. No new printer commands. Slip layout changed: the QR is at the bottom, under a "Scan…" line.
   - Owner to confirm on both printers.
3. ~~Print from storage (testing switch)~~ — **removed in 0.27.0-s4** (owner, 25 Nov: test-only code goes).
4. **Welcome-slip checks (from 0.24.1, still to confirm):** prints once with a QR code; `/log` shows `[slip] welcome online queued` / `printed`, or `not printed: <why>`, never a loop.
5. **Online drops.** The relay log shows "Printer's last drop: link closed without a goodbye" every 1–5 hours, each reconnecting within seconds; one 504 seen. Watch only.
6. **Printer stops answering after long idle (parked by the owner).** The keep-awake phantom print was **removed in 0.27.0-s4** (owner: "no one tests it like that now"). If the problem returns, look again with fresh evidence.
7. **0.27 (the rest of the big update):** ~~templates (Recipe, Reminder, Voucher, Photo strip), the designer, stored fonts~~ **built in 0.27.0-s7 (section 20)**; the owner's request of 23 Dec replaced "never a free-form canvas". Still to do: speech palm cards; more kiosk decorations and a MacBook dry run; Extract text tuning (the owner will supply real screenshots and handwriting samples; handwriting stays layout-based, no OCR).
8. ~~Lend-out switch-over~~ — done differently: the trainer and bench are **gone** in 0.27.0-s4 (no switches left). The acceptance tests (section 9) still apply.
9. **Profiles for another printer or roll: dropped** (owner, 26 Oct: another model worked with no issues).

---

## 3. Rules that must keep holding

- The firmware must **never link to, print or call** the relay's admin host (`admin.justifiedsystems.com.au`).
- **Settings are local-only.** Requests carrying `X-Via-Relay` (all relay traffic) get 403 on settings, system (all of `/api/system/*`, including storage, clear and reset), logs, raw print, history clear, kiosk set-up, clock POST and `/api/online`. The relay also refuses those paths itself.
- The **owner code** appears only on paper and in home-network Settings. The relay stores only SHA-256("smartthermal-owner-v1:"+code).
- Online visitors never receive home-network addresses (printer IP and port, unit IP, RSSI).
- **Demo:** anything not for the public goes between `<!--home-only-->` and `<!--/home-only-->`. Never edit `demo.html` by hand.
- **Levels:** a control hidden by the device's level reverts to its plain value, so a hidden choice never changes a print.
- **A slip never prints in part.** Make everything that can fail (the QR code) before queuing anything.
- **The record of work owed is never destroyed until it is done** (see invariant 9).
- **No extra libraries** beyond ArduinoJson 7 and Ethernet (the ESP32 core's own HTTPClient, Update/OTA and Mbed TLS / PSA Crypto are part of the core). A feature that needs one says so at the top of its `.cpp` and in `feature-ignore/README.md`.
- **Features are folders** (0.27.0-s4): nothing outside a feature's folder may refer to it; it registers itself (`src/core/Feature.h`). `src/features/` is built, `feature-ignore/` is not.
- **Crypto only through `src/core/Crypto.*` (PSA)**, never the legacy `mbedtls_ecdsa`/`ecp`/`sha*` calls (removed in Mbed TLS 4). No downloads in the page from anywhere but the unit itself. (OCR was rejected on the 4 MB unit; on Pro, from 8 Nov, the OCR reader is served from the unit's own flash.)
- Keep "Erase All Flash Before Sketch Upload" **disabled**. The owner's `partitions.csv` sets the partitions.
- Nothing secret goes in the repository. The relay's `ADMIN_EMAIL`, `ACCESS_TEAM_DOMAIN` and `ACCESS_AUD` are Worker secrets.
- The owner's test photo stays out of the public repository (the `bayer.*` test vectors are excluded).

---

## 4. Repository

| Path | What |
|---|---|
| `SmartThermal/` | Arduino sketch: firmware and page. Folder name must match the `.ino`. Since 0.27.0-s4: `SmartThermal.ino` + `src/<area>/` (map: `SmartThermal/README.md`), `src/features/` (built-in features), `feature-ignore/` (features not built: kiosk, emulator-bench, test-bench since 0.27.0-s9). |
| `SmartThermal/tools/build_pages.js` | Assembles the page exactly as `WebApi::handleIndex()` sends it, then adds the pretend printer. Writes `dist/preview.html` and `dist/demo.html`. The demo strips home-only blocks and fails on forbidden strings. |
| `SmartThermal/tools/fakeunit.js` | The pretend printer, shared by the preview, the demo and `tests/mock.js` |
| `SmartThermal/tools/make_pro.js` | Makes `SmartThermalPro/` from `SmartThermal/` (all folders but `tools/`) with `tools/pro-partitions.csv`. Run after every source change. |
| `SmartThermalPro/` | **Generated** Pro sketch folder. Never edit by hand. Exists because the IDE always uses the sketch folder's own `partitions.csv`. |
| `relay/` | Cloudflare Worker: `src/index.js`, `wrangler.jsonc`, `README.md`, `CHANGELOG.md`, `scripts/check-live.mjs` |
| `tests/` | `mock.js` + page tests; `host/` scheduler, pieces and compression harnesses; `relayhost/` relay-session harness; `relay/relay.js` stand-in relay; `liverelay/` test hook for the real relay |
| `docs/` | This file, `PRO.md` (Pro wiring and flashing), `AUDIT.md` (optimisation and printing audit, 25 Oct; closed), `PROTOCOL.md`, `LIVE-RELAY-BRIEF.md`, `DEMO-HOSTING.md` |

---

## 5. Hardware and build

| Item | Value |
|---|---|
| Printer | POS-8370 / 80-VI-UL, firmware V1.3, 576 dots / 72 mm / 203 DPI, cutter `GS V B 0`. Another model also tested fine (26 Oct). |
| Printer power | 24 V 1.5 A (36 W), possibly marginal |
| Controller | ESP32-WROOM-32 (D0WD-V3), 4 MB flash, **no PSRAM** |
| Link | W5500 Lite over SPI, cabled direct to the printer. **Original (ESP32):** CS 5, RST 4, SCK 18, MISO 19, MOSI 23. **Pro (ESP32-S3):** CS 10, MOSI 11, SCK 12, MISO 13, RST 9. Both: 3.3V → 3V3, GND → GND, INT and any 5V pin unconnected. Set in `Config.h` by `PRO_BUILD`. |
| BOOT | GPIO 0. Hold 5 s **while running** to forget Wi-Fi and return to setup. Held at power-up, it enters flashing mode. |
| Printer IP | Discovered automatically. Bench `192.168.11.100`, factory `192.168.1.100`. |
| Build | **esp32 board package 4.x** (4.0.0 tested, 25 Nov; 3.3.x still builds; older stops with an `#error`), ArduinoJson 7.4, Ethernet 2.x. The owner's `partitions.csv`: app 1.75 MB (`0x1C0000`), LittleFS 2.125 MB, coredump 64 KB, no OTA. 0.26.0 is 1,631,733 bytes (about 200 KB spare), RAM globals 82,246 bytes. |
| NVS namespaces | `thermal` (settings; `chunk` removed on save since 0.27.0-s4), `unit` (hotspot password, announced address, time zone, `fmt` = format storage at next boot; `store` is a dead key from 0.26), `online` (key, code, url, owner code, welcome key, config), `themes` (parking-fine feature), `kiosk` (kiosk feature). `thermprof` and `trainer` are dead keys from the removed trainer (harmless; factory reset clears them). |
| Build switches (`src/core/Config.h`) | `PRINTER_LINK_W5500 1`, `RELAY_HOST`/`RELAY_PATH`, `TIMEZONE "AWST-8"`, `UPDATE_URL`. Features: by folder (section 18). Test builds only: `ST_EMULATOR`, `ST_CRASH_AT_BOOT`. |

**Tools settings for both units: `docs/ARDUINO-SETTINGS.md`** (added 25 Nov after the owner hit "Sketch too big" on the original unit with the board's default Partition Scheme; since then the original unit's build also stops with a plain `#error` unless Partition Scheme is Huge APP).

**"Sketch too big … Maximum is 1310720 bytes"** (owner, 8 Nov, Pro): Partition Scheme left on the S3's "Default 4MB". The IDE's size limit comes from that menu even though the real layout is the sketch's `partitions.csv` (the 4 MB unit's builds pass only because the owner uses "Huge APP"). Pro needs "8M with spiffs (3MB APP/1.5MB SPIFFS)". Since 8 Nov, `Config.h` stops a Pro build with a plain `#error` when the Partition Scheme is not `default_8MB` or PSRAM is not OPI (`BOARD_HAS_PSRAM` + `CONFIG_SPIRAM_MODE_OCT`); boot logs a warning if the flash header is under 8 MB. **Flash Size is not visible to the compiler** (`build.flash_size` only reaches esptool), so a 4MB setting can't be caught at build time: the bootloader then loops on "partition 4 invalid … exceeds flash chip size 0x400000" (owner, 8 Nov) before the app runs.

**"A fatal error occurred: This chip is ESP32-S3, not ESP32"** (owner, 8 Nov): the IDE still had ESP32 Dev Module selected. Open `SmartThermalPro/SmartThermalPro.ino` and set the board and options in `docs/PRO.md`. esptool stops before writing, so nothing is changed on the board.

USB upload errors such as "Serial data stream stopped" come from the cable or port, not the firmware. Lower the upload speed to 115200, try another cable or port, close the Serial Monitor, and hold BOOT while "Connecting…" shows.

---

## 6. The web page

**Composition.** `handleIndex()` sends, in order: `WEB_UI_HEAD` (WebUI.h), `WEB_UI_TEMPLATE`, `WEB_UI_FUTURE`, `WEB_UI_IMAGE`, `WEB_UI_PRO`, then each built-in feature's `page()` block (0.27.0-s4: `PARKING_FINE_PAGE`; with the kiosk moved in, `KIOSK_SETTINGS`), then `WEB_UI_TAIL` (WebUI.h). Feature Settings sections are inserted into `#featureSettings` at DOMContentLoaded. Separate pages: setup (`SetupPage.h`, hotspot mode), the log (`LogPage.h`), and the kiosk (`/kiosk`, only when the kiosk feature is built).

**Through the website.** `window.BASE` = `/p/<code>`, and `fetch` is patched to prefix it; `window.REMOTE` is true. Status polls every 15 s, draft watch every 15 s, and the gap between parts is 2 s. The preview/demo set `window.SHOW_AS_ONLINE`.

**Levels (v0.24, approved: "balancing is perfect").**
- **The control:** a button at the far right of the header (bars + name + chevron) opens Basic / Standard / Advanced / Expert.
- **Mechanism:** elements carry `lv2` / `lv3` / `lv4`, and `body.L1..L4` hides them (CSS in WebUI.h).
- **Storage:** per device, in `localStorage.level`. A new device starts on Basic; a device that already has `prefs` or `kiosk` starts on Expert.

| Level | Shows |
|---|---|
| Basic | Title, printer light, text box, Print text |
| Standard | + align, size, cut, wrap, text preview, Save + Saved drawer, Recent prints, Preferences, header subtitle |
| Advanced | + Style menu (themes, From image), photos (width, type, rotate, crop, extract, Take photo on phones), drafts, Schedule, Feed & cut, Future button, other printers, online status line |
| Expert | + photo Brightness (the only dial since 0.27.0-s4), photo info lines, Settings (home only) |

- **Reverting:** hidden text choices revert to plain (style plain, left, M, cut on, wrap on). A hidden Brightness reverts to the printer's default (`levelchange` event). Contrast, gamma and threshold are the printer's saved defaults (`/api/settings`), no longer dials.
- **Auto-List:** pasting a list switches the style to List only from Advanced up.
- **Header:** Future (left), then Level (far right), as plain `.hbtn` buttons.

**Settings (0.27.0-s4 order):** printer and network (Paper, Printer IP, Port, Hostname, Auto cut, Debug; **Chunk rows removed**, always automatic) … **Online printing** (no relay address field: the host is fixed to `RELAY_HOST`; an old saved `host` is removed on save), with the link, owner code, owner page link and two QR codes ("Anyone with the link", "Owner page") → feature sections (**Kiosk** when built) → **Storage and reset** (home only, hidden from the demo):
- storage line (used / total / free, "Nearly full" under 64 KB);
- **Clear storage** (one confirm): removes drafts, templates, saved and scheduled prints, print history and the saved log; settings stay. Sets NVS `unit/fmt`, restarts, formats LittleFS before mounting.
- **Factory reset** (two confirms): erases all NVS (Wi-Fi, settings, identity key, owner code) and formats storage. The unit starts setup again and appears in admin as a new device (new key).

**QR codes (v0.26).** `GET /api/qr.svg?t=<text up to 200 chars>` (home and online) returns an SVG made by `stqr`. The page uses `window.qrSrc(text)` (prefixes `window.BASE` online) and `window.showQr(url, title)` for a popup. The preview/demo use a placeholder.

**Settings vs Preferences.** Settings (this printer) are home-network only. Preferences (this device) are kept in `localStorage.prefs`.

**Drafts (owner's option C).** Drafts save only with "Update draft". A bar shows "all changes saved" or "unsaved changes" (red), with Close. Leaving with unsaved changes asks first. Other people's updates load automatically only when there are no unsaved changes; otherwise "Load theirs". "Copy link" copies the printer link + `#draft-<id>`; **QR** (v0.26) shows it as a QR code.

**Saved / Future.** Limits are drafts 10, saved 20, scheduled 8. Only one stored picture, across all items. Scheduling runs on the unit (`Scheduler`): missed prints catch up once; a failed print retries twice, 5 minutes apart.

**Image printing (v0.25; the 0.26 storage switch was removed in 0.27.0-s4).**

| Route | How it is sent | Limit |
|---|---|---|
| Home photo (Photo type) | `/api/print/raster`, Atkinson, uncompressed, as in 0.18 | One job up to 96 KB (about 170 mm); longer goes in 96 KB parts. If it can't fit, the unit closes the online link (make-room) and the page's retry fits. |
| Home Text & drawings | `/api/print/rasterz`, thresholded, Heatshrink | About 64 KB compressed with the link up; raw up to 512 KB (about 910 mm) in one job. |
| Online, any type | `/api/print/rasterz`; photos use Bayer 8×8 (tones 24–232) | About 48–59 KB compressed. Raw up to 512 KB. |

- **On the unit (memory route):** the upload is held in pure IRAM (about 35 KB, 32-bit access only), one ordinary block, or up to 8 pieces; ordinary free memory never drops below 16 KB (`KEEP_FREE`). A compressed image is verified whole, held compressed and decoded while printing.
- **Memory figures:** `Mem.h`: `free8`/`block8` = `MALLOC_CAP_8BIT`; `Mem::probeIram()` at boot. Never use `ESP.getFreeHeap()`/`getMaxAllocHeap()` for decisions.
- **Status:** `system.rasterz`, `system.photoRoom`, `system.features` (always present since 0.27.0-s4).
- **Other image routes are unchanged:** styled text and From image (48 KB parts at home, 24 KB online), kiosk, scheduled slips.

**Take photo (v0.26).** On touch devices (`pointer: coarse`) a Take photo button opens the camera (`capture="environment"`); the picture then goes through the normal photo card.

**Printing feedback.** Every print ends with "Printed ✓ (job #N)" or "Did not print: <reason>".

---

## 7. Online printing

**Relay.** One Cloudflare Worker plus one SQLite Durable Object (hibernation API).
- **Addresses:** `print.justifiedsystems.com.au` is for printers and visitors (hardcoded in the firmware as `RELAY_HOST` since 0.26). `admin.justifiedsystems.com.au` is the admin, behind Access.
- **Limits:** request body 160 KB; 90 s per request (504, close 1011).
- **Blocked paths:** `/api/settings`, `/api/system`, `/api/print/raw`, `/api/jobs/clear`, `/api/online`, `/log`, `/setup`, plus POST to `/api/kiosk` and `/api/clock`.
- **Headers:** the relay applies its own CSP to printer pages and drops Location, Set-Cookie, Content-Disposition and ETag.

**Activity log (relay 0.23.1/0.24).** Connects and drops with reasons; admin actions; failed and slow requests; flood guard (×N, 20 lines/min cap); 30 days or 3,000 lines; `/log.txt` on the admin host.

**Protocol v1** (`docs/PROTOCOL.md`; live details in `docs/LIVE-RELAY-BRIEF.md`).
- **Messages:** challenge → hello (signed) → state `pending | on | declined | off` (+ code, url). Then req (+ binary body) → res + binary + end. Also notice `device-request`, newcode, and text `ping`/`pong` every 45 s; 120 s of silence means reconnect.
- **Added in 0.26 (firmware ready, relay pending):**
  - notice `device-request` may carry `dev` (≤ 47 chars) and `loc` (≤ 63 chars); older relays omit them and the slip leaves those lines out.
  - `{"t":"owner","a":"off"}` from the owner page: the unit saves online printing off, logs "turned off from the owner's page" and closes the link.
- **Close codes:** 1008 = hello rejected (wait 5 minutes); 1013 = too many join requests (wait at least 10 minutes). Backoff 2 s to 5 minutes, +25 % jitter; after a decline, retry after 6 hours.
- **Hello fields:** `v`, `fw`, `key`, `sig`, `mac`, `name`, `visible`, `secure`, `paused`, `ownerHash`, `up`, `heap`, `drops`, `last`.
- **On the unit (`RelaySession`):** each request is replayed over HTTP/1.0 to 127.0.0.1:80 with `X-Via-Relay: guest|owner`. Paths are blocked on the unit too.
- **`Online` task:** 16 KB stack, core 0. Waits for Wi-Fi, the clock and a free block of at least 48 KB. TLS holds about 40–50 KB while connected.
- **Pause:** the Settings tick box. The unit refuses online prints, items/run and new schedules with 503.
- **Turn off (owner page, 0.26):** stronger than Pause: online printing stays off until switched back on in Settings at home.
- **Welcome slip:** reprints when the link, owner code or extra secure changes.
- **Extra secure:** devices ask at `/p/<code>`, a "KNOCK KNOCK!" slip prints, and the owner approves at `/p/<code>-a` with the owner code.

---

## 8. Slips (`Slips.cpp`)

| Slip | When | Contents |
|---|---|---|
| SETUP | No saved network | Wi-Fi QR for the hotspot `SmartThermal-XXXX`, typed fallback, 3 steps |
| ADDRESSES | Joined a network (once per address) | Name, "is ready to print", QR to the **IP**, both addresses, HOW TO USE |
| SETUP_FAILED | Setup page's network refused | Network, problem, what to do |
| ONLINE | Approved | WELCOME TO THE INTERNET!, QR + link, who can print, visibility, OWNER CODE, approval address if extra secure |
| KNOCK | A device asks (extra secure) | KNOCK KNOCK!, who, the printer, **Device:** and **Near:** (0.26, when the relay sends them), "Scan to approve or decline:", QR to the owner page, the link "with the owner code." |

**Desk rules.** A slip is submitted only into a reachable, idle printer and confirmed from history; the QR code is made first so nothing is queued if it fails; after 3 failed tries the slip prints without the QR code.

---

## 9. Firmware map

Folders since 0.27.0-s4 (`SmartThermal/README.md`). Paths below are under `SmartThermal/src/`.

| Area | What | Where |
|---|---|---|
| Start-up / loop | Settings, storage format flag, queue, setup vs normal, Wi-Fi, BOOT, serial `W A h ?` | `../SmartThermal.ino` |
| Features | Registry: name, `begin/loop/serialKey/routes/page/menu`; listed in `system.features` | `core/Feature.*`, `features/`, `../feature-ignore/` |
| Crypto | SHA-1/SHA-256 (+ streaming), P-256 keygen/public/sign/verify, through PSA | `core/Crypto.*` |
| Discovery | Saved address, then 7 factory defaults, after a link reset | `printer/Discovery.cpp`, `PrintQueue::discover()` |
| Setup | Hotspot (MAC suffix), password in NVS `unit`, captive portal, network tested before saving | `core/Unit.cpp`, `setup/` |
| Queue | One printer task owns the printer; jobs wait for a missing printer (30 min; Pro 24 h); paper and cover checked; one reprint after a hard fault; pacing; Pro Waiting list | `queue/PrintQueue.cpp` |
| Storage / reset | `handleStorage` (GET), `handleClearStorage`, `handleFactoryReset`; the `unit/fmt` boot flag formats LittleFS before `jobStore.begin()` | `web/WebApi.cpp`, `../SmartThermal.ino` |
| QR | `stqr` encoder (Nayuki, renamed); slips and `/api/qr.svg` | `lib/qrcode/`, `slips/Slips.cpp`, `web/WebApi.cpp` |
| Errors | E01–E06 on the page, wording in one file | `queue/Alerts.h` |
| Log | Serial + 16 KB RAM ring + `/trace.log` (rolls at 96 KB) | `core/Log.cpp`, `web/LogPage.h` |
| Items / scheduler | LittleFS `/k` | `items/`, `web/WebApiItems.cpp` |
| Online | Key, config (host fixed), task, relay session, welcome and knock slips, owner Turn off | `online/`, `core/B64.h` |
| Updates (Pro) | Header check, sink, daily check, install, confirm/rollback; public key | `update/` |
| Kiosk (feature, **not built**) | `/kiosk` party screen; Settings → Kiosk; `/api/kiosk` | `../feature-ignore/kiosk/` |
| Templates and designer (feature, built) | `/t` on LittleFS; Style → Template; section 20 | `features/designer/` |
| Parking fine (feature, built) | Style menu entry, form and drawing; `/api/theme` | `features/parking-fine/` |
| Extract text | No recognition by design: words found by layout and copied as pixels | `web/page/WebUITemplate.h`, `web/page/WebUIImage.h` |
| Emulator bench (feature, **not built**) | Serial keys for `tests/emulator` (`ST_EMULATOR` only) | `../feature-ignore/emulator-bench/` |

### Architecture

```
Browser (decode, resize, gamma, Atkinson/Bayer, pack, compress, count coverage;
         templates drawn on a canvas and thresholded)
    |  HTTP over Wi-Fi (or the relay, replayed on 127.0.0.1)
WebApi  ->  PrintQueue  ->  Printer  ->  EscPos  ->  Transport
                 |            (pacing)                  |
              JobStore                        W5500 cable -> POS-8370
```

### Invariants — do not break

1. `Printer` is owned solely by the print-queue task. Outside code reaches it only through queue jobs (`submit*`), `requestReconfig()`, and `runOnPrinterTask()` (test features only: removed in 0.27.0-s4, back in 0.27.0-s5 for the Test bench).
2. Only `EscPos.cpp` contains ESC/POS bytes.
3. Never call `Transport::write()` directly; use `writeAll()`.
4. Reachability is probed only by the printer task, only when idle, never during a fault cooldown.
5. Only the printer task touches the W5500 over SPI, after `begin()`.
6. Settings touching the printer or transport go through `queue.requestReconfig()`.
7. `PrinterProfile` is the mechanism; `PaperProfile` is the loaded roll. The thermal ceiling is a fixed table in `PrintQueue::limitFor()`.
8. Every raster job is paced. A job without a coverage figure gets counted.
9. **The record of work owed is never destroyed until the work is done**, or until the printer that was owed it has restarted (link lost).
10. Settings belong to `loop()`. The printer task hands changes over; it never writes Settings itself.

### Acceptance tests (lend-out)

1. Ten dense photos in a row: no gibberish; any fault recovers by itself.
2. Cover open for about 20 s mid-photo, then closed: the print finishes (E01).
3. Paper out mid-photo, then reloaded: the print finishes (E01).
4. Printer off, a job sent, printer on: it prints (E06, then resumes).
5. BOOT held 5 s: the setup slip prints; set up from a phone; the welcome slip prints.
6. (0.26) Factory reset from Settings: setup slip prints; the unit appears in admin as a new device.

---

## 10. The printer, as understood

**Pacing.** `gap_ms = basis_ms × (coverage × 100 / limit − 1)` (floor 0), with `basis_ms = rows / 748 × 1000`. Limit table in `PrintQueue::limitFor()`: 1100 at 30 % coverage, 1000 at 50 %, 850 at 66 %, 700 at 80 %, 600 at 95 %, linear between. Real mechanics: 1292 rows/s (161.5 mm/s) plus 559 ms of fixed label, feed and cut.

**Two failure modes.** Soft pause (30–35 s, beeps, connection survives); hard fault (drops TCP, prints its buffer, returns in about 35 s or wedges until power-cycled).

**What wedges it:** stopping with a job mid-transfer, or while a connection is being worked during the stop. Jobs under the ~18–20 KB receive buffer are safe.

**W5500 stuck-link rule.** After the printer drops off, `maybeProbe()` resets the W5500 every 4 failed probes for the whole outage.

**Delivery and banding.** The printer's intake once full is about 90 KB/s; a full-width raster needs 93–120 KB/s, so photos wider than 72 % get a white tail (`26 − 0.137 × length_mm` + 4 mm, at least 23 mm). Faint lines every ~31 mm are the platen roller. The printer ignores speed and density commands.

**ESC v.** Cut + ESC v is a reliable print-done clock.

**Error codes.**

| Code | Shown | Behaviour |
|---|---|---|
| — | "Next print in 12 s — letting the printer cool." | Pacing, not an error |
| E01 | The printer has paused (paper, cover or cooling) | No progress for 3 s; connection held up to 10 min |
| E02 | Too hot, recovering, print retried in about 3 minutes | Hard fault: cooldown, resync, 3-minute image hold, one reprint |
| E03 | Not responding: switch it off, wait 5 s, on, wait 1 min | Unreachable or stalled for 3 min |
| E04 | Out of paper | DLE EOT before a job; job held |
| E05 | Cover open | DLE EOT before a job; job held |
| E06 | Can't see the printer (power or cable) | Cable link down |

**Decisions taken.**
- **Printing:** density Dark, gamma 0.60. Atkinson for home photos, Bayer for compressed photos. No thermal-limit setting. No printer/roll profiles (dropped 26 Oct).
- **Network:** discovery finds the printer; setup only starts from BOOT or factory reset; the relay host is fixed.
- **Templates:** drawn in the browser and printed as images.
- **Online:** anyone with a link may print; Extra secure adds device approval; Pause and Turn off cover the rest. No PIN on the kiosk.

---

## 11. REST API (unit)

| Method | Path | Notes |
|---|---|---|
| GET | `/api/printer/status` | `alert`, `restingMs`, `paper`, `queue`, `pacing`, `system` (incl. `maxImageBytes`, `rasterz`, `photoRoom`, `features`), `local`, `online{…}`, `image`, `items`. No IPs or RSSI via the relay. (`storePrint`, `storeFree`, `chunkRows` removed in 0.27.0-s4.) |
| GET/POST | `/api/settings` | Home only |
| POST | `/api/print/text` | `text`, `size`, `font`, `align`, `cut` |
| POST | `/api/print/raster` | Multipart; `width rows coverage cut tail` (Pro: pieced, `?u=&off=`) |
| POST | `/api/print/rasterz` | Heatshrink-compressed raster |
| POST | `/api/print/raw` | Home only |
| GET | `/api/jobs` | `?id=N` or `?limit=N` |
| POST | `/api/jobs/clear`, `/api/system/reboot`, `/api/system/reset` | Home only. `reset` = factory reset (0.26: erases NVS and formats storage) |
| GET | `/api/system/storage` | Home only. `{total,used,free}` (the POST switch went in 0.27.0-s4) |
| POST | `/api/system/storage/clear` | Home only. Formats storage at restart |
| GET | `/api/qr.svg?t=` | QR code as SVG, text up to 200 chars (home and online) |
| GET/POST | `/api/items…` | Drafts, saved, scheduled (unchanged) |
| GET/POST | `/api/clock` | POST home only |
| GET/POST | `/api/theme?name=fine` | Parking-fine feature |
| GET/POST | `/api/templates…` | Designer feature (section 20). Home and online |
| GET/POST | `/api/kiosk`, GET `/kiosk` | Kiosk feature only (not built by default). POST home only |
| GET/POST | `/api/online`, POST `/api/online/newlink`, `/api/online/newowner` | Home only. `host` is ignored (fixed). |
| GET | `/log`, `/log.txt[?saved=1]` | Home only |
| — | Setup mode | `/`, `/setup/networks`, `/setup/status`, `/setup/join`, `/setup/printer` on 192.168.4.1 |

Serial menu (0.27.0-s4): `W` forget Wi-Fi, `A` reprint the welcome slip, `h` memory, `?` the list (plus any feature's `menu()` keys).

---

## 12. Building and testing

**Since 0.27.0-s4 (25 Nov):**
- **Board package 4.0.0 toolchain in the sandbox:** `/home/claude/ac4` (core 4.0.0 unpacked to `ac4/user/hardware/espressif/esp32`, xtensa-esp-elf 15.2.0_20251204, esp32-libs/esp32s3-libs 4.0.0; same arduino-cli binary and libraries; `ac4/prep.sh`, `ac4/build.sh`, `ac4/props.txt`). `/home/claude/ac` stays 3.3.12. Build both: the source builds on either.
- **Prep:** `prep.sh` copies the whole sketch folder (now `src/` and `feature-ignore/`), moves the `.ino` into `Main.cpp`, drops `tools/`. `feature-ignore/` is copied but never compiled (Arduino builds only the root and `src/`).
- **Tests run for 0.27.0-s4:** `npm run pages` (incl. `features_test.js`), `npm run page` (mock), `npm run pro`, `remote_test.js` through the stand-in relay with the PSA `host_relay`, `host/update_test.sh`, `host/onlinekey_test.sh`, `host/build.sh`, `sched_test.cpp`, `emulator/run.sh` (4.0.0 builds), and an OTA from the real 0.27.0-s3 (3.3.12 build, 3.3.12 bootloader) to 4.0.0 builds (section 18).

**Compile** (owner's PC): Arduino IDE 2, ESP32 Dev Module; the sketch's `partitions.csv` applies. **In the sandbox (history, 3.3.12):**
- arduino-cli in `/home/claude/ac` with `ARDUINO_DIRECTORIES_DATA/USER/DOWNLOADS` set to `ac/data`, `ac/user`, `ac/dl`. The "Error initializing instance: … discovery" lines are harmless.
- Copy the **whole** sketch folder (it includes `stqr.c`), move `SmartThermal.ino` into `Main.cpp`, leave an empty `.ino`, drop `tools/`, then `arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app --build-path b_26 cc_26/SmartThermal`.
- 0.26.2: 1,632,505 bytes, 82,246 bytes of globals.
- **Sandbox set-up (8 Nov, new session):** downloads.arduino.cc and espressif.github.io are blocked; GitHub release downloads work. Install by hand: arduino-cli from its GitHub release; `package_esp32_index.json` from the arduino-esp32 3.3.12 release (checksums checked against it); the core zip unpacked to `ac/user/hardware/espressif/esp32`; tools (`xtensa-esp-elf`, `esptool`, `esp32-libs`, `esp32s3-libs`, `mklittlefs`) under `ac/tools`, passed as `runtime.tools.*.path` build properties (`ac/props.txt`); ArduinoJson v7.4.3 and Ethernet 2.0.2 cloned into `ac/user/libraries`; a stub `ctags` (the .ino is emptied by the recipe). Scripts: `ac/prep.sh <sketch> <out>`, `ac/build.sh <prepared sketch> <build dir> <fqbn>`. FQBN prefix is `espressif:esp32:` (hand-installed core).
- **4 MB:** `espressif:esp32:esp32:PartitionScheme=huge_app`. 0.26.2 rebuilt here: 1,632,445 bytes (ArduinoJson 7.4.3), globals 82,246. 0.26.3: 1,632,781 bytes, globals 82,246.
- **Pro:** `node SmartThermal/tools/make_pro.js`, then `espressif:esp32:esp32s3:PSRAM=opi,FlashSize=8M,CDCOnBoot=default,PartitionScheme=default_8MB` on `SmartThermalPro`. 0.26.3 (with the settings guards): 1,611,471 bytes (slot 1,966,080, about 345 KB spare), globals 80,760.
- **Pro emulator smoke test:** Espressif QEMU (`espressif/qemu` release esp-develop-9.2.2-20260417, needs `libslirp0`). It has no octal PSRAM and fails QIO flash, so build a test copy with `PSRAM=enabled,FlashMode=dio` and run `qemu-system-xtensa -nographic -machine esp32s3 -m 8M -drive file=<merged.bin>,if=mtd,format=raw -serial file:qemu.log -monitor none`. No Wi-Fi or W5500 in the emulator.
- **0.26.3 on the repository's tests (8 Nov):** page, draft, v231, v241, pages and levels tests all pass.
- **Missing from the 0.26.2 zip (8 Nov, resolved by the repository zip):** `tests/mock.js` and the page tests (`page_test`, `draft_test`, `levels_test`, `pages_test` …), `tests/relayhost`, `tests/relay`, `tests/liverelay` and `relay/`. Only `tests/host` came. Ask the owner for the repository copy before relying on them.

**Tests:**
- **Page tests:** in `tests/`, `npm install` (puppeteer-core), `CHROME=/opt/pw-browsers/chromium-1243/chrome-linux64/chrome` in the sandbox, `node mock.js` in the background, then `page_test`, `draft_test`, `v231_test`, `v241_test`. Other tests set level 4 first.
- **Preview, demo and levels:** build `dist/`, then `pages_test` and `levels_test`. 0.26 checks: Settings order and no relay field, QR images, storage switch (a 187.7 KB home image goes as one `/api/print/raster` job), Take photo on a phone viewport, draft QR popup; the demo has no Storage and reset or owner-page QR.
- **Compressed images:** `g++ -std=c++17 tests/host/rasterz_test.cpp -o rzt && ./rzt tests/host/rz`.
- **Image pieces:** `g++ -std=c++17 tests/host/pieces_test.cpp && ./a.out`.
- **Relay link:** `tests/relayhost/build.sh`; the real relay under `wrangler dev` with `tests/liverelay/test-hook.patch`.
- **Gotchas:** in the sandbox, `pkill -f` can kill the calling shell: use the `.pid_*` files.

---

## 13. Bugs and their lessons

| Bug | Lesson |
|---|---|
| `WiFiClient::write()` short writes corrupted rasters | A byte count that must match a declared length tolerates no partial write |
| Socket closed before the buffer drained | A successful write means *accepted*, never *delivered* |
| Shortfall cleared before reconnecting | Keep the whole debt until it is paid; a printer that restarts owes nothing |
| Status polling stole the printer's only socket | The printer accepts one TCP connection |
| Retry after a hard fault at about 70 s re-faulted | Hold images for 3 minutes |
| Ack sent before the cut measured arrival | A queued command is only a clock if something ahead of it must wait |
| A stale comment described reverted code | A stale comment is a bug that fires in the next session |
| **0.23.0:** `HTTP 400: {"error":""}` | Copy a message before resetting the state that holds it |
| **0.24.0:** welcome slip every 30 s | Make everything that can fail before queuing anything, and log every refusal |
| **0.21–0.24.2:** home photos banded; 0.18 did not | The online link took the room the photo needed. Diff the version that worked first |
| **0.24.11:** `MALLOC_CAP_EXEC` "IRAM" was ordinary RAM | Check the address; probe pure IRAM at boot |
| **0.24.10:** freezes and "lowest ever 0K" | Measure `MALLOC_CAP_8BIT` (`Mem.h`) |
| **0.24.5:** whole photos never printed with online on | Size by largest block, or hold big buffers in pieces |
| **0.24.3:** print-from-storage refused every photo (507) | Check the real unit's free space; when asked to revert, revert. (0.26 brought it back as an off-by-default switch; removed for good in 0.27.0-s4.) |
| **0.23.1:** capping styled parts at free memory made more seams | Keep tested fixed sizes; adapt only on failure |
| **0.26.0–0.26.1:** PP-7600X printed slip QR codes blank; an added printer command didn't help and the owner saw link drops | Don't add printer commands to fix one model. Reuse the path that already prints on it (picture, then feed and cut) |
| **0.26 dev:** storage switch only applied after the next status poll | A switch should take effect on the page at once |

**Dead ends — do not revisit without new evidence:** persistent TCP across jobs; delays inside an image; W5500 socket exhaustion; software density/speed; cutter duty limits; stripe joins causing lines; a running heat account; narrowing photos to avoid the step; OCR on the 4 MB unit (Tesseract rejected, 1.9 MB; revisited for Pro on 8 Nov: served from the Pro unit's 8 MB flash).

**Gotchas.** The print debt is voided when the cable link drops and lives in RAM. `maxImageBytes` drops while a photo is held and with online on. Serial garbage comes from the USB monitor; `/log` is clean. Judge banding from ruled panels, never photos (the ruled-panel bench went in 0.27.0-s4; it is in git history, commit 0bb78f7, if ever needed).

---

## 14. Ideas (for the owner to prioritise)

- **0.27 (approved):** speech palm cards, kiosk decorations and MacBook dry run, Extract text tuning (open item 7).
- **Security:** an optional PIN for Settings on the home network.
- **Integrations:** Home Assistant or a PC through the REST API.

---

## 15. Version history

| Version | Date | What |
|---|---|---|
| 0.9–0.17 | Sep–Oct | Printer understood: pacing, recovery, banding tail, discovery, setup by slip, E-codes, log, photo card, Extract text, kiosk |
| 0.18 | 18 Oct | Parking fine theme |
| 0.19 | 18 Oct | Future: drafts, saved, scheduled prints |
| 0.20 | 19 Oct | Shared drafts; Settings vs Preferences |
| 0.21.0–0.21.2 | 20 Oct | Online printing through the relay; identity key; welcome/knock slips |
| 0.22 | 21 Oct | Troubleshooting build |
| 0.23.0 | 21 Oct | Drafts option C; Pause online printing |
| 0.23.1 | 21 Oct | Empty 400 fixed; online parts 24 KB; keep-awake; hello reports drops |
| 0.23.2 | 22 Oct | Preview and public demo generated from the page source |
| 0.24.0 | 22 Oct | Levels; Future/Level header buttons |
| 0.24.1 | 22 Oct | Welcome-slip loop fixed; HOW TO USE rewritten |
| 0.24.2–0.24.11 | 24–25 Oct | Image printing investigation (see `docs/AUDIT.md`) |
| 0.25.0 | 25 Oct | Released: pure IRAM + pieces, honest memory figures, compressed images, 96 KB home photo parts; trial logging removed. Confirmed on paper 26 Oct. |
| **0.27.0-s10** | 23 Dec | No gaps; coupons turned along the paper; reviewed relay 0.28 (section 20.2). |
| **0.27.0-s9** | 23 Dec | Test bench out; photo reopening online fixed. |
| 0.27.0-s8 | 23 Dec | Designer zoom, photo styler, who sees a template, templates from other printers (section 20.1). Relay 0.28. |
| 0.27.0-s7 | 23 Dec | Templates and the designer (section 20). |
| 0.27.0-s6 | 26 Nov | "Try anyway" for photos the page guesses too long online (section 19). |
| **0.27.0-s5** | 25 Nov | Test bench feature (section 19). |
| **0.27.0-s4** | 25 Nov | Both units: test-only code culled, `src/` folders, features as folders (kiosk not built), PSA crypto and board package 4.x, photo dials down to Brightness, Chunk rows setting gone. Section 18. |
| **0.27.0-s3** | 8 Nov | Pro stage 3: signed updates over Wi-Fi (rollback, home only), names on online prints, Show my name, More settings note online. |
| **0.27.0-s2** | 8 Nov | Pro stage 2: pictures whole in PSRAM (pieced uploads), Waiting list, 24 h wait for paper/power, What's new, `CHANGELOG.md`. |
| **0.26.3** | 8 Nov | **SmartThermal Pro stage 1:** `PRO_BUILD` (from the S3 target), S3 W5500 pins, 8 MB Pro partition table with two app slots, `make_pro.js`, PSRAM check at boot, `Mem::free8()/block8()` internal-only on Pro, `system.pro`/`features`/`psram` in status, "Smart Thermal Pro" heading and "v… Pro" on the page, hotspot `SmartThermalPro-XXXX`, preview "Pro unit" switch. Stale comments fixed (`Config.h` relay host, `partitions.csv` sizes). Pro hello `fw` "0.26.3 Pro". No change in behaviour for the 4 MB unit. |
| Relay 0.27 | 8 Nov (prepared) | `'wasm-unsafe-eval'` in the printer-page CSP (Pro OCR). Changelog entry for 0.26 added. |
| **0.26.2** | 26 Oct | `ESC J 0` reverted. The QR code is printed last on every slip, ending with the feed and cut like a photo. Flip kept |
| 0.26.1 | 26 Oct | Flip button; `ESC J 0` after every image (no effect on the PP-7600X QR; reverted) |
| **0.26.0** | 26 Oct | Knock slip with device, location and approve QR (relay 0.26 needed); QR codes for links and drafts (`/api/qr.svg`); relay address removed (fixed host); Kiosk below Online; owner page link always shown, Turn off handled; Storage and reset section: print-from-storage testing switch, Clear storage, factory reset that erases NVS and formats (new device in admin); Take photo on phones |
| Relay 0.23 / 0.23.1 / 0.24 | 21–22 Oct | Pause; admin Activity log; flood guard |

---

## 16. SmartThermal Pro (ESP32-S3) — stages 1–3 built; 1–2 confirmed on paper

**Board (confirmed from photos, 5 Nov):** Freenove ESP32-S3 WROOM v1.1, module ESP32-S3-WROOM-1 **N8R8** (8 MB flash, 8 MB octal PSRAM). No camera socket. Two USB-C ports (USB-UART, USB-OTG). RGB LED on GPIO 48.
- **Pins not to use:** 35, 36, 37 (PSRAM), 19 and 20 (USB), straps 0, 3, 45, 46 (0 stays BOOT).
- **W5500 pins (agreed and wired, 8 Nov):** CS 10, MOSI 11, SCK 12, MISO 13, RST 9 (the S3's default SPI pins, side by side on the left header). GPIO 23 does not exist on the S3.

**Rules for Pro:**
- One codebase, two builds. The 4 MB build stays byte-for-byte as it is; Pro code sits behind the S3/PSRAM check.
- The page shows Pro features only when the unit lists them in `/api/printer/status` (`system.features`). No relay change, no new hello fields.
- Name: "SmartThermal Pro" for anything made on the PSRAM board.

**Decided (5 Nov):**
- **Voice to text: dropped.** Free dictation can't run on the chip (Espressif's speech library does wake words and fixed commands only), and printing words you can't check first adds nothing. The phone keyboard's microphone already types into the page. The MAX4466 microphones bought are analog and unsuitable anyway (an I2S microphone would be needed).

**What changes with PSRAM:** working memory goes from about 50–90 KB free to about 8 MB, which removes the 96 KB parts, the IRAM tricks, the online make-room step and the small online image size. It does not change the printer's own limits (intake speed, heat pacing, white tail, roller lines).

**Scope approved by the owner (8 Nov), to be built in tested stages, each previewed and then paper-tested:**
1. **Images in PSRAM:** every image goes as one job of any length, at home and online. Online uploads go in pieces under the relay's 160 KB limit and are joined on the unit (no relay change). The print-from-storage switch retires on Pro.
2. **Print queue:** jobs wait in PSRAM through printer problems so nothing is lost; the owner can hold, cancel and reorder them.
3. **Signed over-the-air updates:** the owner sees this as a major vulnerability, so updates are accepted only if signed with the owner's private key (kept on the owner's PC, never in the repo or on Cloudflare). The unit checks the signature and version before switching to the new firmware, falls back to the old one if the new one fails its start-up check, and accepts updates only from the home network (`/api/system/*`, which the relay already blocks). Hardware secure boot (eFuse) is not recommended: it is permanent and can brick the board.
4. **Fonts:** 2–3 sans-serif fonts stored on the unit (candidates, all under the SIL Open Font License: Inter, Atkinson Hyperlegible Next, Barlow Condensed). The relay's CSP allows fonts from the printer (`default-src 'self'`); `data:` fonts are not allowed.
5. **Template designer:** the owner asked for extra effort. Built in 0.27.0-s7 as a free-placement designer at the owner's request of 23 Dec (section 20); the earlier "block-based, never a free-form canvas" no longer applies.
6. **The unit draws prints itself:** explained to the owner 8 Nov; decision pending.
7. **Limits stay as they are** (drafts 10, saved 20, scheduled 8) at the owner's request.
- **Pro extract (OCR):** approved. Text found in screenshots goes into the text box for editing, or into a template. Tesseract.js served from the unit's flash, home network only: the relay's CSP has no `'wasm-unsafe-eval'`, so the OCR engine can't run online without a relay change. Measured 8 Nov: wasm (gzipped) 1.06 MB + scripts ~0.07 MB + English `tessdata_fast` model (gzipped) 1.98 MB = **about 3.1 MB**. This replaces the earlier rejection of OCR (download size on the 4 MB board) and changes the rule against downloads only in that the OCR files come from the unit itself.
- **Draft partition plan for 8 MB:** two app slots of 1.875 MB each, about 4.1 MB of LittleFS (OCR about 3.1 MB, fonts, templates, items, log), 64 KB coredump. The OCR pack is uploaded separately, signed with the same key, because it is code run in the browser.

**Owner's answers (8 Nov):**
1. Item 6 (the unit draws prints itself): **in**.
2. Updates: the unit checks the owner's site daily (and on "Check now"). When a signed update is there, the **home page** shows "Update available: <version> Pro · Install". Never shown or installable online. Also "Upload update file" in Settings. Install waits until nothing is printing; rollback if the new firmware fails its start-up check. The site folder is to be set up by the website chat.
3. Queued prints are held in **PSRAM only** (lost on power cut; accepted).
4. Online visitors **may create and edit** templates. Starter templates are always restorable.
5. **Pro extract online too.** Owner's ethos: on Pro, everything that works at home also works online. The only exception is Settings and updates (security rules).
6. Second W5500 available; wiring as in `docs/PRO.md`.

**Relay change needed for online OCR (to write once the relay source is attached; website chat reviews; owner deploys):**
- Add `'wasm-unsafe-eval'` to `script-src` in the CSP on `/p/*`. That allows WebAssembly compilation only, not JS eval; the policy already allows `'unsafe-inline'`.
- No other change: OCR files are served by the printer as ordinary responses (scripts as JS; the engine and model as gzip data unpacked in the page with `DecompressionStream`, since the relay passes only `content-type` and `cache-control`). The printer sends long-lived `cache-control` on versioned file names, so each device fetches about 3 MB once. Tesseract's worker must be a same-origin file (`workerBlobURL: false`); `worker-src` falls back to `script-src 'self'`.
- Optional later: keep one copy of the OCR pack at Cloudflare and have the page check its SHA-256 before use.
- Written as relay 0.27 (8 Nov) in `relay/src/index.js` and `relay/CHANGELOG.md`; `docs/PROTOCOL.md` and `docs/LIVE-RELAY-BRIEF.md` updated. Safari supports the keyword from 16 (iOS 16); older browsers ignore it, so OCR just won't start there.
- Effect on existing printers: none beyond the usual reconnect within seconds when any relay deploy happens.

**Stage plan:** 1 = 0.26.3 on the S3 (done, flashed 8 Nov) → 2 = images in PSRAM + queue (0.27.0-s2; confirmed on paper 14 Nov) → 3 = signed updates and names (0.27.0-s3, built 8 Nov) → 4 = fonts, designer, templates, unit-drawn prints → 5 = Pro extract (OCR). Each stage: preview, compile, tests, then the owner's paper test.

**Stage 2 (0.27.0-s2) design, as built:**
- **Changelog (owner, 8 Nov):** keep `CHANGELOG.md` (repo root, firmware and page, newest first) and the page's What's new (`CHANGES` in `WebUIPro.h`; entries marked `pro` show only on Pro) in step with every release.
- **Pieced pictures:** `POST /api/print/raster?u=<id>&off=<n>&width&rows&coverage&cut&tail` (multipart, ≤ 96 KB a piece). off=0 allocates `width/8 × rows` in PSRAM (≤ `PRO_MAX_JOB` 512 KB; refuses if the waiting list would pass 5 MB or less than 256 KB of PSRAM would be left); each piece must start where the last ended; 200 `{received}` until the last, then 202 `{jobId}`. Up to 4 uploads at once; one idle 2 minutes is dropped (410 "upload expired" → the page starts again). Old routes unchanged (kiosk, older pages).
- **Waiting list (`PrintQueue`, Pro only):** replaces the FreeRTOS queue: 24 places (one always kept free for a held-back job), 5 MB. The printer task takes the first ready, unheld job. Abort points (hold/cancel of the job in hand) are only where nothing has been sent: waiting for the printer, the paper/cover hold loop, and just before `process()`. Invariant 1 unchanged. Cancelled prints are recorded "failed: cancelled" but not counted as failures.
- **`GET /api/queue`** → `{control: all|own, max, now?: {id, kind, mm|chars, from, mine, state: printing|waiting|paper|cover|resting}, waiting: [{…, held}]}`. **`POST /api/queue`** `{id, a: hold|release|cancel|up|down|first}`. Home and `X-Via-Relay: owner` = all; guests only their own (`?c=` token, 10 letters/digits in `localStorage.client`, added by the page to `/api/print/*` and `/api/queue`), no reordering. Through the relay `from` is only "home"/"online". Not a blocked relay path.
- **Page:** `WebUIPro.h` (`WEB_UI_PRO`, sent between IMAGE and TAIL; also on the 4 MB unit, inert there). Waiting card at Standard+; Cancel asks "Sure?" in place; polls 2.5 s at home, 5 s online while anything waits. Photos on Pro: all sent at once, no compression, Atkinson online too.
- **Preview:** "Pro unit" + "Paper out" switches; the pretend printer prints each job in about 3 s so the list can be tried.
- **Serial bench (Pro; since 0.27.0-s4 the `emulator-bench` feature, emulator builds only):** `}` add 3 test prints, `{` list, `(` hold first, `)` cancel in hand, `|` hold in hand, `<` last to front, `>` release first held, `_` cancel first.
- **Sizes:** Pro 1,633,347 bytes (slot 1,966,080; about 325 KB spare), globals 85,168. 4 MB unit 1,645,365 bytes (page +12 KB), globals 82,270 (not to be flashed for now).

**Stage 3 (0.27.0-s3) design, as built:**
- **Names (owner, 8 Nov: "a polite thing, not accountability; stays with the device"):** online visitors type a name under the version line (`localStorage.myName`, on that device only); the page adds `?n=` to `/api/print/*` online when the owner requires it or the visitor's Preferences "Show my name on prints" (`localStorage.showName`, default on) is ticked. The unit keeps printable ASCII (the page strips accents), ≤ 24 characters, online requests only, and prints `from <name>` in Font B, right-aligned, after a text print or after the last part of a picture (the one with the cut), before the cut. History/Waiting list label "<name>, online" at home; "online" through the relay. Owner setting `Online::Config::names` (NVS `online/names`), in Settings → Online printing and on the setup page (Pro only, via `/setup/status` `pro`). Required = the page refuses to print with "Enter your name to print" and the Preferences box is ticked and greyed out. Not enforced by the unit (owner's wish). Saved items printed via "run" (scheduled) carry no name.
- **Online Preferences** also say where the other settings are: `http://<hostname>.local/` (a name, never an IP).
- **Signed updates:** see `docs/UPDATES.md` (owner steps, website brief, security table). Code: `UpdateCheck.*` (header + ECDSA P-256 + version order; also built on a PC by `tests/host/update_test.sh`), `ProUpdate.*` (Pro only: upload sink, daily check of `UPDATE_URL`, download task, restart when the queue is empty and nothing is in hand, confirm after 90 s of this boot, `verifyRollbackLater()` = true), `UpdateKey.h` (public key; the repository holds the empty placeholder, so a build without the owner's key takes no updates), `tools/sign_update.js` (keygen to `~/.smartthermal/update-signing-key.pem`, sign → `dist/updates/pro/*.stu` + `latest.json`, verify). Routes: GET `/api/system/update`, POST `/api/system/update` (multipart .stu), POST `/api/system/update/check`, `/install` — all home only. Status: `system.update` (available version, home only), feature `update`. Page: Settings → Updates; banner under the header at every level (Install / Later). The print-from-storage test switch is hidden on Pro.
- **Emulator findings (8 Nov):** a refused file is drained and the unit carries on; good update → restart → confirmed; a version that fails to start is undone by the bootloader and the unit reports it. QEMU's timer does not restart on a software reset, so ProUpdate counts from its own `begin()`. The deliberately crashing test image, once installed over the air, panicked in ESP-IDF's early clock set-up (`esp_clk_init`) rather than reaching its own `abort()` (flashed directly it reached the `abort()`); either way the rollback worked. A healthy update with a very different memory layout (+48 KB RAM, RTC data) installed, booted and confirmed normally, so this looks specific to that test image in the emulator. Watch the first real update on hardware anyway.
- **Sizes:** Pro 1,677,795 bytes (slot 1,966,080; about 288 KB spare), globals 85,864. 4 MB unit 1,657,713 bytes (slot 1,835,008).

**Engineering notes for later stages:**
- App slot budget: 1.875 MB each; Pro 0.26.3 uses 1.61 MB. Keep large assets (fonts, OCR) in LittleFS as signed packs, not in the app. If the page grows past the slot, consider storing it compressed and inflating on the unit (the relay can't pass `Content-Encoding`).
- The relay keeps the hello `fw` as display text only (`clean(h.fw, 20)`, never compared), so a Pro unit with PSRAM sends `fw` = "0.26.3 Pro" and admin shows it. No relay change.

---

## 17. Requests of 25 Nov — proposals (awaiting the owner's three decisions)

**Back-ports to the original unit (fit its ~50–90 KB of free memory):** names on online prints + "Show my name" + "Visitors must enter a name"; a Waiting list (see, hold, cancel, move up; pictures still one at a time in memory); longer waits for paper/power for text (pictures stay at 30 min because a held picture blocks the memory others need — proposal); build guards for wrong Arduino settings (Partition Scheme must be Huge APP, board must be ESP32 Dev Module). Already shared: What's new, the "More settings" note online. **Not possible there:** one-job long pictures (no PSRAM), OCR (no flash room).

**Over-the-air updates on the original unit:** possible only after a one-time USB reflash with a new partition table: two 1.75 MB app slots leave about 0.37 MB of storage, and the firmware (1.66 MB) would have about 90 KB left to grow, which templates and the designer would use up. Downloading also needs a second TLS connection's memory, so the online link would have to drop during it. Proposal: **remote upgrade on Pro only; the original unit stays on USB.**

**Config:**
- *Simple config:* the owner-facing settings (name, printer and paper, online options except secrets, names, kiosk, themes, preferences defaults). JSON, no secrets; safe to move between units of either type and through the admin portal.
- *Entire config:* everything in NVS (Wi-Fi, hotspot password, owner code, identity key, all settings) plus storage (drafts, saved, scheduled, stored picture, templates). Home network only, never through the relay; the browser encrypts the file with a passphrase (WebCrypto AES-GCM + PBKDF2) before saving it and decrypts it to load. Loading another unit's identity moves its online link and owner code: the old unit must then be factory-reset (two units with one identity would fight over the link).
- *Partition table:* cannot be part of a config: it is fixed when flashed by USB and only USB can change it safely. The true "everything" backup per device type is a whole-flash image over USB: `esptool --chip esp32 --port COMx read-flash 0 ALL original-backup.bin` (or `--chip esp32s3` for Pro) and `write-flash 0 <file>` to restore, same device type only. A small script can wrap it.

**Remote management from the admin portal (needs relay and admin page changes; website chat reviews):** proposal: opt-in per printer ("Allow remote management", off by default, ticked at home); admin can view and push the *simple* config and, on Pro, trigger "check/install update" (still signed); never Wi-Fi, owner code, identity or the entire config; every remote change is logged and printed as a short slip. Decision needed on whether pushes must also be signed.

**Templates and designer on both units:** designer runs in the browser; templates are small JSON stored on the unit; 2–3 WOFF2 fonts (~150–250 KB) fit in either unit's storage. The original unit has about 177 KB of app flash left, so the designer's page code must stay lean (or be served from storage). Templates the *unit* draws itself (dated schedules) need bitmap fonts in app flash: Pro only.

**Proposed order:** 1 flash the original unit with 0.27.0-s3 and run the comparison charts → 2 templates, designer and fonts (both units) → 3 simple/entire config at home + back-ports → 4 remote management (relay) → 5 Pro extract (OCR).

**Decisions (owner, 25 Nov):**
- **A.** Remote upgrades on the original unit too, **only if no established feature is sacrificed.** Measured: the smallest updater (Wi-Fi + TLS download + upload page + OTA + signature check) is about 1.10 MB, so a "factory updater + main app" layout keeps the main app slot at 1.75 MB but cuts storage from 2.125 MB to about 0.94 MB. Everything stays except the print-from-storage *test* switch, whose limit would drop from about 900 mm to about 400 mm; no automatic rollback (the updater stays as the fallback); one USB reflash, which wipes storage (export the entire config first). Put to the owner to accept or keep the original unit on USB.
- **B.** As recommended: opt-in per printer at home, logged, a slip for each remote change, never secrets or Wi-Fi; no signing of pushes.
- **C.** Yes: the entire config carries secrets, encrypted with a passphrase in the browser.

**Board package 4.0 (owner, 25 Nov):** the owner had updated the IDE's "esp32 by Espressif Systems" to 4.0.0; the build failed with `mbedtls/ecdsa.h: No such file`. I first advised going back to 3.3.12; **the owner said no: support 4.x onwards.** Done in 0.27.0-s4 (section 18): all crypto through PSA.


---

## 18. 0.27.0-s4 (25 Nov) — cleanup, folders, features, board package 4.x

**Owner's request (25 Nov):** support the esp32 board package 4.x onwards; reduce waste; structure and name the files clearly; a `feature-ignore` folder for features that are rarely used (kiosk first), which are then not on the device; remove the testing leftovers (pulse checks, phantom prints, serial test prints), "be ruthless"; fewer photo dials.

**Removed** (in git history at commit 0bb78f7 if ever needed): `Trainer.*`, `BandTest.*`, `Diagnostics.*` (link, read path, paper out, density, link reset probes), `ThermalProfile.*`; the `.ino`'s test prints (box glyph, checkerboard, full width, alignment, text job), grey fields, memory ladder, bench (H J K V E U), paper keys (8 9 0), quiet-probing toggle, history/settings dumps; keep-awake phantom print; `[pulse]` heartbeat; `[band]` per-image gap log and the transport gap tracker; delivery rate cap (`setMaxRate`); `PrintQueue::runOnPrinterTask()`; print from storage (queue file jobs, `/photo.bin`, `Log.hold`, upload file mode, Settings switch, `storePrint`/`storeFree`, POST `/api/system/storage`); the copying `submitRaster()`; per-job `chunkRows` and raw `pre` commands; the Chunk rows setting (NVS `thermal/chunk` removed on save; always automatic); `Raster::print/printTiled`; MonoBitmap test patterns; ESC/POS density commands; `BUILD_TRAINER`, `BUILD_BENCH`, `KEEPAWAKE_HOURS`. Photo dials: **Brightness only** (Contrast, Gamma, Threshold, Invert gone; the saved defaults apply). Serial: `W` `A` `h` `?`.

**Layout:** `SmartThermal/README.md` has the map (`src/core`, `printer`, `queue`, `web`, `web/page`, `online`, `setup`, `slips`, `items`, `update`, `lib/qrcode`, `features`). Includes are relative (`../core/Config.h`); the `.ino` uses `src/...`. The `.ino` stops with a plain `#error` if old root files (`WebApi.h`, `PrintQueue.h`) or a root `UpdateKey.h` are left in the sketch folder — the owner unzips over the repository, and a merge would otherwise build two copies.

**Features (`src/core/Feature.h`):** a feature is a class registered by its own static object: `name()`, `begin(FeatureContext{queue, settings, desk})`, `loop()`, `serialKey()`, `routes(WebApi&)`, `page()` (PROGMEM block sent after `WEB_UI_PRO`), `menu()`. `WebApi` exposes `server()`, `localOnly()`, `viaRelay()`, `sendJson()`, `sendError()`, `body()` for them. Names go into `system.features` (now always present). `build_pages.js` finds features the same way (folder → `: Feature("name")` and the block `page()` returns); `--with kiosk` adds ignored ones to the preview. In `feature-ignore/`: **kiosk** (`Kiosk.cpp`, `KioskPage.h`, `KioskSettings.h`; Settings section inserted into `#featureSettings`; the head redirect for a kiosk screen moved into its block) and **emulator-bench** (serial test keys; empty unless `ST_EMULATOR`). In `src/features/`: **parking-fine** (`/api/theme`, the Style option added by its block). The relay's block of POST `/api/kiosk` stays (harmless without the feature).

**Board package 4.x:** all crypto now in `src/core/Crypto.*` through PSA (`psa_hash_*`, `psa_generate_key`/`export_key`, `psa_export_public_key`, `psa_sign_hash`/`psa_verify_hash`, ECDSA P-256 SHA-256, raw r||s). Same key and signature formats as before. PSA exists in Mbed TLS 2.28 (PC tests), 3.6 (core 3.3.x) and 4.x (core 4.0.0), so one code path builds on both cores. `Config.h` now only refuses cores older than 3.3. `RelaySession` uses `Crypto::sha1` for the WebSocket accept check.

**Test checklist (25 Nov):** a Sheets artifact, "SmartThermal test checklist" (33 steps: original unit, Pro, relay/website, older open items, decision A), with a Result column for the owner. Re-read it before assuming what has passed.

**Owner steps:** delete the `SmartThermal` and `SmartThermalPro` folders, copy the new ones in; Pro with a key: `node SmartThermal/tools/sign_update.js pubkey`; `node SmartThermal/tools/make_pro.js`; Boards Manager 4.x is fine.

**Sizes:** board package 4.0.0: original unit 1,656,162 bytes (slot 1,835,008, about 175 KB spare), globals 84,255; Pro 1,683,996 (slot 1,966,080, about 275 KB spare), globals 84,045. On 3.3.12: 1,601,309 and 1,621,119 (0.27.0-s3: 1,657,761 and 1,677,795). The cull saves about 56 KB; 4.x costs about the same back.

**Tested (sandbox, 25 Nov):** both units compile with no warnings on 4.0.0 and 3.3.12; all page suites (`pages` incl. the new `features_test.js`, `page`, `pro`); `remote_test.js` through the stand-in relay with the PSA `host_relay` (identity signature and WebSocket accept); `host/update_test.sh` (PSA verify), `host/onlinekey_test.sh` (20 keys made by the old mbedtls code give the same public key, and PSA signatures verify with the old code), `host/build.sh`, `sched_test.cpp`; `emulator/run.sh` on 3.3.12 builds of the new code (Waiting list; other key and older version refused; good update installed and confirmed; crashing update rolled back). **OTA from the real 0.27.0-s3** (3.3.12 build and bootloader) to the new code (3.3.12 build): other key and older version refused, installed, restarted, confirmed after 90 s; then a crashing update was undone and the unit said so. All 11 checks pass.

**Not testable here:** a 4.0.0 build in the emulator. Espressif QEMU esp-develop-9.2.2-20260417 stops right after the bootloader's `entry` line for **any** 4.0.0 app, a two-line test sketch included, with or without PSRAM, under either bootloader; 3.3.12 apps run. So 4.0.0 is proven by compiling only: the first run on hardware is the test (both units). Espressif's bootloader guide says a bootloader boots apps from newer ESP-IDF versions, so an OTA from 0.27.0-s3 (IDF 5.5 bootloader) to a 4.0.0 build should boot; untested on hardware. Safer first step for Pro: flash 0.27.0-s4 by USB.

**Emulator quirk:** an update written to app0 (the slot the flashed image ran from) fails to start in the emulator — once a panic in early start-up, once a silent hang — while the same images start from app1. Most likely the emulator's flash cache keeps the old app0 code across a software reset. The rollback still works when the start fails with a reset; for a hang, `update_test.py` now resets the emulator itself, as the boot watchdog would on hardware.

**Discrepancies found:** (1) `tests/remote_test.js` had two stale checks (Preferences hidden on Basic since 0.24 levels; drafts update only when asked since option C); they failed on 0.27.0-s3 too; fixed. (2) `tests/relayhost/build.sh` said it needed an Mbed TLS 4 tree while the code used the legacy API; it now builds with the system libmbedtls (PSA). (3) `pro_update_test.js` had the version hard-coded; it now reads it from `Config.h`. (4) My advice of 25 Nov to go back to 3.3.12 is withdrawn (owner said no; 4.x now supported). (5) `docs/AUDIT.md` (closed audit) still mentions `BUILD_TRAINER`/`BUILD_BENCH`: historical, left as is.

**Owner checks after flashing 0.27.0-s4 (both units):** serial shows `Smart Thermal 0.27.0-s4` (Pro: `Smart Thermal Pro 0.27.0-s4 (ESP32-S3)`, PSRAM 8192 KB, flash 8 MB); a text print, a photo (only the Brightness dial), a Parking fine; online: the unit reconnects with its **same** link and owner code (proves the PSA identity on hardware); Pro: Settings → Updates shows the version and "Check now" works (proves TLS + signature check on 4.x); Settings has no Kiosk and no Chunk rows.

---

## 19. Limit testing and the Test bench feature (proposed 25 Nov; built as 0.27.0-s5)

**Owner's request (25 Nov, 14:20):** now that the system works, test the real limits (each of the 3 printer models, the ESP32's memory, the relay) in a controlled way, without redesigning the normal system: a separate test/debug feature in Settings that later moves to `feature-ignore/`. Also: large images on the original unit are refused as "too long" although parts and storage exist.

**Why "too long for the printer":** compressed images (every online image on the original unit, and Text & drawings at home) go as **one job with no parts** (`splitParts` limit 512 KB raw when compressed). If the compressed size is over the unit's `photoRoom` × 1.2 online, or over 150 KB, `upload()` in `WebUIImage.h` refuses instead of splitting smaller. Home photos (uncompressed) do split into 96 KB parts, so they are not refused. Two possible fixes, to be chosen from bench results: (a) split compressed images into parts that fit `photoRoom` (seams, like home photos); (b) store then print from flash as one job (the 0.26 storage route, removed in 0.27.0-s4).

**Design rule that limits any redesign:** the printer can get stuck if a job stops mid-transfer, so the unit must hold a whole job before sending any of it. RAM (original: ~50–90 KB free, ~35 KB pure IRAM), flash (2.125 MB LittleFS) or PSRAM (Pro) can hold it; streaming straight from the relay to the printer cannot be made safe.

**Test plan:** the "SmartThermal test checklist" Sheet, sheets "Printer limits" (P1–P16, results per printer: POS-8370, PP-7600X, third model) and "Unit & relay limits" (M1–M7, R1–R5, X1–X3; results per unit). Each row: How, Record, Risk, and what we assumed so far (from sections 10 and 13). Rows marked Today can run on 0.27.0-s4; rows marked Bench need the Test bench.

**Test bench (proposal):** `src/features/test-bench/`, Settings → Test bench, home only, Expert. Patterns made on the unit (ruled panels, grey blocks at set coverage, speed and length ladders); one-test overrides never saved (pacing off, chunk rows, part size, white tail, darkness/speed commands, Pro job limit); store-then-print route; fault tests behind a "may need power off/on" confirm; live readings (bytes/s, stalls, done time, free memory, E-codes) appended to `/bench.csv` for download. Reuses code removed in 0.27.0-s4 (commit 0bb78f7: BandTest, Diagnostics probes, chunk and rate overrides, print from storage). **Discrepancy:** those parts were culled the same morning at the owner's request; the bench brings the useful ones back as one optional folder, to move to `feature-ignore/` when testing is done. About 15–25 KB of flash; the original unit has about 175 KB spare.

**Built (0.27.0-s5, owner: "Yes go ahead", 25 Nov 17:11):** `src/features/test-bench/` — `TestBench.cpp` (feature, routes, the run on the printer task), `BenchPattern.h` (patterns made a slice of rows at a time: ruled grey with a 2-row line every 10 mm, grey by 8×8 ordered dots, solid; a ruler down the left edge: ticks every 1/5/10 mm, a block every 50 mm), `TestBenchPage.h` (Settings section, presets named after the Sheet's test IDs). Routes, all home only: GET `/api/bench`, POST `/api/bench/run|stop|clear`, GET `/api/bench/log.csv`. Choices per run (never saved): pattern, coverage, length (5–3000 mm; flash route up to 1500 mm), width %, prints and rest between (normal rest / none / seconds), rows per command, white tail, cut, where the picture is held (made as it prints; in memory first — original: pure IRAM + ordinary memory keeping 16 KB free, Pro: PSRAM; in flash first — `/bench.bin`), a darkness command (GS ( K ±6, DC2 # 0/15, GS | 0), stop sending after N KB (needs a tick; records the unsent bytes as owed, waits 40 s, `recoverStream()`, reports whether the printer answers). Measured: bytes, prepare ms, send ms, KB/s, longest single write (≈ the printer not taking data) and where in mm, time from first byte to the printed reply (cut + ESC v). One CSV line per print in `/bench.csv`; the last 12 on the page; `b` on serial prints the state. Paper/cover checked before each print (E04/E05 stop the run). Stop = after the current print (stopping mid-image is itself the risky test). After a run the queue rests as after a job (`restAfter`).
- **Core changes for it:** `PrintQueue::runOnPrinterTask()` back (called from the idle branch; normal jobs wait meanwhile), `restMsFor()`, `whiteTailRows()`, `restAfter()`. Invariant 1 now reads: outside code reaches the Printer only through queue jobs, `requestReconfig()`, or `runOnPrinterTask()` (test features). Invariant 2 exception: the bench's darkness commands are in its own folder, so they leave with it.
- **Tests:** compiles with no warnings on 4.0.0 (original 1,684,994 bytes, about 150 KB spare; Pro 1,712,440, about 250 KB spare) and 3.3.12; preview, `features_test.js` (bench runs P2 and the memory refusal in the preview; absent online and from the demo), all page suites; in the emulator (3.3.12 builds, both chips, serial-triggered runs in a scratch copy): the printer-task hook, memory hold (original: 98 KB in IRAM + pieces; Pro: PSRAM), flash route (98 KB written, read back) and results/CSV all work, each ending "printer not answering" as the emulator has no W5500. **The printing itself is untested until hardware.**
- **Sheet updated:** every Bench row's How names its preset; P1 notes the 161.5 vs ~213 mm/s discrepancy in older notes; P3's tail wording corrected (the tail is (26 − 0.137 × length) + 4 mm, only 4 mm past ~190 mm; none under 23 mm — my first wording "at least 23 mm" was wrong); P14 and R1 marked not in the bench (skip).

**First results (26 Nov, owner's two `bench.csv` files and log screenshots):**
- **Original unit** (free 49 KB, largest block 45 KB during runs): ruled 30%, full width. 50 mm done in 1.1 s; 400 mm sent in 2.1 s (~105 KB/s), done in 3.1 s → **~180 mm/s** on its printer. First wait for the printer at ~84 mm (~48 KB taken in before it holds the unit back). Stop after 20 KB (3 runs): **1 of 3 left the printer not answering**, the next run also found it not answering; it answered again about a minute later. Confirms rule: never stop mid-job.
- **Pro** (free 151 KB, largest 106 KB): 50 mm 1.7 s, 200 mm 2.8 s, 400 mm sent in 3.5 s (~63 KB/s), done in 4.6 s → **~113 mm/s** on its printer; first wait at ~100 mm (~58 KB), 1.2 s long. Stop after 20 KB (3 runs): the printer answered again every time. **Open question:** the run number went back to 1 three times (uptime 12, 96, 19 s) — the Pro started afresh 3 times during the session. Owner to say whether that was replugging/flashing; otherwise check `===== start:` lines in its log for CRASH.
- **Original, online photo:** 201 mm (113 KB raw) printed; 401 mm (226 KB raw, 61 KB compressed) refused 4× "out of memory (29–31K free, iram 45K)" over ~15 s, the page showed "Waiting for printer memory, trying again (4)…", then accepted and printed fine (233 KB sent in 1.96 s). The retry works; the limit is free memory at that moment, not the printer. Owner pleased with the message.
- **Discrepancies:** section 19's "~50–90 KB free" on the original: measured 49 KB at home during bench runs and 29–31 KB online while waiting. Older notes' 161.5 vs ~213 mm/s: this printer measured ~180 mm/s (from done times, includes the cut). The two units were on printers of different speed (model not yet stated).
- **Conclusion for "too long":** any fix keeps whole jobs (wait for memory, or store then print); streaming with a stop is ruled out.
- **Pro restarts:** the owner's own (replugging/flashing). Closed.
- **910 mm test chart online on the original** (`T3-910mm.png`, 512 KB raw → **71 KB** compressed): refused at once by the page, "room for about 52 KB". The owner asked for an override to see what happens.
- **Understanding, sharpened (not changed):** the online limit on the original is the **compressed** size against the memory free at that moment, never the length or raw KB. Photos compress about 3.5–7× (the 401 mm photo: 226 → 61 KB). The unit's own check (`allocRaster`: IRAM + pieces, keeping 16 KB free) is the safe one: it holds the whole photo or refuses. The page's early check (`photoRoom` × 1.2 + 2 KB, `photoRoom` taking 24 KB off for the relay request) is a cautious guess: the unit took 61 KB when the page's status said room for about 52 KB. Estimate for 71 KB: needs ~43 KB ordinary free during the upload (seen: 29–31 KB) — uncertain, hence the test.
- **0.27.0-s6 (26 Nov): "Try anyway".** After that refusal the photo card shows a tick, "Try anyway (the printer decides; may wait a minute)"; one print only (cleared after). The page skips its guess; the unit decides; the existing retry runs (12 × 3 s), then "too long for the printer's memory right now". Over 150 KB compressed is still refused at once (`MAX_RASTERZ_BYTES`). Page only (`WebUIImage.h`); original 1,686,322 bytes on 4.0.0 (+1.3 KB), Pro 1,713,768 (the Pro sends photos its own way, no change). Test: `tests/try_anyway_test.js` (in `npm run pages`); all page suites pass.
- **Next decision, after the owner's Try anyway result and T3 printed at home (6 parts: are the part breaks visible?):** (a) let the unit decide always and split online photos into parts that each fit (each part a whole job, so safe; seams as at home), or (b) store then print. If T3 at home shows no visible seams, (a) is the small, clean fix.

---

## 20. Templates and the designer (0.27.0-s7, 23 Dec)

**Owner's request (23 Dec):** build the designer from the plan, plus a coupon and voucher template (shapes, borders, typography, themes, pictures and symbols, optional fields, tear-offs, drag and drop, layers, snapping, undo, reusable templates). The coupons are ordinary templates made with the designer: editable, deletable.

**Decision changed:** the older rule "blocks only, never a free-form canvas" (section 2 item 7, section 16 item 5) is **withdrawn by this request**. The stack idea survives in two ways: anything added lands below what is already there, and a template can be set to grow in length, pushing later parts down.

**Where:** `src/features/designer/`, a feature folder like the others (move it out and the unit has no templates).

| File | What |
|---|---|
| `Designer.cpp` | Storage and routes. One file per template in LittleFS `/t`: a first line `{name,rev,t}` written by the unit, then the design as sent, streamed to flash (never held in memory) |
| `DesignerPage.h` | Part of the main page (12 KB): "Template" in the Style menu, the pick list, the fill-in form, saving |
| `web/engine.js` | Draws a design; used by the preview, the print and the designer, so they cannot differ. `clean()` treats every design as untrusted |
| `web/starters.js` | The starters and the seven themes, as plain designs |
| `web/editor.js` | The designer screen |
| `web/symbols.json`, `web/fonts/` | 54 symbols (Fluent Emoji High Contrast, MIT; four our own) and six font files (OFL, cut down and renamed "ST …" as the licence asks). `web/LICENSES.txt` |
| `web/build.js` | Packs all that into `DesignerFiles.h` (generated). **Run it after changing anything in `web/`**, then `make_pro.js`. A test fails if it was forgotten |

**Loading:** the script (36 KB gzipped) and fonts (58 KB) are fetched from the unit only when a template is first used, then kept by the browser until the version changes. The page unpacks the script itself (`DecompressionStream`; iOS 16.4+, Chrome 80+) because the relay does not pass `Content-Encoding`. No relay change.

**API (home and online; owner's choice of 8 Nov that visitors may edit templates):** GET `/api/templates`, GET `/api/templates/one?id=`, POST `/api/templates?name=&bytes=[&id=&rev=]` (multipart), POST `/api/templates/delete?id=`, POST `/api/templates/starter?key=&show=0|1` (`key=*` shows all), GET `/api/templates/file?n=`. Limits: 20 templates, 96 KB each, 64 KB of storage always left. An older revision cannot overwrite a newer one (409; the page offers to save as new).

**How it behaves:**
- Starters live in the page, not in storage. Deleting one only notes its name; "Bring back the starters" returns them all. Editing one saves your own version in its place.
- A text can be marked "Ask for this when printing". The form then asks for it; left empty it prints a line to write on, or nothing. Kinds: one line, several lines, date (`+90` = 90 days from today), number (goes up by one after each print, per device).
- Too much text: a growing template pushes the rest down; a fixed coupon shrinks that text to its space.
- Pictures are shrunk to grey JPEGs (about 45 KB of text at most) inside the template and dithered at their final size and angle.
- Coupons up to 72 mm wide; "Print sideways" allows up to 40 cm long.
- Saved, drafts and scheduled prints keep the template's key and the words, not filled-in pictures; if the template was deleted they say so. A scheduled print keeps the finished drawing, so its dates are those of the day it was scheduled.
- On the original unit a template goes as **one compressed job** when it fits `photoRoom` (a framed coupon has no white row to split at); otherwise in parts as before (`sendWhole` in `WebUIImage.h`).
- The public demo leaves the Kinky coupon out.

**General hook:** `window.STYLE_EXT` (`WebUITemplate.h`) lets a feature add a style with its own form, drafts and saved prints. The Parking fine still uses its older, direct hooks.

**Sizes (4.0.0):** original 1,808,662 bytes of 1,835,008, **about 26 KB left**; Pro 1,835,472 of 1,966,080, about 127 KB left. The original unit is getting tight: moving the test bench to `feature-ignore/` when the limit tests are done gives about 28 KB back.

**Tested:** `tests/designer_test.js` (53 checks: every starter, border, pattern and shape; mouse and finger; undo, layers, lock, tear-offs, fields, conflicts, hostile designs; home, online, Pro, demo); `tests/host/templates_test.sh` (19 checks: the real `Designer.cpp` against a stand-in file system); all earlier page suites; both units compile on 4.0.0. **Not tested:** real hardware, real phones, paper, board package 3.3.x, the emulator and the relay harness.

**Owner checks after flashing:** pick each coupon and print two or three; the thin lines and small print are readable; edit one on the phone (drag, resize, turn, save); open the page on a second phone and see it there; print one online; restart the unit and check the templates are still there.

**Left from the plan:** speech palm cards (several slips from one form), templates the Pro draws by itself with that day's date (stage 4's other half), kiosk decorations.

### 20.1 Zoom, photo styler and sharing (0.27.0-s8, 23 Dec)

**Owner's request (23 Dec):** zoom in the designer; photos where the symbols are, with a styler that suits the theme (his example: his own face cut out of a photo or screenshot); a list of templates in Settings with Private, Visible (default) and Public.

**Photos as symbols** (`web/styler.js`, `window.DZ_STYLE.open()`): trace, oval, heart or whole; "Snap to the edge" moves the traced line to the strongest edge nearby; eight looks (`LOOKS` in `engine.js`), brightness, contrast, edge (none, black, white, sticker). Each theme names its look (`pic` in `starters.js`). **Rule: looks only turn the photo's own tones into black and white; no generated features, no automatic face finding.** A design keeps its photos once in `imgs` (12 at most, about 20 KB each) and uses them as symbol `p:<n>`; unused ones are dropped on saving. The owner's photos were used for testing only and are **not** in the repository.

**Who sees a template** (Settings → Templates, home network only):

| Setting | Home | Your online link | Other printers |
|---|---|---|---|
| Private | yes | no (list, open, edit and delete all answer as if deleted) | no |
| Visible (default) | yes | yes | no |
| Public | yes | yes | view, fill in, print, save a copy |

- Kept in `/t/share.txt`, apart from the designs; enforced in `Designer.cpp`, not in the page. Starters offer Private and Visible only, as every printer already has them. "Clear storage" puts all back to Visible.
- What is made from a Private template starts Private; a new number always starts Visible.
- API: POST `/api/templates/share?id=|key=&s=0|1|2` (home only); GET `/api/templates/public[?id=]`; the list also gives `s` and `starters` at home.
- **Limits to know:** "Private" means anyone on the home Wi-Fi can still see it. A Saved item or draft made from a Private template still shows its title online. A copy another printer has taken stays theirs after you make yours Private. Public includes the photos in the template.

**From other printers:** relay 0.28 (`/_r/templates`, see `relay/CHANGELOG.md`) passes the question to the other printers that are online; nothing is stored at Cloudflare, so a template is only there while its printer is. At home the page asks through the printer's own online link, so online printing must be on. Until 0.28 is deployed the button says so.

**Sizes (4.0.0):** original 1,825,414 of 1,835,008, **about 10 KB left**; Pro 1,852,200 of 1,966,080, about 111 KB left. The test bench went in 0.27.0-s9; the current sizes are at the top of this file.

**Tested:** `tests/designer_test.js` (76 checks), `tests/host/templates_test.sh` (31), new `tests/shared_test.js` (20, against the real relay code under `wrangler dev --local`), the page suites; both units compile on 4.0.0. **Not tested:** hardware, paper, real phones, board package 3.3.x, the emulator.

### 20.2 No gaps, and direction on the paper (0.27.0-s10, 23 Dec)

**Owner's request (23 Dec):** reduce the blank strip above coupons "by printing nothing, then cutting, then continue printing", as a tick called "No gaps" in the designer, with other prints unchanged; and turn a template to landscape or portrait.

**Why there is a gap:** the cutter sits about 19 mm past the print head (measured on the owner's printer). Feeding blank paper and cutting would only leave another 19 mm. So the first ~17 mm of the coupon are printed, which carries its top edge just past the cutter; the blank strip is cut off there; the rest follows.

**How:**
- Design field `nogap` (off unless ticked). The page picks the row (`trimRow()` in `engine.js`: 1.5 to 3.5 mm above the top, the row with the least ink, because the paper stops there) and sends `&trim=<rows>` with the first part, only when Cut is on. Scheduled prints keep it as `"g"` on the first step.
- `PrintJob::trimRows`; `renderRaster()` ends a raster command exactly at that row, sends `GS V 1` (partial cut, no feed) and carries on in the same stream, so the rule "never stop mid-job" holds. Ignored when Auto cut is off, or with fewer than 40 rows left to print.
- The gap differs between printer models: Settings → Templates → "Blank paper above a print (mm)", 8 to 40, kept in `/t/gap.txt` ("Clear storage" puts it back to 19). API: POST `/api/templates/share?gap=<dots>`, home only; the list gives `gap`.
- **If a printer misbehaves:** a cut through the coupon means the gap is set too large; a long blank feed at the cut means it treats `GS V 1` as feed-and-cut, so try `ESC m` or `ESC i` in `EscPos::cutHere()`. A faint line at the cut row is the paper restarting.

**Direction on the paper** replaces "Print sideways": `side` with `fill` turns the drawing and scales it so its height fills the paper's width (up to 40 cm long). The design is never changed, so turning back gives exactly the same design. Older sideways designs have no `fill` and print as before. It turns the same layout; it does not rearrange it into a tall one.

**Sizes (4.0.0):** original 1,799,634 of 1,835,008, about 35 KB left.

**Tested:** new `tests/host/trim_test.sh` (25 checks: the firmware's own print code against a pretend printer reading the bytes), `designer_test.js`, `templates_test.sh`, the scheduler tests, all page suites, the relay suite. **Owner checks:** the Movie coupon with No gaps on each printer model: about 2 to 3 mm above it, a small offcut, no visible join; then one turned to Portrait.

**Owner checks after flashing (s8):** trace a face on the phone and print it in two or three looks; pinch to zoom; make a template Private and open the online link on mobile data (it must be gone); after relay 0.28, make one Public and find it from the second printer.
