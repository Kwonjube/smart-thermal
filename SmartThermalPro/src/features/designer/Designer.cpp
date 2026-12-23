// Designer.cpp - templates and the template designer, an optional feature:
// move this folder to feature-ignore/ and the unit no longer has it.
//
//   Page:  DesignerPage.h  the "Template" entry in the Style menu: choose,
//                          fill in, print. Small; it is part of the main page.
//          web/            the drawing engine, starter templates and designer,
//                          packed into DesignerFiles.h by web/build.js and
//                          fetched only when a template is first used.
//   Needs: no libraries beyond the firmware's own (ArduinoJson).
//
// Drawing happens in the browser, as for every other style; the unit only
// keeps the designs. One file per template in /t on LittleFS: a first line
// {"name","rev","t"} written here, then the design exactly as the page sent
// it (streamed to flash, never held in memory). Clear storage removes them.
//
//   GET  /api/templates                {list:[{id,name,rev,t,s}],hidden:[..],starters:{key:s},max,maxBytes,ver}
//   GET  /api/templates/one?id=        the design
//   POST /api/templates?name=&bytes=[&id=&rev=]   add, or replace (multipart)
//   POST /api/templates/delete?id=
//   POST /api/templates/starter?key=&show=0|1     hide or show a starter; key=* shows all
//   GET  /api/templates/file?n=        the designer's script and fonts
//   POST /api/templates/share?id=|key=&s=0|1|2    who sees it; home network only
//   POST /api/templates/share?gap=dots            this printer's gap, for "No gaps"
//   GET  /api/templates/public[?id=]   the Public ones only (asked by the website,
//                                      relay 0.28, for other printers)
//
// Sharing (s): 0 Private = only on the home network; 1 Visible (the default) =
// everyone who opens this printer; 2 Public = other printers too. It is kept
// apart from the designs, in /t/share.txt, and enforced here: to a request
// through the website a private template does not exist.
//
// Online visitors may use and change templates too (owner's choice, 8 Nov).
// The page treats every design as untrusted when it reads one (engine.js,
// clean()).

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>
#include "../../core/Feature.h"
#include "../../core/Log.h"
#include "../../web/WebApi.h"
#include "DesignerPage.h"
#include "DesignerFiles.h"

namespace {

const uint8_t  MAX_TEMPLATES = 20;
const uint32_t MAX_BYTES     = 96 * 1024;    // one template, its pictures included
const uint32_t RESERVE       = 64 * 1024;    // always left free, as ItemStore does
const char* const DIR_PATH   = "/t";
const char* const HIDDEN     = "/t/hidden.txt";
const char* const SHARE      = "/t/share.txt";
const char* const GAP        = "/t/gap.txt";     // blank paper above a print, in dots
const char* const TMP        = "/t/new.tmp";
const char* const TMP2       = "/t/set.tmp";

String pathOf(uint32_t id) { return String(DIR_PATH) + "/" + String(id) + ".json"; }

uint32_t idArg(WebServer& web) { return strtoul(web.arg("id").c_str(), nullptr, 10); }

// The first line of a template's file. False if it is missing or damaged.
bool readHead(File& f, JsonDocument& doc) {
  const String line = f.readStringUntil('\n');
  return line.length() && line.length() < 300 && !deserializeJson(doc, line);
}

uint8_t listIds(uint32_t* out, uint8_t max) {
  uint8_t n = 0;
  File dir = LittleFS.open(DIR_PATH);
  if (!dir || !dir.isDirectory()) return 0;
  for (File f = dir.openNextFile(); f && n < max; f = dir.openNextFile()) {
    const String name = f.name();
    const char* s = name.c_str();
    if (const char* slash = strrchr(s, '/')) s = slash + 1;
    char* end;
    const uint32_t id = strtoul(s, &end, 10);
    if (id && !strcmp(end, ".json")) out[n++] = id;
  }
  return n;
}

String readAll(const char* path) {
  File f = LittleFS.open(path, "r");
  String s;
  if (f) { s = f.readString(); f.close(); }
  return s;
}
String readHidden() { return readAll(HIDDEN); }          // ",coupon-movie,coupon-iou,"

// Whole or not at all: a power cut must not turn Private into Visible.
bool writeAll(const char* path, const String& s) {
  File f = LittleFS.open(TMP2, "w");
  if (!f || f.print(s) != s.length()) { if (f) f.close(); LittleFS.remove(TMP2); return false; }
  f.close();
  return LittleFS.rename(TMP2, path);                    // replaces the old one
}

// ",12=0,15=2,coupon-kinky=0,": only what differs from Visible is listed.
uint8_t shareOf(const String& all, const String& key) {
  const String k = "," + key + "=";
  const int p = all.indexOf(k.c_str());
  if (p < 0) return 1;
  const char c = all[p + k.length()];
  return c == '0' ? 0 : c == '2' ? 2 : 1;
}
bool setShare(const String& key, uint8_t s) {
  String all = readAll(SHARE);
  if (!all.length()) all = ",";
  const uint8_t was = shareOf(all, key);
  if (was == s) return true;
  all.replace("," + key + "=" + String((int)was) + ",", ",");
  if (s != 1) all += key + "=" + String((int)s) + ",";
  return writeAll(SHARE, all);
}

// Head to cutter, which differs between printer models: 19 mm unless set.
uint16_t gapDots() {
  const long g = readAll(GAP).toInt();
  return g >= 64 && g <= 320 ? g : 152;
}

bool goodKey(const String& key) {
  if (!key.length() || key.length() > 24 || !(key[0] >= 'a' && key[0] <= 'z')) return false;
  for (size_t i = 0; i < key.length(); i++) { const char c = key[i]; if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false; }
  return true;
}

class Designer : public Feature {
public:
  Designer() : Feature("designer") {}

