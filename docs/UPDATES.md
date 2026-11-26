# SmartThermal Pro — signed updates

From v0.27.0-s3, a SmartThermal Pro can update itself over Wi-Fi, but only with
firmware **signed with your own key**. Where a file comes from doesn't matter: the
printer checks the signature against the public key built into it and refuses anything
else before a single byte is written.

The original (4 MB) unit has no spare app slot and keeps updating by USB.

## Once: make your signing key (your PC)

You need Node.js 18 or later (you already have it for `npx wrangler`).

1. In a terminal in your repository folder (`C:\Git\smart-thermal`):

   ```
   node SmartThermal\tools\sign_update.js keygen
   ```

   - It writes your **private key** to `C:\Users\<you>\.smartthermal\update-signing-key.pem`.
     It never goes in the repository (and `.gitignore` refuses `*.pem` files anyway). **Copy that file to a USB stick and put it in a drawer.**
   - It rewrites `SmartThermal\src\update\UpdateKey.h` with the **public key**. That file
     is public by design: it can check signatures, never make them.
2. `node SmartThermal\tools\make_pro.js` (copies the change into `SmartThermalPro\`).
3. Compile and flash `SmartThermalPro` **by USB** as usual. From now on this unit takes
   updates signed with your key, and only those.

Settings → Updates then says "This printer: v… Pro". If it says "Updates over Wi-Fi are
off", the unit was built before step 1.

**After replacing the `SmartThermal` folder with a new version** (from 0.27.0-s4 the key
lives in `src\update\UpdateKey.h`, and a new version's copy is the empty placeholder):

```
node SmartThermal\tools\sign_update.js pubkey
```

writes it again from the private key you already have (no new key). `sign` refuses to
sign if the two don't match, so a mismatch can't slip through unnoticed.

## Each release

1. Change `FIRMWARE_VERSION` in `SmartThermal\src\core\Config.h` (it must be newer:
   `0.27.0-s3` → `0.27.0-s4` → `0.27.0` → `0.27.1` …), run `make_pro.js`.
2. Arduino IDE, `SmartThermalPro` open, same Tools settings as always:
   **Sketch → Export Compiled Binary**. It makes `SmartThermalPro.ino.bin` in the
   sketch's `build\esp32.esp32.esp32s3\` folder (not the `merged.bin`).
3. Sign it:

   ```
   node SmartThermal\tools\sign_update.js sign SmartThermalPro\build\esp32.esp32.esp32s3\SmartThermalPro.ino.bin
   ```

   This writes `dist\updates\pro\smartthermal-pro-<version>.stu` and `latest.json`.
4. Give both files to the website chat for
   `https://justifiedsystems.com.au/lab/smart-thermal/updates/pro/` (replace
   `latest.json`; older `.stu` files can stay or go).
5. Within a day (or at once with Settings → Updates → **Check now**) the home page shows
   **"Update available: v… Pro · Install"**.

You can also skip the website: Settings → Updates → **Install a file…** and choose the
`.stu`. Same checks.

## What the printer does

1. Reads the 132-byte header and checks its **signature** (ECDSA P-256) against
   `UpdateKey.h`. Unsigned, signed with another key, altered, for another chip, or **not
   newer** than what is running: refused, nothing written.
2. Writes the firmware into the **spare app slot** while hashing it (SHA-256). A hash that
   doesn't match the signed one, or an image the chip won't accept: refused; the running
   version is untouched.
3. Switches slots and **restarts once nothing is printing or waiting** (a restart would
   lose prints held in memory).
4. The new version must run **90 seconds** before it marks itself good. If it crashes or
   hangs before that, the bootloader goes back to the previous version by itself, and
   Settings → Updates says an update was undone.

Tested in the S3 emulator (`tests/emulator/update_test.py`): a file signed with another
key and an older version are refused; a good update installs, restarts and confirms; an
update that crashes at boot is undone and the previous version comes back.

## Security, in short

| Risk | Covered by |
|---|---|
| Someone on your Wi-Fi uploads firmware | Refused unless signed with your key |
| Your website or Cloudflare account is broken into | Same: files are trusted for their signature, not their address |
| An old signed version with a known bug is replayed | Refused: must be newer than what is running |
| A bad update bricks the unit | Spare slot + 90-second confirmation + automatic rollback; USB always works |
| Online visitors | Updates and all of `/api/system` are home-network only; the relay refuses them too |
| Your private key is stolen | Someone could sign firmware for your units. Keep it off shared machines; if it leaks, make a new key and reflash each unit by USB |
| Your private key is lost | Updates over Wi-Fi stop; USB still works. Keep the backup |
| Someone with the board and a USB cable | Can flash anything, as today. Hardware secure boot would stop that but is permanent and can brick the board: not used |

## For the website chat

- Folder: `/lab/smart-thermal/updates/pro/` on `justifiedsystems.com.au`.
- Files: `latest.json` and `smartthermal-pro-<version>.stu`, exactly as made by
  `sign_update.js`.
- Headers: `latest.json` as `application/json` with `Cache-Control: no-cache` (so a new
  release is seen the same day); `.stu` as `application/octet-stream`.
- TLS 1.2 must stay enabled (the ESP32 speaks TLS 1.2). No redirects to other hosts.
- `latest.json` example:

  ```json
  { "product": "smartthermal-pro", "version": "0.27.1",
    "file": "smartthermal-pro-0.27.1.stu", "size": 1670883,
    "sha256": "…", "date": "2026-11-20" }
  ```

  The printer reads `product`, `version` and `file` (a bare file name next to
  `latest.json`). Nothing in it needs to be secret or trusted.
