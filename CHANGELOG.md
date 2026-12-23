# Smart Thermal changelog

Newest first. Firmware and printer page; the relay has its own (`relay/CHANGELOG.md`).
"Pro" entries apply only to SmartThermal Pro (ESP32-S3 with 8 MB flash and 8 MB PSRAM,
sketch `SmartThermalPro/`). The page's "What's new" link shows a short version of this
(`SmartThermal/src/web/page/WebUIPro.h`, `CHANGES`); keep the two in step.

## 0.27.0-s10 (23 Dec 2026) — No gaps, and coupons along the paper
Both units. Needs a first check on paper: the extra cut uses a printer command not used before.
- **No gaps** (a tick in the designer, off unless ticked, per template): the cutter sits about 19 mm
  past the print head, so every print starts with that much blank paper. With No gaps the printer
  prints until the top of the coupon has just passed the cutter, cuts off the blank strip, and
  carries on. About 2 to 3 mm stays above the coupon. No other print changes. Also when scheduled.
- **Settings → Templates → Blank paper above a print (mm):** 19 unless changed; it differs between
  printer models.
- **Direction on the paper** replaces "Print sideways": Landscape (across) or Portrait (turned, along
  the paper), enlarged to fill the paper's width. The design itself is not changed, so it can be
  turned back at any time.
- Print relay 0.28 as reviewed by the website chat: at most 2 template requests wait at one printer.

## 0.27.0-s9 (23 Dec 2026) — Test bench out
Both units. The limit tests are done: the Test bench moves to `feature-ignore/test-bench/` and is
no longer on the unit, which frees about 28 KB of flash. Download any results you still want
before flashing.

## 0.27.0-s8 (23 Dec 2026) — Photos as symbols, zoom, who sees a template
Both units. "From other printers" also needs print relay 0.28.
- **Zoom in the designer:** − / + buttons, two fingers, or Ctrl and the wheel. Tap the percentage
  to go back to the whole template.
- **Photos where the symbols are:** "+ Photo" in the symbol list. Trace round a face (or take an
  oval, a heart or the whole picture), snap the line to the edge, choose one of eight looks:
  Photo, Clean photo, Stamp, Comic, Newsprint, Engraved, Pencil, Drawing. Each theme suggests one
  and changes it with the theme. Usable as a symbol, in borders, lines and backgrounds. The looks
  use only the photo's own light and dark; nothing is generated. Same tool for all pictures.
- **Settings → Templates** (home network): Private (home network only), Visible (everyone who
  opens this printer; the default) or Public (other printers too, to view, print and copy).
  Enforced by the unit. A copy of a Private template starts Private.
- **From other printers** in the template form lists what other printers have made Public.

## 0.27.0-s7 (23 Dec 2026) — Templates and the designer
Both units. Style → **Template**: pick one, fill in what it asks for, print.
- **Coupons:** Movie, Circus, Kinky, Pizza, 2 for 1, Date night, I O U. Also Reminder, Recipe
  and Photo strip. All are ordinary templates: edit, copy or delete them, and bring them back.
- **Designer:** shapes, corners and cut-out lines; 12 border styles; 8 background patterns;
  text in 7 fonts with spacing, turning and curving; 54 symbols or any emoji; pictures; lines,
  boxes, QR codes, writing lines; several tear-off sections; fields asked for when printing;
  drag, resize, turn, snap, guides, layers, duplicate, lock, undo and redo.
- **Kept on the printer** (up to 20), so every device sees them; also usable online, in Saved,
  drafts and scheduled prints. "Clear storage" removes them.
- Feature folder `src/features/designer/`; `web/build.js` packs its scripts and fonts into
  `DesignerFiles.h`. `window.STYLE_EXT` lets a feature add a style to the Style menu.
- Original unit: a template goes as one compressed job when there is room (`sendWhole`).
- Flash on 4.0.0: original 1,808,662 bytes (about 26 KB spare), Pro 1,835,472.
- Tests: `tests/designer_test.js`, `tests/host/templates_test.sh`.