  const char* page() const override { return DESIGNER_PAGE; }

  void routes(WebApi& api) override {
    LittleFS.mkdir(DIR_PATH);
    WebServer& web = api.server();
    web.on("/api/templates",         HTTP_GET,  [this, &api] { list(api); });
    web.on("/api/templates",         HTTP_POST, [this, &api] { saved(api); }, [this, &api] { upload(api); });
    web.on("/api/templates/one",     HTTP_GET,  [this, &api] { one(api); });
    web.on("/api/templates/delete",  HTTP_POST, [this, &api] { remove(api); });
    web.on("/api/templates/starter", HTTP_POST, [this, &api] { starter(api); });
    web.on("/api/templates/file",    HTTP_GET,  [this, &api] { file(api); });
    web.on("/api/templates/share",   HTTP_POST, [this, &api] { if (api.localOnly()) share(api); });
    web.on("/api/templates/public",  HTTP_GET,  [this, &api] { pub(api); });
  }

private:
  // The upload in hand. loop() runs every handler, so one is enough.
  File     _f;
  char     _err[64] = {0};
  int      _code = 400;
  uint32_t _want = 0, _got = 0, _id = 0, _rev = 0;

  void fail(int code, const char* why) { if (!_err[0]) { _code = code; strlcpy(_err, why, sizeof(_err)); } }

  // Through the website, a private template is as good as deleted.
  bool mayTouch(WebApi& api, uint32_t id) { return !api.viaRelay() || shareOf(readAll(SHARE), String(id)) != 0; }

  void list(WebApi& api) {
    const bool away = api.viaRelay();
    const String shares = readAll(SHARE);
    uint32_t ids[MAX_TEMPLATES];
    const uint8_t n = listIds(ids, MAX_TEMPLATES);
    JsonDocument doc;
    JsonArray a = doc["list"].to<JsonArray>();
    for (uint8_t i = 0; i < n; i++) {
      const uint8_t s = shareOf(shares, String(ids[i]));
      if (away && !s) continue;
      File f = LittleFS.open(pathOf(ids[i]), "r");
      JsonDocument head;
      if (!f || !readHead(f, head)) continue;
      JsonObject o = a.add<JsonObject>();
      o["id"]   = ids[i];
      o["name"] = head["name"];
      o["rev"]  = head["rev"];
      o["t"]    = head["t"];
      if (!away) o["s"] = s;
    }
    doc["gap"] = gapDots();
    JsonArray h = doc["hidden"].to<JsonArray>();
    const String hid = readHidden();
    for (int p = 1; p > 0 && p < (int)hid.length();) {
      const int e = hid.indexOf(',', p);
      if (e < 0) break;
      if (e > p) h.add(hid.substring(p, e));
      p = e + 1;
    }
    // Private starters: a list for Settings at home; away, simply gone.
    JsonObject st;
    if (!away) st = doc["starters"].to<JsonObject>();
    for (int p = 1; p > 0 && p < (int)shares.length();) {
      const int e = shares.indexOf(',', p);
      if (e < 0) break;
      const String key = shares.substring(p, e - 2);
      if (goodKey(key)) { if (away) h.add(key); else st[key] = shares[e - 1] - '0'; }
      p = e + 1;
    }
    doc["max"]      = MAX_TEMPLATES;
    doc["maxBytes"] = MAX_BYTES;
    doc["ver"]      = DESIGNER_VER;
    String out;
    serializeJson(doc, out);
    api.server().sendHeader("Cache-Control", "no-store");
    api.sendJson(200, out);
  }

