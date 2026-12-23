# Print relay changelog

Newest first. The relay is one file, `src/index.js`; deploy with `npx wrangler deploy`.

## Print relay 0.28: public templates between printers (firmware 0.27.0-s8)

Owner's request (23 Dec 2026): a template marked Public on one printer can be viewed, printed
and copied by others. **Reviewed 23 Dec 2026; ready to deploy.** Printers work as before without it.

### Change (src/index.js)
- `GET /p/<code>/_r/templates`: `[{ref:"<printer id>/<n>", name, by}]` from the other approved,
  online printers. `by` is empty unless that printer lets others see it.
- `GET /p/<code>/_r/templates/<printer id>/<n>`: one design, fetched from its printer at that
  moment (128 KB at most, must be JSON).
- The relay asks a printer only for `/api/templates/public`, which the firmware answers with
  Public templates alone. A 404 (older firmware, or not public) is not logged.
- `POST /api/templates/share` joins the paths refused before they reach a printer.
- **Added in the website review (23 Dec 2026):** at most 2 template requests wait at one printer
  (`SHARE_QUEUE`); more get 503. Without it, anyone with one printer's link could fill another
  printer's queue, so its own visitors, even on an extra-secure printer, could not print. A list
  not fetched because the printer was busy is asked for again next time, not remembered as empty.

### Why it is safe
- Nothing is stored: names are kept in memory for a minute, designs not at all. Nothing new in
  the database; no protocol or configuration change; no template names in the activity log.
- `access-control-allow-origin: *` on these two paths only, because a printer's page at home is
  another origin. No cookies are used or sent, and the content is public by its owner's choice.
- They are answered before the extra-secure check: they reveal nothing about the printer whose
  link is used, only what other owners published. A working `/p/` code is still needed, and
  wrong codes still count towards the limit.
- A printer is asked for its list at most once a minute (every 10 minutes if it has no such
  path), and a slow one holds up a visitor for 6 seconds at most.
- The page treats a design as untrusted: `clean()` reduces it to known values.

### Test
`tests/shared_test.js` (21 checks) against this code under `wrangler dev --local`: list, naming,
private/visible/waiting printers, forged references, extra-secure, caching, stuck and offline.

## Print relay 0.27: WebAssembly allowed on printer pages (for SmartThermal Pro OCR)

SmartThermal Pro (an ESP32-S3 unit with 8 MB of memory) will read text from screenshots
in the browser with Tesseract, served from the printer itself. Tesseract runs as
WebAssembly, which the printer-page policy blocked.

### Change (src/index.js, PRINTER_CSP)
- `script-src 'self' 'unsafe-inline'` becomes `script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval'`.
- Nothing else changes: no new paths, no protocol change, no storage change. The relay's
  own pages (ask, owner, admin) keep `OWN_CSP`, which allows no scripts at all.

### Why it is safe
- `'wasm-unsafe-eval'` allows compiling WebAssembly only. JavaScript `eval` and
  `new Function` stay blocked (tested below).
- The policy already allows inline script (`'unsafe-inline'`), which is far more powerful;
  WebAssembly runs in the same sandbox and can reach nothing a page script cannot.
- Pages that don't use WebAssembly (every printer before Pro) behave exactly as before.
- Supported by Chrome/Edge, Firefox and Safari 16+ (iOS 16+). Older browsers ignore the
  keyword; there, OCR simply won't start, and everything else works.

### Test (Chromium 153, local server sending the old and the new policy)
- Old policy: WebAssembly in the page blocked; in a same-origin worker blocked; eval and
  new Function blocked.
- New policy: WebAssembly in the page and in a same-origin worker allowed; eval and
  new Function still blocked.
- Not yet run under `wrangler dev`.

### Deploy
`npx wrangler deploy`. As with every deploy, connected printers drop and reconnect within
seconds. Not needed until the Pro text reader ships; it can go out with that release.

## Print relay 0.26: knock details, owner page link and Turn off

(Entry added 8 Nov: 0.26 was committed on 26 Oct without its changelog entry. Summary
from docs/HANDOVER.md.)
- The `device-request` notice adds `dev` (device type from the user agent, e.g.
  "iPhone, Safari", stored in the new `devices.kind` column) and `loc` (Cloudflare city,
  region and country). Known limit: iPadOS reports itself as a Mac.
- The ask page shows an "Information collected" note.
- Owner page `/p/<code>-a`: device type on each row; the printer link and its QR code
  (`/p/<code>/api/qr.svg`; only this page allows `img-src 'self' data:`); **Turn off online
  printing** with a confirm page and a one-time form token. It sends
  `{"t":"owner","a":"off"}`, sets `paused = 1` and is logged. If the printer is offline it
  says so instead.