## 0.27.0-s6 (26 Nov 2026) — Try anyway
Page only, original unit. After an online photo is refused as "too long for the printer", a tick
offers **Try anyway**: the unit decides instead of the page's guess. One print only.
- Test: `tests/try_anyway_test.js`.

## 0.27.0-s5 (25 Nov 2026) — Test bench
Both units. A test feature, `src/features/test-bench/` (Settings → Test bench, home network,
Expert): prints test patterns (ruled grey, grey, solid; with a mm ruler) as one job on the
printer task, and measures bytes sent, KB/s, the longest wait for the printer (and where, in
mm) and the time to the printer's "printed" reply. One-test choices, never saved: length,
width, coverage, prints and rest between, rows per command, white tail, cut, where the
picture is held (made as it prints / in memory / in flash), a darkness command, and stopping
on purpose part way. Results on the page, in the log, and in `/bench.csv` (download).
Presets match the test checklist (P1–P11, M1, M4, X2). Move the folder to `feature-ignore/`
when testing is done.
- Queue: `runOnPrinterTask()` back (generic hook for test features), plus `restMsFor()`,
  `whiteTailRows()` and `restAfter()` so a test print paces like a job.
- Flash on 4.0.0: original 1,684,994 bytes (+28 KB; about 150 KB spare), Pro 1,712,440.
- `tests/features_test.js` runs two bench tests in the preview.

## 0.27.0-s4 (25 Nov 2026) — cleanup, folders, features, board package 4.x
Both units. Nothing a borrower uses changes except the photo dials.
- **Board package 4.x.** Builds with esp32 by Espressif Systems 4.0.0 (ESP-IDF 6, Mbed TLS 4)
  and still with 3.3.x. The crypto (online identity, update signatures, hashes) now goes
  through PSA Crypto (`src/core/Crypto.*`). Keys saved by earlier versions keep working
  (tested: old keys give the same public key; new signatures verify with the old code).
- **Files in named folders** (`SmartThermal/README.md`): `src/core`, `src/printer`,
  `src/queue`, `src/web` (+ `page`), `src/online`, `src/setup`, `src/slips`, `src/items`,
  `src/update`, `src/lib/qrcode`.
- **Features are folders.** `src/features/<name>/` is built in; `feature-ignore/<name>/` is
  not built at all. Move a folder to switch it; nothing else to edit
  (`feature-ignore/README.md`). The status lists the features built in (`system.features`).
  - **Kiosk: now off by default** (in `feature-ignore/kiosk/`; about 25 KB of flash).
  - Parking fine: built in (`src/features/parking-fine/`).
- **Removed (test-only):** the trainer, band tests, link/read-path/paper-out/density probes,
  the thermal profile, the memory ladder, the serial test prints (box glyph, checkerboard, full
  width, alignment, text job, grey fields), the keep-awake phantom print, the `[pulse]`
  heartbeat, the per-image `[band]` delivery-gap log, the delivery rate cap, print from
  storage (Settings switch, `/photo.bin`, `storePrint`), the Chunk rows setting (now always
  automatic), raw pre-commands on images, `BUILD_TRAINER` / `BUILD_BENCH` / `KEEPAWAKE_HOURS`.
  Serial keys left: `W` forget Wi-Fi, `A` welcome slip, `h` memory, `?` list.
- **Photos: Brightness is the only dial.** Contrast, Gamma, Threshold and Invert removed;
  the printer's saved defaults apply (Settings API).
- Original unit: the build stops with a plain message unless Tools → Partition Scheme is
  Huge APP (instead of "Sketch too big"). Settings for both units: `docs/ARDUINO-SETTINGS.md`.
- `tools/sign_update.js pubkey` writes `UpdateKey.h` again from the key you already have.
- Flash on 4.0.0: original unit 1,656,162 bytes (slot 1,835,008; about 175 KB spare),
  Pro 1,683,996 (slot 1,966,080). On 3.3.12: 1,601,309 and 1,621,119 (0.27.0-s3 was
  1,657,761 and 1,677,795): the cull saves about 56 KB, and 4.x costs about the same back.