  void one(WebApi& api) { send(api, idArg(api.server()), mayTouch(api, idArg(api.server()))); }

  // What other printers may have: the list, or one design. The website asks.
  void pub(WebApi& api) {
    const String shares = readAll(SHARE);
    const uint32_t id = idArg(api.server());
    if (id) { send(api, id, shareOf(shares, String(id)) == 2); return; }
    uint32_t ids[MAX_TEMPLATES];
    const uint8_t n = listIds(ids, MAX_TEMPLATES);
    JsonDocument doc;
    JsonArray a = doc["list"].to<JsonArray>();
    for (uint8_t i = 0; i < n; i++) {
      if (shareOf(shares, String(ids[i])) != 2) continue;
      File f = LittleFS.open(pathOf(ids[i]), "r");
      JsonDocument head;
      if (!f || !readHead(f, head)) continue;
      JsonObject o = a.add<JsonObject>();
      o["id"]   = ids[i];
      o["name"] = head["name"];
      o["rev"]  = head["rev"];
    }
    String out;
    serializeJson(doc, out);
    api.server().sendHeader("Cache-Control", "no-store");
    api.sendJson(200, out);
  }

  void share(WebApi& api) {
    WebServer& web = api.server();
    const String v = web.arg("s"), key = web.arg("key");
    const uint32_t id = idArg(web);
    const String gap = web.arg("gap");
    if (gap.length()) {
      const long g = gap.toInt();
      if (g < 64 || g > 320) { api.sendError(400, "8 to 40 mm"); return; }
      if (!writeAll(GAP, String((int)g))) { api.sendError(507, "could not save"); return; }
      api.sendJson(200, "{\"ok\":true}");
      return;
    }
    if (v != "0" && v != "1" && v != "2") { api.sendError(400, "Private, Visible or Public"); return; }
    if (id) {
      File f = LittleFS.open(pathOf(id), "r");
      if (!f) { api.sendError(404, "that template was deleted"); return; }
      f.close();
    } else if (!goodKey(key) || v == "2") { api.sendError(400, "unknown template"); return; }
    if (!setShare(id ? String(id) : key, v[0] - '0')) { api.sendError(507, "could not save"); return; }
    Log.printf("[template] %s is now %s\n", id ? String(id).c_str() : key.c_str(), v == "0" ? "private" : v == "2" ? "public" : "visible");
    api.sendJson(200, "{\"ok\":true}");
  }

  void send(WebApi& api, uint32_t id, bool allowed) {
    WebServer& web = api.server();
    File f;
    if (allowed) f = LittleFS.open(pathOf(id), "r");
    JsonDocument head;
    if (!f || !readHead(f, head)) { api.sendError(404, "that template was deleted"); return; }
    web.sendHeader("Cache-Control", "no-store");
    web.setContentLength(f.size() - f.position());
    web.send(200, "application/json", "");
    static char buf[1024];
    size_t n;
    while ((n = f.read((uint8_t*)buf, sizeof(buf))) > 0) web.sendContent(buf, n);
    f.close();
  }

