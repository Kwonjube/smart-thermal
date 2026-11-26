#!/bin/bash
# update_test.sh - signed update checks (SmartThermal Pro, v0.27.0-s3).
# Makes a THROWAWAY key in a temp folder (never the owner's), signs a fake
# firmware with tools/sign_update.js, spoils copies in each way that matters,
# and runs the firmware's own checker (UpdateCheck.cpp) on them.
# Needs Node 18+, g++ and libmbedtls-dev (2.28 or later: PSA Crypto).
set -e
cd "$(dirname "$0")"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
S=../../SmartThermal/tools/sign_update.js
export STU_KEY_H=$T/UpdateKey.h
node $S keygen --key $T/key.pem > /dev/null
head -c 300000 /dev/urandom > $T/fw.bin && printf '\xe9' | dd of=$T/fw.bin conv=notrunc 2>/dev/null
node $S sign $T/fw.bin --key $T/key.pem --version 0.27.1 --out $T/good > /dev/null
node $S sign $T/fw.bin --key $T/key.pem --version 0.27.0-s2 --out $T/old > /dev/null
G=$T/good/smartthermal-pro-0.27.1.stu
cp $G $T/body.stu;    printf '\x00' | dd of=$T/body.stu bs=1 seek=5000 conv=notrunc 2>/dev/null
cp $G $T/version.stu; printf '9'    | dd of=$T/version.stu bs=1 seek=12 conv=notrunc 2>/dev/null
cp $G $T/target.stu;  printf 'esp32\0\0' | dd of=$T/target.stu bs=1 seek=24 conv=notrunc 2>/dev/null
cp $G $T/sig.stu;     printf '\x01' | dd of=$T/sig.stu bs=1 seek=100 conv=notrunc 2>/dev/null
head -c 132 $G > $T/short.stu; head -c 20000 $T/fw.bin >> $T/short.stu
# Signed with a different key
STU_KEY_H=$T/Other.h node $S keygen --key $T/other.pem > /dev/null
STU_KEY_H=$T/Other.h node $S sign $T/fw.bin --key $T/other.pem --version 0.27.1 --out $T/otherkey > /dev/null
printf 'hello' > $T/notstu.stu
node $S verify $G > /dev/null && echo "PASS sign_update.js verify accepts the good file"
g++ -std=c++17 -O1 -o $T/ut update_test.cpp ../../SmartThermal/src/update/UpdateCheck.cpp ../../SmartThermal/src/core/Crypto.cpp -lmbedcrypto
$T/ut $STU_KEY_H 0.27.0-s3 \
  $G ok \
  $T/body.stu hash \
  $T/version.stu "not signed" \
  $T/target.stu "not signed" \
  $T/sig.stu "not signed" \
  $T/short.stu length \
  $T/otherkey/smartthermal-pro-0.27.1.stu "not signed" \
  $T/old/smartthermal-pro-0.27.0-s2.stu "not newer" \
  $T/notstu.stu "too short"
# Placeholder key (a build without the owner's key) refuses everything
$T/ut ../../SmartThermal/src/update/UpdateKey.h 0.27.0-s3 $G "no update key"