- Tests: `tests/features_test.js`; `tests/host/onlinekey_test.sh`; `tests/emulator/run.sh`
  runs both emulator tests from scratch; `remote_test.js` brought up to date (levels, drafts
  update when asked).

## 0.27.0-s3 (8 Nov 2026) — Pro stage 3: signed updates, names
- **Pro: signed updates over Wi-Fi.** `tools/sign_update.js` makes the owner's key
  (private on the owner's PC; public in `UpdateKey.h`) and signs releases (`.stu` +
  `latest.json`). The unit checks the owner's website daily (`UPDATE_URL`) and the home page
  offers "Update available · Install"; Settings → Updates also takes a file. The header's
  ECDSA P-256 signature is checked before anything is written; the firmware's SHA-256 as it
  is written to the spare slot; versions must be newer. Restart when nothing is printing or
  waiting; a new version confirms itself after 90 s, otherwise the bootloader rolls back.
  Home network only. See `docs/UPDATES.md`.
- **Pro: names on online prints.** Visitors type their name under the version line (kept on
  their device); it prints small at the bottom right ("from Alex") on text and on the last
  part of a picture, and shows in Recent prints and the Waiting list at home. Preferences:
  "Show my name on prints". Settings → Online printing (and the setup page): "Visitors must
  enter a name to print" — then the name is needed and the preference is ticked and greyed
  out. Polite, not a lock: the page asks; the unit just prints what it is given.
- Preferences, online: where to find the rest of the settings (the printer's `.local`
  address).
- Pro: the print-from-storage test switch is hidden (PSRAM does the job).
- Emulator tests: `tests/emulator/update_test.py` (install, refuse, rollback);
  `tests/host/update_test.sh` (signature checks on a PC).

## 0.27.0-s2 (8 Nov 2026) — Pro stage 2: pictures in PSRAM, Waiting list
- **Pro: one picture, one print.** Pictures (photos and styled prints) up to 512 KB
  (about 90 cm at full width) are held whole in PSRAM and printed as one job, at home and
  online alike. The page sends them in 96 KB pieces (`/api/print/raster?u=&off=`), under
  the relay's 160 KB limit; no relay change. Online photos keep Atkinson dithering (no
  more Bayer/compression on Pro).
- **Pro: Waiting list.** Prints wait in a list (24 places, 5 MB) instead of a fixed queue.
  `GET/POST /api/queue`: hold, release, cancel, move up. Home network and owner devices
  may change any print; a visitor only their own (a random browser token, `?c=`). A print
  can be held or cancelled while it waits for the printer, never once sending has begun.
- **Pro: nothing lost to a stop.** A print waits up to 24 hours for paper, cover or
  power (was 30 minutes), and shows why in the Waiting list.
- **What's new** link under the version line (both units' page).
- Serial bench keys for the Waiting list (Pro, `BUILD_BENCH`); emulator test in
  `tests/emulator/`.

## 0.26.3 (8 Nov 2026) — Pro stage 1
- SmartThermal Pro builds from the same source: `PRO_BUILD` from the S3 target, S3 W5500
  pins, 8 MB partition table with two app slots (`tools/make_pro.js` makes
  `SmartThermalPro/`), PSRAM check at boot, "Pro" on the page and in admin. Clear build
  errors for wrong Arduino settings. No change for the original unit.
- Stale `Audit.cpp/.h` removed; stale comments fixed.

## 0.26.2 (26 Oct 2026)
- The QR code prints last on every slip, with the feed and cut, like a photo
  (PP-7600X printed slip QR codes blank). `ESC J 0` from 0.26.1 reverted.

## 0.26.1 (26 Oct 2026)
- Flip button per photo (selfies saved mirrored by the phone).

## 0.26.0 (26 Oct 2026)
- Knock slip with device and location, and an approve QR (relay 0.26).
- QR codes for links and drafts (`/api/qr.svg`); relay address fixed; owner page link
  always shown; "Turn off" from the owner page handled.
- Settings → Storage and reset: print-from-storage test switch, Clear storage, factory
  reset that erases NVS and formats storage. Take photo on phones.

## Earlier
See `docs/HANDOVER.md`, section 15 (0.9 to 0.25.0, Sep–Oct 2026).
