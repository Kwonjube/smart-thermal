# feature-ignore — features that are not built

The Arduino IDE builds the sketch folder and everything under `src/`, and nothing
else. A feature is a folder, so where it sits decides whether the unit has it:

| Folder in | Result |
|---|---|
| `src/features/<name>/` | built in: on the unit, listed in the status (`system.features`) |
| `feature-ignore/<name>/` | not built: not on the unit at all, no flash used |

**To turn a feature on:** move its folder from `feature-ignore/` to `src/features/`,
run `node SmartThermal/tools/make_pro.js` (for the Pro sketch), compile and flash.
**To turn one off:** move it back. Nothing else needs editing: a feature registers
itself (`src/core/Feature.h`) and no other file refers to it. Its saved set-up (NVS)
stays on the unit, so it comes back as it was.

To see a feature in the preview before moving it in:
`node SmartThermal/tools/build_pages.js --with kiosk`.

## What is here

| Folder | What | Needs |
|---|---|---|
| `kiosk/` | The party kiosk: `/kiosk`, a clean screen for guests to type a message, pick a style and decoration, add a photo and print; Settings → Kiosk to set it up. About 25 KB of flash. | Nothing beyond the firmware's own libraries. The camera needs a one-off browser setting on the kiosk computer. |
| `emulator-bench/` | Serial test keys for the Pro emulator tests (`tests/emulator/run.sh` moves it in on a scratch copy). Compiles to nothing on a real unit. | `-DST_EMULATOR` builds only. |
| `test-bench/` | Settings → Test bench: test patterns and measurements for the printer's and unit's limits. Built in from 0.27.0-s5 to s8; moved here in s9 when the limit tests were done. About 28 KB of flash: the original unit has little more than that spare, so take it out again afterwards. | Nothing beyond the firmware's own libraries. |

## Built in (src/features/)

| Folder | What |
|---|---|
| `designer/` | Templates, coupons and the designer (0.27.0-s7): Style → Template, `/api/templates`. About 115 KB of flash, mostly fonts and symbols. After changing anything in its `web/` folder, run `node SmartThermal/src/features/designer/web/build.js`. |
| `parking-fine/` | The Parking fine in the Text card's Style menu, and `/api/theme` for its saved wording. |

## Writing a feature

One folder, named for the feature (lowercase, hyphens). In it, a `.cpp` with:

```cpp
#include "../../core/Feature.h"
#include "../../web/WebApi.h"
class MyThing : public Feature {
public:
  MyThing() : Feature("my-thing") {}
  void routes(WebApi& api) override { /* api.server().on(...) */ }
  const char* page() const override { return MY_THING_PAGE; }   // PROGMEM, optional
};
MyThing myThing;   // registers it
```

Hooks: `begin()`, `loop()`, `serialKey()`, `routes()`, `page()` (a part of the main
page; a Settings section goes in `#featureSettings`), `menu()` (a serial menu line).
Settings and anything that changes the unit must use `api.localOnly()` (home network
only). Say in the `.cpp`'s top comment what the feature needs — especially any
library beyond ArduinoJson — so it is clear before moving it in.
