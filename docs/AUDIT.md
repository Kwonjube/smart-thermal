# Smart Thermal — Firmware Optimisation and Printing Audit

**25 Oct 2026. Covers v0.24.7 (production), plus v0.24.8-rz and v0.24.9-rz-audit (trial builds).**

**Status: CLOSED 25 Oct. Outcome: v0.25.0 (see the end).** Desk audit done; device measurements taken on 25 Oct. Nothing in production changes until the owner approves. The brief arrived cut off at "Testing Requirements … Small, medium", so the testing section below follows the rest of the brief.

**Sources.** The code; the build's memory map (`xtensa-esp32-elf-nm`); the core's `sdkconfig` (esp32-libs 3.3.12); the owner's logs of 24–25 Oct; the relay Activity log; and PC tests. "Est." marks an estimate that the measurement build will replace with a device figure.

---

## Summary

| Question | Answer |
|---|---|
| Can a cleanup alone get online photos to print? | **No.** It frees about 13–18 KB in total, but not as one block. The online photo still needs about 63 KB. |
| Why did 0.24.3's storage route answer 507? | **Found (25 Oct):** the filesystem reports itself 100 % used, but its files total 185 KB. About 2 MB is lost to orphaned blocks, so only a reformat recovers it. |
| Can the TLS memory be reduced within the Arduino IDE? | **No.** The buffers are fixed at 16 KB in and 16 KB out inside the precompiled core. Shrinking them means rebuilding the core libraries. |
| Must the link be closed to print? | **At home: only while memory holds the photo** (0.24.7). Flash-backed or compressed printing would remove the need altogether. |
| Does compression help? | **Only with ordered dithering.** Atkinson photos shrink to 93 %, Bayer photos to 37–41 %, and text or drawings to about 13 %. |
| Best route to large images, local and online | **Flash-backed printing** (once storage is cleared), with compression as an optional extra online. Section 3 has the numbers. |
| Does the 20 s target hold? | **Yes, comfortably,** for images up to 128 KB. Printing is limited by data at about 90 KB/s: a 128 KB image takes about 1.5–2 s on paper. |

---

## Measured on the printer (25 Oct, v0.24.9-rz-audit)

