// Kiosk.cpp - the party kiosk, an optional feature: a clean screen for
// guests to type a message, pick a style and decoration, add a photo, and
// print. Off by default: it lives in feature-ignore/, which is not built.
// To turn it on, move this folder to src/features/kiosk/ and flash again.
//
//   Page:     KioskPage.h      the kiosk screen, at /kiosk
//             KioskSettings.h  Settings > Kiosk on the main page
//   API:      GET/POST /api/kiosk - the set-up (POST from home only), kept
//             on the unit so the kiosk computer picks up what a phone set.
//             NVS namespace "kiosk".
//   Needs:    no libraries beyond the firmware's own (ArduinoJson). The
//             camera needs a one-off browser setting on the kiosk computer.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "../../core/Feature.h"
#include "../../core/Log.h"
#include "../../web/WebApi.h"
#include "KioskPage.h"
#include "KioskSettings.h"

namespace {

// Stored as the JSON the page sends, in its own NVS namespace, so it
// survives reflashing and is untouched by Settings. Validated by parsing
// and re-serialising only the known fields.
const char* KIOSK_DEFAULT =
  "{\"title\":\"Leave a message!\","
  "\"subtitle\":\"Type your message, pick a style, then press Print.\\nPin your print on the board.\","
  "\"printTitle\":\"\",\"footer\":\"Available to hire\",\"date\":false,"
  "\"defTheme\":\"love\",\"defDeco\":\"hearts\"}";

class Kiosk : public Feature {
public:
  Kiosk() : Feature("kiosk") {}

  const char* page() const override { return KIOSK_SETTINGS; }

  void routes(WebApi& api) override {
    WebServer& web = api.server();
    web.on("/kiosk", HTTP_GET, [&api] {
      WebServer& web = api.server();
      web.sendHeader("Cache-Control", "no-store");
      web.send_P(200, "text/html", KIOSK_PAGE);
    });
    web.on("/api/kiosk", HTTP_GET, [&api] {
      WebServer& web = api.server();
      Preferences p;
      String json;
      if (p.begin("kiosk", true)) { json = p.getString("cfg", ""); p.end(); }
      if (!json.length()) json = KIOSK_DEFAULT;
      web.sendHeader("Cache-Control", "no-store");
      api.sendJson(200, json);
    });
    web.on("/api/kiosk", HTTP_POST, [&api] {
      WebServer& web = api.server();
      if (!api.localOnly()) return;
      JsonDocument in;
      if (deserializeJson(in, web.arg("plain"))) { api.sendError(400, "bad JSON"); return; }
      JsonDocument out;
      for (const char* k : { "title", "subtitle", "printTitle", "footer", "defTheme", "defDeco" })
        out[k] = String(in[k] | "").substring(0, 300);
      out["date"] = in["date"] | false;
      for (const char* k : { "themes", "decos" }) {
        JsonArray src = in[k].as<JsonArray>();
        if (src.isNull()) continue;
        JsonArray dst = out[k].to<JsonArray>();
        for (JsonVariant v : src)
          if (v.is<const char*>() && dst.size() < 20)
            dst.add(String(v.as<const char*>()).substring(0, 20));
      }
      String json;
      serializeJson(out, json);
      Preferences p;
      if (!p.begin("kiosk", false)) { api.sendError(500, "storage"); return; }
      p.putString("cfg", json);
      p.end();
      Log.println("[kiosk] set-up saved");
      api.sendJson(200, json);
    });
  }
};

Kiosk kiosk;      // registers the feature

}  // namespace
