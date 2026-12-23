#!/bin/sh
# "No gaps" (0.27.0-s10): the firmware's own renderRaster(), Printer and
# EscPos on a PC, against a pretend printer that reads the byte stream.
set -e
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; S=../../SmartThermal/src
mkdir -p $T/printer $T/core $T/queue; cp $S/printer/*.h $S/printer/Printer.cpp $S/printer/EscPos.cpp $S/printer/Raster.cpp $S/printer/Transport.cpp $T/printer/; cp Arduino.h $T/; cp $S/queue/PrintJob.h $T/queue/
printf '#pragma once\nstruct L { void printf(const char*, ...) {} void println(const char*) {} void print(const char*) {} }; static L Log;\n' > $T/core/Log.h
printf '#pragma once\n#include <Arduino.h>\nstruct IPAddress { uint8_t b[4]; IPAddress(int a=0,int c=0,int d=0,int e=0){b[0]=a;b[1]=c;b[2]=d;b[3]=e;} uint8_t operator[](int i) const { return b[i]; } };\n' > $T/IPAddress.h
echo "#include <stdint.h>
void delay(uint32_t);" > $T/delay.h
awk '/^bool PrintQueue::renderRaster/{p=1} p{print} p&&/^}/{exit}' $S/queue/PrintQueue.cpp > $T/render.inc
g++ -std=gnu++17 -fpermissive -w -include $T/delay.h -I$T -I$T/queue trim_test.cpp $T/printer/*.cpp -o $T/t
$T/t
