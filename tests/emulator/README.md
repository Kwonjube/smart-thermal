# SmartThermal Pro in the ESP32-S3 emulator

Two tests of the real Pro firmware (FreeRTOS tasks and all) with no printer and no Wi-Fi,
driven over the serial port by the test feature `feature-ignore/emulator-bench/`.

```
bash tests/emulator/run.sh /path/to/qemu-system-xtensa /path/to/build.sh [out dir]
```

`build.sh <sketch dir> <build dir> <fqbn>` compiles a sketch (for example
`arduino-cli compile --fqbn "$3" --build-path "$2" "$1"`). `run.sh`:

1. makes `SmartThermalPro/` and three scratch copies of it with the emulator bench moved
   into `src/features/`, `#define ST_EMULATOR` (quad PSRAM, no Wi-Fi, setup or BOOT
   button) and a **throwaway** update key (never the owner's): **A** at the source's
   version, **B** newer, **C** newer still with `ST_CRASH_AT_BOOT`. FQBN
   `esp32s3:PSRAM=enabled,FlashMode=dio,FlashSize=8M,PartitionScheme=default_8MB` (the
   emulator has no octal PSRAM and no QIO flash);
2. signs B and C, A again as an older version, and B with another key;
3. **Waiting list** (`queue_test.sh`, about 1 minute): three test prints queued; hold the
   first waiting (a stranger's release refused: "not your print"); the last moved to the
   front; the print in hand cancelled ("cancelled while waiting for the printer"); the print
   in hand held ("held - back in the waiting list"); a held one released; the first waiting
   cancelled. Log: `out/q3.log`;
4. **Signed updates** (`update_test.py`, about 12 minutes: the emulated serial port moves
   about 11 KB/s): other key and older version refused; B installed, restarted into,
   confirmed after 90 s; C installed, fails to start, the bootloader goes back to B, which
   says the update was undone. Log: `out/update_test.log`. (An image written to app0 can
   hang at start in the emulator, which has no boot watchdog; the test then resets it, as the
   watchdog would on a real unit.)

**Board package 4.x builds do not run in this emulator** (esp-develop-9.2.2-20260417): any
4.0.0 app stops after the bootloader's `entry` line, even a two-line sketch. Use a 3.3.x
`build.sh` for these tests; the source builds on both.

Serial keys (bench): `}` three test prints, `{` list, `(` hold first, `)` cancel in hand,
`|` hold in hand, `<` last to front, `>` release first held, `_` cancel first, `~` an update
(4-byte little-endian length, then the `.stu` file).

Never flash an `ST_EMULATOR` build to a real unit: it starts no Wi-Fi.