| Measure | Result |
|---|---|
| Boot (link down) | Free 149 KB, largest block 91 KB |
| After Wi-Fi joined | Free 151 KB, largest block 91 KB |
| Secure link | **48 KB, up in 2.2 s.** Free 143 → 95 KB; largest block 51 KB |
| Online photo held (compressed, 25 KB) | Free 61–62 KB, largest block 35 KB, in one piece |
| Home photo held (62.6 KB, link closed) | Free 72–73 KB, largest block 35 KB, in 1–2 pieces |
| **Lowest free ever** | **2 KB**, at the first home photo. The piece allocator took whole blocks and checked the floor only at the end. This probably caused the 1006 drop at 14:40:50. **Fixed in 0.24.10:** the floor is now checked before every piece; a simulation over 20,000 random heaps gave a lowest of 17 KB (was 2 KB). |
| Stack headroom (unused) | loop 5.2 of 8 KB; printer 3.3 of 6 KB (lowest after prints); **online 9.7 of 16 KB**, so it could drop to about 10–11 KB and save about 5 KB |
| Online compressed photo (576 × 890) | 25 KB sent; upload 44–60 ms on the unit; checked in 71 ms; decoded at 109–111 KB/s (faster than the printer's 94 KB/s); **757 ms from upload to finished** |
| Home photo (576 × 890) | 62 KB; upload 82–124 ms; 756–1368 ms from upload to finished, plus about 3 s for the make-room retry |
| Smaller online photos | 432 × 667: 16 KB compressed (45 %), 597 ms; 288 × 445: 8 KB (52 %); 144 × 222: 2 KB (68 %). Smaller images compress less. |
| Banding evidence | Same on both routes: one command, longest gap about 175 ms near 51 mm, nothing visible on paper |
| **Storage** | **2,176 KB total, 2,176 KB used, but files add up to only 185 KB** (logs 170 KB, items 15 KB). About 2 MB is in use with no file to show for it: blocks orphaned in the filesystem itself (likely from an earlier format, partition or flashing change; "Erase All Flash" is off). It is not the OCR files, which would have been listed. Only a reformat recovers the space. Drafts, saved items, scheduled prints, history and the saved log would be lost (back up drafts first). |
| On paper | Home (Atkinson) and online (Bayer) both printed cleanly with no banding. The owner rates both "a charm". |

## Measured on the printer (25 Oct afternoon, 0.24.9–0.24.10) — root cause of the freezes

**What happened:**
- 0.24.10 restarted at 3:28 pm (the relay saw "up 10 s").
- "Lowest ever" byte memory was 0 KB.
- Online uploads of 31–47 KB compressed kept failing with "out of memory (67K free, 35K block)", even when 31 KB should have fitted.
- A long home print earlier (129.6 KB, 0.24.9) left the printer unreachable until it was power-cycled. Stopping mid-transfer wedges it (section 10 of the handover).

**Cause:**
- `ESP.getFreeHeap()` and `ESP.getMaxAllocHeap()` count `MALLOC_CAP_INTERNAL`. On the ESP32 that includes the spare IRAM heap: about 35 KB that only takes 32-bit access, which `malloc()` never gives to byte buffers.
- The constant "35K block" in every online log was that IRAM. It stayed 35K even while a 31 KB photo was held.
- So every decision (the piece allocator's 16 KB floor, the single-block guard, the online link's 48 KB start check) overestimated usable memory by about 35 KB. Byte memory ran out, and the unit crashed mid-job.

**Fixes in 0.24.11:**
- All memory decisions and logs use byte memory only (`Mem.h`: `MALLOC_CAP_8BIT`). IRAM is reported separately (`iram NK`).
- **The IRAM is now used.** `RasterPieces` can hold image or compressed bytes in IRAM through aligned 32-bit loads and stores only (`wordGet`/`wordPut`; `each()` copies out through a 256 B buffer; the decoder reads through `byteAt`). This adds about 35 KB of photo room with no effect on anything else.
- Allocation order: IRAM alone if the image fits; else one ordinary block (the v0.18 path); else IRAM plus ordinary pieces. Ordinary free memory never drops below 16 KB.
- Compressed (online) images may be up to 512 KB decoded (about 910 mm) in one job, with up to 150 KB compressed (relay limit 160 KB). Only the compressed bytes are held.
- Page: waiting messages ("Waiting for printer memory, trying again (n)"). It gives up after about 45 s with "not enough printer memory for this picture right now - try a smaller width". It refuses over 150 KB compressed before sending.
- PC tests: pieces and decoder pass with word pieces mixed in (ASan/UBSan).

**Estimated limits with 0.24.11** (to confirm on paper):

| Route | Room for the held image | Fits in one job |
|---|---|---|
| Online, compressed | About 75 KB compressed (IRAM 35 + about 40 ordinary) | Photos up to about 180 KB raw (about 320 mm); forms and text far longer. A test 447 mm form is 49 KB compressed (19 %). |
| Home, Atkinson, link up | About 75 KB | The 62.6 KB test photo **without** closing the link |
| Home, link closed (make-room) | About 110 KB+ | Up to the 128 KB cap (about 227 mm); longer goes in parts |

## 1. Firmware and RAM cleanup

**Where the RAM goes.** About 82 KB is fixed at build time; the rest is used while running.

| Item | RAM | Where it comes from |
|---|---|---|
| Log ring (`s_ring`) | 16 KB fixed | `Log.cpp`, kept across resets |
| Job history (`jobStore`, 100 records) | 7.8 KB fixed | `JobStore.h` `CAPACITY` |
| Wi-Fi and networking stack (core) | about 30 KB while running, plus core fixed data | ESP-IDF |
| Secure link (TLS 16 + 16 KB plus session) | about 40–50 KB while connected | `sdkconfig`: `MBEDTLS_SSL_MAX_CONTENT_LEN=16384`, symmetric |
| `online` task stack | 16 KB while running | `Online.cpp` |
| `loopTask` stack | 8 KB while running | core |
| `printer` task stack | 6 KB while running | `PrintQueue.cpp` |
| Relay session buffer | 4 KB while running | `RelaySession.h` `BUF` |
| Web pages (about 190 KB) | 0 | Already in flash, not RAM |

**Recommended changes, with estimated savings.** The measurement build confirms the figures.

| Change | Est. saving | Risk |
|---|---|---|
| Log ring 16 → 8 KB | 8 KB | Less history after a crash; the saved log on flash keeps the rest |
| Job history 100 → 50 records | 3.9 KB | Shorter "Recent prints" |
| `online` stack 16 → 10–12 KB, sized from measured headroom | 4–6 KB | Stack overflow if sized too tight; only change it after measuring |
| `printer` stack, sized from headroom | 0–2 KB | Same |
| `BUILD_TRAINER 0`, `BUILD_BENCH 0` | 0.5 KB RAM, 12 KB flash (measured) | Lose the bench and trainer menus |
| Pulse line every 30 s → 5 min | Flash wear, not RAM | Coarser trace |
| **Total** | **About 13–18 KB** | |

**Fragmentation is the real limit.** The fixed savings enlarge the smaller memory region, not the 110 KB region where photos land. The secure link splits that region: with the link up, the largest block is 35–55 KB even with 65–97 KB free. A cleanup helps the margins but does not raise the single-block ceiling past the link.

**Temporary resources.** No leaks were found in the image path. Raster buffers, pieces and decoder windows are freed on every exit path (`resetRasterUpload`, `freeJob`, render failure paths). The measurement build reports the lowest free memory ever seen, which would reveal slow leaks.

## 2. Image printing from storage (flash-backed)

**Feasibility: good, once storage has room.** The 0.24.3 build already did steps 1–6 for home photos:
1. stream to `/photo.bin` in 1.4 KB writes;
2. check the length;
3. read back 8 KB at a time;
4. send as one raster job;
5. delete the file in `freeJob`, so reprints still work until the job ends.

| Aspect | Finding |
|---|---|
| RAM | About 9 KB while printing (8 KB read buffer plus the file handle). Independent of image size. |
| Storage needed | The image plus a 32 KB margin. |
| Why 507 | The check is correct: LittleFS reports 2,176 of 2,176 KB used. **Measured 25 Oct:** the files total only 185 KB, so about 2 MB is orphaned blocks. It is not OCR leftovers, which would have been listed. A reformat recovers the space, at the cost of the stored items, history and logs. |
| Reliability | Reading flash can stall while a flash write runs. 0.24.3 paused routine log saves during the photo (`Log.hold`). The printer's ~18 KB buffer covers short stalls. **Needs a paper check for faint lines.** |
| Time | Writing to LittleFS runs at about 50–100 KB/s (est.), adding about 1–2 s for a 128 KB image. |
| Queue, pacing, recovery | Unchanged: coverage comes with the upload; a reprint reads the file again; the file lives until the job ends. |

## 3. Compression and maximum size

**Measured on the owner's photo** (576 × 890 dots, 64,080 B raw). Each result was checked byte for byte with the reference Heatshrink.

| Dither and compression | Compressed | Ratio | Notes |
|---|---|---|---|
| Atkinson + Heatshrink (W11 L4) | 59,737 B | 93 % | Near-random dots |
| Atkinson + zlib-9 | 50,198 B | 78 % | Decoder too heavy for this unit |
| Bayer 8×8 + Heatshrink | 24,280 B | 37 % | Flat highlights |
| **Bayer, tone range 24–232, + Heatshrink** (0.24.8-rz) | **26,461 B** | **41 %** | Page encoder; whites stay white |
| Text-like test image | 7,233 of 57,600 B | 13 % | |
| All white or all black | 4,502 of 36,000 B | 13 % | Limited by W11 L4 (max match 16 B); RLE would be smaller |
| Random data | 33,513 of 30,000 B | 112 % | Grows; the unit allows up to raw + 12.5 % |

On the brief's test scenario: a 90 KB **Bayer** photo would be about 36 KB, and a 90 KB **text** image about 12 KB. A 90 KB **Atkinson** photo stays at about 84 KB. 20 KB is reachable only for text-like images.

**Run-length encoding:** good for blank space and text, poor for any dithered photo. Heatshrink covers both, so plain RLE adds nothing.

**Costs of the decoder:** 2 KB window while checking, 3 KB while printing; about 2.6 KB of flash. Browser encoding takes about 33 ms.

**Maximum image size per method.** Full width is 576 dots, 72 B per row, about 0.56 KB per mm. "Est." figures are pending the trial.

| Method | Home | Online | Limited by |
|---|---|---|---|
| Current RAM (0.24.7) | About 80 KB, about 140 mm (est.) | Under 63 KB (measured: 63 KB fails); about 45 KB, about 80 mm (est.) | Largest block, after closing the link at home |
| Optimised RAM (section 1 cleanup) | About 85 KB (est.) | About 50–55 KB (est.) | Same; the cleanup barely moves the single block |
| Compressed RAM (0.24.8-rz, Bayer) | Not used | About 110 KB raw, about 195 mm (est.) | Compressed size must fit about 45 KB of pieces |
| Flash-backed | Storage and policy, e.g. 128 KB+ | 160 KB raw, about 280 mm | Relay body limit of 160 KB |
| Compressed + flash-backed | Not needed | About 390 KB raw Bayer, about 680 mm | Relay 160 KB compressed |

**Recommended production limit:** 128 KB raw (576 × about 1,820 rows, about 227 mm), home and online. That is the firmware's existing cap, and it stays under the relay's 160 KB with a safety margin. The page should check the size before upload.

## 4. Cloudflare connection and TLS

| Technique | Supported in the Arduino IDE (core 3.3.12)? | Effect |
|---|---|---|
| Persistent connection | Yes (in use; ping every 45 s) | Link drops about hourly (code 1006) and reconnects in seconds. Cause unknown (open item 4). |
| Smaller TLS buffers (`SSL_MAX_CONTENT_LEN`) | **No.** Fixed at 16 KB in the precompiled libraries. | Would save about 16–24 KB, but needs a core rebuild (esp32-arduino-lib-builder) or Arduino-as-ESP-IDF-component. |
| Variable buffer length (`MBEDTLS_SSL_VARIABLE_BUFFER_LENGTH`) / asymmetric in and out | **No** (not set) | Same: needs a core rebuild. |
| Dynamic TLS buffers (`MBEDTLS_DYNAMIC_BUFFER`) | **No** (not in this core's config) | Same. |
| Session resumption (tickets) | mbedTLS has it (`CLIENT_SSL_SESSION_TICKETS=y`); esp-tls ticket support is off and `NetworkClientSecure` does not expose it | Saves handshake time (about 1–2 s), not idle RAM. Low value. |
| TLS 1.3 | Off in this core | No RAM gain expected. |

**Certificate checking:** stays as is (the core's CA bundle).

**Recommended connection strategy:**
- Keep the link up. Stop needing the room it takes: use flash-backed printing for large images (home and online), and compression as an optional extra online.
- The 0.24.7 "close the link for a home photo" step then becomes a fallback, or can be removed.
- The measurement build records the link's real cost and connect time (`[audit] link up in … ms, using … KB`).

## 5. Logging and measurements

**Today:**
- **On the unit:** serial output; a 16 KB RAM log ring; `/trace.log` on flash (rolls at 96 KB, saved every 30 s or 4 KB); a pulse line every 30 s.
- **On the relay:** the Activity log (connects and drops with reasons, failed requests with the printer's error text, KB and seconds, slow answers, flood guard; 30 days or 3,000 lines).

**Recommended split:**

| Record | On the unit | On the relay | Why |
|---|---|---|---|
| Free memory, largest block, lowest ever, stack headroom | Yes (5-min line + at events) | Hello only (already sends `heap`) | Only the unit knows them |
| TLS cost and connect time | Yes, once per connect | Connect time (already) | |
| Image raw and compressed bytes, dimensions | Yes, per job | **Add:** bytes in per print request (it has `len`) | Correlate both sides |
| Upload, check and print times | Yes, per job | **Add:** transfer duration and throughput per request | |
| Storage free and biggest files | At boot | No | |
| Allocation failures | Yes (`out of memory (…K free, …K block)`) | Already logs the error text | |
| Connection failures and reconnects | Last reason sent in the next hello (already) | Yes (already), long-term record | |
| Print completion | Yes (job done or failed) | **Add:** parse `jobId` from the 202 reply and log it | Matching job ids on both sides |
| Content, visitor IP and names | Never | Never (already excluded) | Privacy |

**Changes after the trial:**
- Shrink the unit's log ring to 8 KB, set the pulse to 5 minutes, and keep the per-job `[audit]` line.
- On the relay, log `jobId` + bytes + duration for print requests: a small Worker change, reviewed first.

---

## Testing plan

The brief's testing section is truncated; this follows the rest of the brief.

**Done on the PC:**
- Compression ratios (above).
- Decoder correctness, both ways against reference Heatshrink.
- Malformed, cut-short, oversized and trailing data refused; 2,000 garbage inputs with no crash (ASan/UBSan).
- Piece copy and read (5,000 random splits).
- Browser preview: local Atkinson, online Bayer compressed (26,461 → 64,080 B exact).
- Firmware compiled with each switch on and off.

**On the printer, with v0.24.9-rz-audit:**
1. Power on, wait 1 min, copy `/log`. This gives the `[audit] storage` lines (the 507 answer), boot memory, memory after Wi-Fi, and `link up` cost and time.
2. Print the test photo at home. Expect the `[audit] upload home`, `photo held`, `job … printed in … ms` and `after print` lines.
3. Print it online: the compressed route. Expect the `[rz]` and `[audit] upload online … compressed` lines, plus the relay Activity log.
4. Small, medium and large: the photo at 25 %, 50 % and full width, home and online.
5. Leave it 10+ minutes for `[audit] mem 5-min` and `stacks unused` (needed to size the task stacks).
6. Mid-photo cover open or paper out (E01), and a hard-fault reprint if it happens (E02).

**After the data:**
- Approve the RAM cleanup list.
- Clear storage, if the suspect files are confirmed.
- Choose flash-backed and/or compressed printing for production.
- Set the 128 KB limit in the page.
- Remove the `RZ-TRACE` and `AUDIT_TRACE` code.


---

## Outcome (25 Oct, evening) — v0.25.0

**Measured on 0.24.11 (owner's printer):**
- **Home photo, 62.6 KB:** printed, once after make-room and once straight away.
- **Online, 112.8 KB photo (31 KB compressed):** printed in 1.2 s.
- **Online, 195.6 KB form (56 KB compressed):** printed as one 347 mm job, after about 30 s of retries.
- **Online, 229–251 KB forms (69–76 KB compressed):** too big; refused after about 45 s.
- **Home, 251 KB form (photo route, parts of 128 KB):** never fitted. That is about 121 KB of room with the link closed, and the page sent 127 KB parts.
- **Byte memory with the link up:** 28–41 KB free during an online request (55 KB idle).

**Last fault found:** "IRAM" taken with `MALLOC_CAP_EXEC` often came from the dual-mapped D/IRAM, which is ordinary RAM. That caused "lowest ever 1K".

**Fixes in 0.25.0:**
- `Mem::probeIram()` finds the pure IRAM (35 KB expected) at boot, and `iramTake()` refuses any address outside it.
- Home Text & drawings images go compressed as one job (a form of 400+ mm is about 20–30 %).
- Home photo parts are capped at 96 KB.
- The status reports `photoRoom`, so the page refuses an online image that is too big at once, with the size and the room.

**Removed:** the `[audit]` and `[rz]` logging, `Audit.h/.cpp`, and the `AUDIT_TRACE` and `RASTERZ_EXPERIMENT` switches. Compressed images are now standard.

**Still possible later, not planned:**
- section 1 RAM cleanup (online stack 16 → 11 KB, log ring 16 → 8 KB, history 100 → 50; about 13–18 KB in total), which would raise the online limit;
- reformatting storage, if storage-backed printing is ever wanted.
