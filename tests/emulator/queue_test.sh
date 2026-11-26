#!/bin/bash
S=${S:-$(cd "$(dirname "$0")" && pwd)/out}; mkdir -p $S; BIN=${1:?usage: queue_test.sh <merged.bin> [qemu-system-xtensa]}; QEMU=${2:-qemu-system-xtensa}
# Output: out/q3.log. Pass an absolute path to the merged .bin.
cd $S; rm -f qser.in qser.out; mkfifo qser.in qser.out
timeout 70 $QEMU -display none -machine esp32s3 -m 8M -drive file=$BIN,if=mtd,format=raw -serial pipe:$S/qser -monitor none 2>/dev/null &
QP=$!
cat qser.out | tr -d '\r' > q3.log &
exec 3>qser.in
send(){ sleep $1; printf '%s' "$2" >&3; }
send 10 '}'; send 3 '{'; send 2 '('; send 2 '{'; send 2 '<'; send 2 '{'; send 2 ')'; send 4 '{'; send 2 '|'; send 3 '{'; send 2 '>'; send 2 '{'; send 2 '_'; send 2 '{'; send 4 '{'; sleep 4
exec 3>&-
kill $QP 2>/dev/null; wait $QP 2>/dev/null
