// Feature.h - optional parts of the firmware, switched on and off by
// moving their folder.
//
//   src/features/<name>/   built in: the feature is on
//   feature-ignore/<name>/ not built: the feature is not on the unit at all
//
// The Arduino IDE builds the sketch folder and everything under src/, and
// nothing else, so moving a folder is the whole switch: no setting, no
// #define. A feature never needs a line anywhere else; it registers itself:
//
//   class Kiosk : public Feature {
//   public:
//     Kiosk() : Feature("kiosk") {}
//     void routes(WebApi& api) override { ... }
//     const char* page() const override { return KIOSK_SETTINGS_BLOCK; }
//   };
//   static Kiosk kiosk;          // the object's constructor registers it
//
// Every feature built in is listed in the status (system.features), so the
// page can tell what this unit has. See feature-ignore/README.md.

#pragma once
#include <Arduino.h>

class WebApi;
class PrintQueue;
class SettingsStore;
class SlipDesk;

// What a feature may use, handed over once at start-up.
struct FeatureContext {
  PrintQueue&    queue;
  SettingsStore& settings;
  SlipDesk&      desk;
};

class Feature {
public:
  explicit Feature(const char* name);
  virtual ~Feature() {}

  const char* name() const { return _name; }
  Feature*    next() const { return _next; }

  // Once at start-up, after the print queue is running (not in setup mode).
  virtual void begin(const FeatureContext&) {}
  // Every pass of loop() (not in setup mode).
  virtual void loop() {}
  // A key typed on the USB serial monitor: true if this feature used it.
  virtual bool serialKey(int) { return false; }
  // Its web addresses, added when the web server starts.
  virtual void routes(WebApi&) {}
  // A part of the main page (PROGMEM HTML/script), sent after the built-in
  // parts. nullptr for none. A Settings section goes in #featureSettings.
  virtual const char* page() const { return nullptr; }
  // One line for the serial menu ('?'), or nullptr.
  virtual const char* menu() const { return nullptr; }

private:
  const char* _name;
  Feature*    _next;
};

namespace Features {
  Feature* first();
  void begin(const FeatureContext& ctx);
  void loop();
  bool serialKey(int c);
  void routes(WebApi& api);
}
