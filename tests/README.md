# Tests

Nothing here is uploaded to the ESP32. Everything runs on a PC.

| What | How | Needs |
|---|---|---|
| Page tests (the printer's web page against a pretend printer) | `npm install`, then in one terminal `npm run mock`, in another `npm run page` | Node 18+, Chrome or Edge (or set `CHROME`) |
| Preview, demo, levels and feature folders | `npm run pages` (builds `dist/` first; `features_test.js` checks `src/features/` vs `feature-ignore/`) | as above |
| SmartThermal Pro page (Waiting list, pieced pictures, What's new) | `npm i playwright`, then `npm run pro` | Node 18+, Playwright's Chromium |
| Pro Waiting list and signed updates in the S3 emulator (install, refuse, rollback) | `bash emulator/run.sh <qemu-system-xtensa> <build.sh>` (`emulator/README.md`) | Espressif QEMU, arduino-cli, Node, Python 3 |
| Pro signed updates: signature checks on a PC | `bash host/update_test.sh` | Node 18+, g++, libmbedtls-dev (2.28+, PSA) |
| Online identity on PSA: old keys still work | `sh host/onlinekey_test.sh` | g++, libmbedtls-dev 2.28 |
| Templates: the designer's storage code on a PC | `sh host/templates_test.sh <ArduinoJson src folder>` | g++ (Linux, macOS or WSL), ArduinoJson 7 |
| Scheduler and storage | `sh host/build.sh` | g++ (Linux, macOS or WSL), ArduinoJson 7 (`ARDUINOJSON`) |
| Schedule maths only | `g++ -std=c++17 sched_test.cpp -o sched_test && ./sched_test` | g++ |
| Relay session (firmware side) | `sh relayhost/build.sh`, then `sh start_stack.sh` and `node remote_test.js` | g++, ArduinoJson 7, Mbed TLS with PSA (system libmbedtls-dev 2.28 works, or an Mbed TLS 4 tree in `MBEDTLS`) |
| Against the real relay code | see `liverelay/README.md` | as above + wrangler |

`mock.js` serves the real page (assembled from `SmartThermal/src/web/page/` and the built-in features) and answers
the API with `SmartThermal/tools/fakeunit.js`, the same pretend printer that is built into
`preview.html` and `demo.html`, so the tests and the demo cannot drift apart.

`photo.jpg` is a generated test picture. Screenshots, logs and test keys are written to
`tests/out/` and next to the harnesses; all are ignored by git.