  // The design as it arrives, straight to flash. Everything that can refuse
  // it is checked first; the old version is replaced only by a whole new one.
  void upload(WebApi& api) {
    WebServer& web = api.server();
    HTTPUpload& up = web.upload();
    if (up.status == UPLOAD_FILE_START) {
      if (_f) _f.close();
      _err[0] = 0; _got = 0; _rev = 0;
      _want = strtoul(web.arg("bytes").c_str(), nullptr, 10);
      _id   = idArg(web);
      JsonDocument head;
      String name = web.arg("name").substring(0, 160);     // 40 characters at most in the page; UTF-8 here
      name.trim();
      if (!name.length()) return fail(400, "the template needs a name");
      if (!_want || _want > MAX_BYTES) return fail(413, "this template is too big to store - use fewer or smaller pictures");
      uint32_t ids[MAX_TEMPLATES], top = 0;
      const uint8_t n = listIds(ids, MAX_TEMPLATES);
      if (_id) {
        File old = LittleFS.open(pathOf(_id), "r");
        if (!mayTouch(api, _id) || !old || !readHead(old, head)) return fail(404, "that template was deleted");
        _rev = head["rev"] | 0UL;
        if (_rev != strtoul(web.arg("rev").c_str(), nullptr, 10)) return fail(409, "changed on another device");
      } else {
        if (n >= MAX_TEMPLATES) return fail(409, "20 templates is the most the printer keeps - delete one first");
        for (uint8_t i = 0; i < n; i++) if (ids[i] > top) top = ids[i];
        _id = top + 1;
        // A number may come round again after a delete: start as Visible.
        if (!setShare(String(_id), 1)) return fail(507, "could not save");
      }
      if (LittleFS.totalBytes() - LittleFS.usedBytes() < RESERVE + _want) return fail(507, "the printer's storage is full - delete something first");
      _f = LittleFS.open(TMP, "w");
      if (!_f) return fail(500, "could not open file");
      const time_t now = time(nullptr);
      head.clear();
      head["name"] = name;
      head["rev"]  = _rev + 1;
      head["t"]    = (uint32_t)(now > 1600000000 ? now : 0);
      String line;
      serializeJson(head, line);
      if (line.length() >= 300) return fail(400, "that name is too long");
      line += '\n';
      if (_f.print(line) != line.length()) fail(507, "write failed (storage full?)");
    } else if (up.status == UPLOAD_FILE_WRITE) {
      if (_err[0] || !_f) return;
      if (_got + up.currentSize > _want) return fail(400, "more data than declared");
      if (_f.write(up.buf, up.currentSize) != up.currentSize) return fail(507, "write failed (storage full?)");
      _got += up.currentSize;
    } else {
      if (_f) _f.close();
      if (up.status == UPLOAD_FILE_ABORTED) fail(400, "upload interrupted");
    }
  }

  void saved(WebApi& api) {
    if (_f) _f.close();
    if (!_err[0] && (!_want || _got != _want)) fail(400, "the template arrived incomplete - try again");
    if (!_err[0]) {
      const String p = pathOf(_id);
      LittleFS.remove(p);
      if (!LittleFS.rename(TMP, p)) fail(500, "could not save");
    }
    const uint32_t id = _id, rev = _rev + 1, len = _got;
    _want = _got = 0;
    if (_err[0]) { LittleFS.remove(TMP); api.sendError(_code, _err); _err[0] = 0; return; }
    Log.printf("[template] %lu saved (%lu bytes)\n", (unsigned long)id, (unsigned long)len);
    char r[48];
    snprintf(r, sizeof(r), "{\"id\":%lu,\"rev\":%lu}", (unsigned long)id, (unsigned long)rev);
    api.sendJson(200, r);
  }

  void remove(WebApi& api) {
    const uint32_t id = idArg(api.server());
    if (!id || !mayTouch(api, id) || !LittleFS.remove(pathOf(id))) { api.sendError(404, "that template was deleted"); return; }
    setShare(String(id), 1);
    Log.printf("[template] %lu deleted\n", (unsigned long)id);
    api.sendJson(200, "{\"ok\":true}");
  }

  // Starters live in the page, not in storage, so deleting one only notes
  // its name, and it can always come back.
  void starter(WebApi& api) {
    WebServer& web = api.server();
    const String key = web.arg("key");
    if (key == "*") { LittleFS.remove(HIDDEN); api.sendJson(200, "{\"ok\":true}"); return; }
    if (!goodKey(key)) { api.sendError(400, "unknown starter"); return; }
    String h = readHidden();
    if (!h.length()) h = ",";
    h.replace("," + key + ",", ",");
    if (web.arg("show") != "1") h += key + ",";
    if (h.length() > 600) { api.sendError(400, "too many"); return; }
    if (!writeAll(HIDDEN, h)) { api.sendError(507, "could not save"); return; }
    api.sendJson(200, "{\"ok\":true}");
  }

  void file(WebApi& api) {
    WebServer& web = api.server();
    const String n = web.arg("n");
    for (const DesignerFile& d : DESIGNER_FILES) {
      if (n != d.name) continue;
      // The address carries the version, so a browser may keep it for good.
      web.sendHeader("Cache-Control", "public, max-age=31536000, immutable");
      web.send_P(200, n.endsWith(".woff2") ? "font/woff2" : "application/octet-stream", (PGM_P)d.data, d.len);
      return;
    }
    api.sendError(404, "no such file");
  }
};

Designer designer;            // registers the feature

}  // namespace
