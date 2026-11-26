// ParkingFine.cpp - the Parking fine (a joke infringement notice), an
// optional feature: delete or move this folder to feature-ignore/ and the
// unit no longer has it. Nothing else in the firmware refers to it.
//
//   Page:  ParkingFinePage.h (the Style menu entry, its form and drawing)
//   API:   GET/POST /api/theme?name=fine - the saved wording, so every phone
//          sees the same notice. NVS namespace "themes".
//   Needs: no libraries beyond the firmware's own (ArduinoJson).

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "../../core/Feature.h"
#include "../../core/Log.h"
#include "../../web/WebApi.h"
#include "ParkingFinePage.h"

namespace {

bool known(const String& n) { return n == "fine"; }

class ParkingFine : public Feature {
public:
  ParkingFine() : Feature("parking-fine") {}

  const char* page() const override { return PARKING_FINE_PAGE; }

  void routes(WebApi& api) override {
    WebServer& web = api.server();
    web.on("/api/theme", HTTP_GET, [&api] {
      WebServer& web = api.server();
      const String name = web.arg("name");
      if (!known(name)) { api.sendError(400, "unknown theme"); return; }
      Preferences p;
      String json;
      if (p.begin("themes", true)) { json = p.getString(name.c_str(), ""); p.end(); }
      if (!json.length()) json = "{}";                 // the page has the defaults
      web.sendHeader("Cache-Control", "no-store");
      api.sendJson(200, json);
    });
    web.on("/api/theme", HTTP_POST, [&api] {
      WebServer& web = api.server();
      const String name = web.arg("name");
      if (!known(name)) { api.sendError(400, "unknown theme"); return; }
      JsonDocument in;
      if (deserializeJson(in, web.arg("plain")) || !in.is<JsonObject>()) {
        api.sendError(400, "bad JSON"); return;
      }
      // Only short strings are kept: at most 40 fields of 400 characters.
      JsonDocument out;
      size_t n = 0;
      for (JsonPair kv : in.as<JsonObject>()) {
        if (!kv.value().is<const char*>() || ++n > 40) continue;
        out[String(kv.key().c_str()).substring(0, 16)] =
            String(kv.value().as<const char*>()).substring(0, 400);
      }
      String json;
      serializeJson(out, json);
      if (json.length() > 3800) { api.sendError(413, "too long"); return; }   // NVS string limit ~4000
      Preferences p;
      if (!p.begin("themes", false)) { api.sendError(500, "storage"); return; }
      p.putString(name.c_str(), json);
      p.end();
      Log.printf("[theme] %s saved (%u bytes)\n", name.c_str(), (unsigned)json.length());
      api.sendJson(200, json);
    });
  }
};

ParkingFine parkingFine;      // registers the feature

}  // namespace
