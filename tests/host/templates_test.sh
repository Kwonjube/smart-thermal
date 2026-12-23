#!/bin/sh
# Builds the designer feature's real Designer.cpp on a PC against a stand-in
# web server and file system, and runs it. Usage: templates_test.sh <ArduinoJson src folder>
set -e
cd "$(dirname "$0")"; AJ=${1:-$HOME/ac4/user/libraries/ArduinoJson/src}; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
S=../../SmartThermal/src; mkdir -p $T/src/features/designer $T/src/core $T/src/web $T/inc
cp $S/features/designer/*.cpp $S/features/designer/*.h $T/src/features/designer/; cp $S/core/Feature.h $S/core/Feature.cpp $T/src/core/
cp Arduino.h LittleFS.h $T/inc/
cat > $T/inc/WebServer.h <<'X'
#pragma once
#include <Arduino.h>
#include <functional>
#include <map>
#define PROGMEM
typedef const char* PGM_P;
enum { HTTP_GET, HTTP_POST }; enum { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
struct HTTPUpload { int status; size_t currentSize; uint8_t buf[1436]; };
struct WebServer { typedef std::function<void()> F; std::map<std::string, std::pair<F, F>> r; std::map<std::string, std::string> a; HTTPUpload u; int code; std::string out; size_t len = 0;
  void on(const char* p, int m, F f, F up = nullptr) { r[std::string(m == HTTP_GET ? "GET " : "POST ") + p] = {f, up}; }
  String arg(const char* n) { return String(a[n]); } HTTPUpload& upload() { return u; } void sendHeader(const char*, const char*) {}
  void setContentLength(size_t n) { len = n; } void send(int c, const char*, const char* b) { code = c; out = b; } void sendContent(const char* b, size_t n) { out.append(b, n); }
  void send_P(int c, const char*, PGM_P d, size_t n) { code = c; out.assign(d, n); } };
X
cat > $T/src/web/WebApi.h <<'X'
#pragma once
#include <WebServer.h>
class WebApi { public: WebServer w; bool away = false; bool viaRelay() { return away; } bool localOnly() { if (away) sendError(403, "home only"); return !away; } WebServer& server() { return w; } void sendJson(int c, const String& b) { w.code = c; w.out = b.s; } void sendError(int c, const char* m) { w.code = c; w.out = m; } };
X
printf '#pragma once\nstruct L { void printf(const char*, ...) {} }; static L Log;\n' > $T/src/core/Log.h
g++ -std=c++17 -DPROGMEM= -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -I$T/inc -I"$AJ" -I$T/src templates_test.cpp $T/src/features/designer/Designer.cpp $T/src/core/Feature.cpp -o $T/t 2>$T/err || { head -40 $T/err; exit 1; }
$T/t
