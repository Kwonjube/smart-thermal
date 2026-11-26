#!/bin/sh
# The online identity on PSA Crypto (v0.27.0-s4): old keys still work.
# Needs g++ and libmbedtls-dev 2.28 (legacy and PSA APIs side by side).
set -e
cd "$(dirname "$0")"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
g++ -std=c++17 -O1 -o $T/ok onlinekey_test.cpp ../../SmartThermal/src/online/OnlineKey.cpp \
  ../../SmartThermal/src/core/Crypto.cpp -lmbedcrypto
$T/ok