## Print relay 0.24: activity log flood guard

From the website review: anyone with a printer link could add one log line per failed
request. 200 blocked requests made 200 lines in about a second, so the 3000-line history
could be pushed out.

### Change (src/index.js, log())
- **Repeats are merged.** The same event for the same printer within a minute adds to
  a count on its existing line instead of adding a new line. Shown as
  "GET /api/settings -> 403: Forbidden (... ) (x200, last 9:46:04 am)". Timings are left
  out of the match, so identical requests merge.
- **Per-minute cap.** Each printer, and the relay itself (for strangers), gets 20 new
  warning/error lines a minute. Beyond that, ONE line "More events this minute not
  shown (too many at once)" counts the rest (x N).
- Counting updates an existing line and never adds one, so a flood cannot push the
  history out.
- Rare events that need a printer key or admin sign-in (connects, admin actions) are
  not capped.
- Two columns are added automatically (`n`, `last`). No migration step.

### Test (wrangler dev, real code)
- 200 x GET /api/settings -> 1 line (x200).
- Then 50 different blocked paths in the same minute -> 18 lines + 1 "not shown" line (x32).

### Deploy
Replace src/index.js and run `npx wrangler deploy`. Includes everything from 0.23.1.

## Print relay 0.23.1 — admin activity log

Owner's request: "the admin page could save logs of things happening on the
site ... if there's an error the relay would log that and the issue."

### What it does
- New table `events` (created automatically; no migration step).
- Admin page: **Activity log** section at the bottom — newest 150 entries,
  filters (Everything / Problems only / per printer), and **Download all
  (text)** at `/log.txt` on the admin address (added to ADMIN_PATHS).
- Kept 30 days or 3000 entries, whichever is less (LOG_DAYS, LOG_KEEP).

### What is logged
- Printer connected / disconnected (with the close code and how long it was up).
- Firmware 0.23.1+: on reconnect the printer reports why its last link ended,
  its uptime, largest free memory block and drop count ("Printer's last drop: ...").
- Join requests, refused hellos, "too many waiting" refusals.
- Admin actions (approve, decline, switch on/off, new link, forget).
- Every FAILED visitor request: method + path (no query, no body), status, the
  printer's error text, KB sent, seconds, guest/owner. Covers relay refusals
  (blocked, paused, offline, too large, busy) and timeouts (504).
- Answers slower than 30 s (logged as "OK but slow").
- Extra secure: "A device asked to print" (no name), wrong owner codes, lock-outs.
- Link guessing: an address crossing the limit (no IP stored).

### What is NOT logged
Printed content, request bodies, query strings, visitor IPs, visitor names,
cookies. The header comment and the admin page wording say so.

### Test (local, wrangler dev)
Printer harness with a mock unit failing one photo upload:
  POST /api/print/raster -> 400: out of memory (41000 free) (0 KB in, 0.0 s, guest)
  GET /api/settings -> 403: Forbidden
  Disconnected after 5 s (code 1006 ...)
  Connected (fw ..., up 2.5 h, largest free block 50 KB, 3 drops since start).
    Printer's last drop: connection ended: relay silent for 2 minutes

### Deploy
Replace src/index.js and `npx wrangler deploy`. No config change.

## Relay change for firmware 0.23 (21 Oct 2026, from the ESP32 chat)

**Feature:** the printer's owner can **pause online printing** from the
printer's Settings at home. The printer then reconnects and sends
`"paused": true` in its `hello`.

**Changes in `src/index.js`**:

1. **New column** `printers.paused`, added once with a guarded `ALTER TABLE`
   alongside the existing `csrf_hash` one.
2. **`hello.paused`** is stored on every hello: true counts, anything else
   counts as false. Printers on older firmware send nothing, so they read as
   not paused.
3. **`forward()`:** when the printer is paused, `POST /api/print/*` and
   `POST /api/items/run` are answered by the relay with
   **503 "Printing is paused by the printer's owner."** (`Retry-After: 600`),
   and are not forwarded. Everything else still reaches the printer: the
   page, history, drafts and saved items. The printer refuses paused prints
   itself as well.
4. **`/_r/printers`** entries gain `"paused": true|false`. The printer page
   shows "Online, paused".
5. **Admin:** each printer card shows **Paused by owner: Yes/No**.

Nothing else changes: no new routes, headers or storage beyond the one
column.

**Tested here:** this file was run locally with `wrangler dev`, with a
test-only approve hook not included in this copy. A paused printer's page
loaded (200), a print was refused at the relay (503 with the message above),
and saving an item still went through (200). `node --check` passes.

**Deploy:** `npx wrangler deploy` as usual. The column is added on first
use.

