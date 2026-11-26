// Feature.cpp - see Feature.h.
#include "Feature.h"

// Zero-initialised before any constructor runs, so features registering
// from their own static objects (in any order) always find a valid list.
static Feature* g_first = nullptr;

Feature::Feature(const char* name) : _name(name), _next(nullptr) {
  // Kept in the order registered; the link order of the files decides it.
  Feature** p = &g_first;
  while (*p) p = &(*p)->_next;
  *p = this;
}

namespace Features {

Feature* first() { return g_first; }

void begin(const FeatureContext& ctx) {
  for (Feature* f = g_first; f; f = f->next()) f->begin(ctx);
}

void loop() {
  for (Feature* f = g_first; f; f = f->next()) f->loop();
}

bool serialKey(int c) {
  for (Feature* f = g_first; f; f = f->next()) if (f->serialKey(c)) return true;
  return false;
}

void routes(WebApi& api) {
  for (Feature* f = g_first; f; f = f->next()) f->routes(api);
}

}  // namespace Features
