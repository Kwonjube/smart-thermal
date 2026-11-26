#!/bin/bash
# run.sh - both emulator tests (Waiting list, signed updates) from scratch.
#
#   tests/emulator/run.sh <qemu-system-xtensa> <build.sh> [out dir]
#
# <build.sh> compiles a sketch: build.sh <sketch dir> <build dir> <fqbn>
# (arduino-cli compile --fqbn "$3" --build-path "$2" "$1" will do).
#
# Builds scratch copies of the Pro sketch with the emulator test feature
# (feature-ignore/emulator-bench) moved in and a THROWAWAY update key (never
# the owner's): A as the source says, B a newer version, C newer still and
# crashing at boot. Then runs queue_test.sh on A, and update_test.py: other
# key and older version refused, B installed and confirmed, C rolled back.
# About 25 minutes, most of it the emulated serial port (~11 KB/s).
set -e
QEMU=${1:?usage: run.sh <qemu-system-xtensa> <build.sh> [out dir]}
BUILD=${2:?usage: run.sh <qemu-system-xtensa> <build.sh> [out dir]}
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
OUT=$(mkdir -p "${3:-$HERE/out}" && cd "${3:-$HERE/out}" && pwd)
SIGN="$REPO/SmartThermal/tools/sign_update.js"
FQBN="espressif:esp32:esp32s3:PSRAM=enabled,FlashMode=dio,FlashSize=8M,PartitionScheme=default_8MB"
VA=$(sed -n 's/^#define FIRMWARE_VERSION "\(.*\)"/\1/p' "$REPO/SmartThermal/src/core/Config.h")
VB=0.27.0-s90; VC=0.27.0-s91; VOLD=0.27.0-s1

node "$REPO/SmartThermal/tools/make_pro.js" > /dev/null
rm -rf "$OUT/keys"; mkdir -p "$OUT/keys"
STU_KEY_H="$OUT/keys/UpdateKey.h" node "$SIGN" keygen --key "$OUT/keys/key.pem" > /dev/null
STU_KEY_H="$OUT/keys/Other.h" node "$SIGN" keygen --key "$OUT/keys/other.pem" > /dev/null

# sketch <name> <version> [extra #define]: an emulator copy of SmartThermalPro
sketch() {
  local d="$OUT/$1/SmartThermalPro"
  rm -rf "$OUT/$1"; mkdir -p "$OUT/$1"; cp -r "$REPO/SmartThermalPro" "$d"
  mv "$d/feature-ignore/emulator-bench" "$d/src/features/"
  cp "$OUT/keys/UpdateKey.h" "$d/src/update/UpdateKey.h"
  # ST_EMULATOR: quad PSRAM, no Wi-Fi, serial test keys. Never on a real unit.
  sed -i "s/^#ifndef FIRMWARE_VERSION .*/#define ST_EMULATOR\n${3:+$3\n}#ifndef FIRMWARE_VERSION/; s/^#define FIRMWARE_VERSION \".*\"/#define FIRMWARE_VERSION \"$2\"/" "$d/src/core/Config.h"
  grep -q "^#define ST_EMULATOR" "$d/src/core/Config.h"
  "$BUILD" "$d" "$OUT/$1/build" "$FQBN" > "$OUT/$1/build.log" 2>&1 || { tail -30 "$OUT/$1/build.log"; exit 1; }
  ls "$OUT/$1/build/SmartThermalPro.ino.bin" > /dev/null
}
echo "building A ($VA), B ($VB), C ($VC, crashes at boot)"
sketch A "$VA"; sketch B "$VB"; sketch C "$VC" "#define ST_CRASH_AT_BOOT"

U="$OUT/stu"; rm -rf "$U"; mkdir -p "$U"
k() { STU_KEY_H="$OUT/keys/$1" node "$SIGN" sign "$2" --key "$OUT/keys/$3" --version "$4" --out "$U/$5" > /dev/null; ls "$U/$5"/*.stu; }
GOOD=$(k UpdateKey.h "$OUT/B/build/SmartThermalPro.ino.bin" key.pem "$VB" good)
CRASH=$(k UpdateKey.h "$OUT/C/build/SmartThermalPro.ino.bin" key.pem "$VC" crash)
OLD=$(k UpdateKey.h "$OUT/A/build/SmartThermalPro.ino.bin" key.pem "$VOLD" old)
OTHER=$(k Other.h "$OUT/B/build/SmartThermalPro.ino.bin" other.pem "$VB" other)

echo "== Waiting list"
S="$OUT" sh "$HERE/queue_test.sh" "$OUT/A/build/SmartThermalPro.ino.merged.bin" "$QEMU"
Q="$OUT/q3.log"; qf=0
qc() { if grep -q "$1" "$Q"; then echo "PASS $2"; else echo "FAIL $2"; qf=1; fi; }
qc "queued test print 3" "three test prints queued"
qc "stranger release.*not your print" "a stranger's release refused"
qc "held - back in the waiting list" "the print in hand held back to the list"
qc "cancelled while waiting for the printer" "the print in hand cancelled"
[ $qf = 0 ] && echo "ALL PASS" || echo "Waiting list: FAILED (see $Q)"

echo "== Signed updates"
cp "$OUT/A/build/SmartThermalPro.ino.merged.bin" "$OUT/flash.bin"
VA="$VA" VB="$VB" python3 "$HERE/update_test.py" "$QEMU" "$OUT/flash.bin" "$OTHER" "$OLD" "$GOOD" "$CRASH"
[ $qf = 0 ]
