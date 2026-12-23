# Stage 8C.34 — TLS deadline and LocalAdmin heap lifecycle

**Status: DEVICE RUN FAILED ACCEPTANCE / NOT PRODUCTION.** The public hardware gate remains `GD_VERIFIED_HARDWARE=0`. C34 was installed firmware-only with esptool digest verification; the existing LittleFS was left untouched. The five-minute runtime capture below shows that C34 did not fix the network and display cadence.

## C33 runtime evidence

After the separately authorized C33 firmware-only write and normal RESET, a passive 120-second capture observed:

- Alerts.in.ua returned `httpCode=-1`, `bytes=0`; `GET=10,411 ms`, total `10,591 ms`. The scheduler's alert transaction budget is 8 seconds.
- The next weather preflight reported `heap=25,608`, `maxBlock=11,960`; alerts and weather then failed closed at their minimum-memory checks. No accepted alert state or decoded forecast was logged in this capture.
- Maximum display gap reached `10,422 ms`. No Soft WDT reset was seen in this 120-second capture.
- A separate 300-second passive soak had 11 diagnostic lines, three Alerts preflight denials, heap near 25.6 KB and max block near 12.3 KB. It showed no Soft WDT reset. No UART commands or Flash operations occurred during either capture.

This proves that C33 was not meeting its network or display cadence during observation. The free block being below the 16 KB network preflight threshold is a direct blocker. LocalAdmin's certificate and private key were retained after server startup; releasing those idle allocations is a likely way to recover contiguous heap, but the capture alone does not prove they are the only cause.

## C34 changes

- LocalAdmin still parses and validates its TLS certificate and key during startup. It now clears the server's credential pointers and frees the parsed objects after opening the server.
- When a LAN client is pending, LocalAdmin loads the credentials for that TLS transaction and an RAII lease frees them on every return path, including handshake or request failure.
- The ESP8266 BearSSL patch makes `connected()` return false once an active HTTP transaction's absolute deadline has expired. This is intended to stop HTTPClient idle-read loops from extending a synchronous request past the scheduler budget.
- Alerts and weather memory preflights, TLS certificate verification, response framing, scheduler budgets, alert priority, and the public hardware gate are unchanged. No LittleFS files, credentials, or service tokens were added or rewritten.

The subsequent five-minute C34 device run did not accept Alerts.in.ua or Open-Meteo and did not keep display gaps bounded. It showed no Soft WDT during the observed window. Stage 8C.35 addresses the remaining deadline path and reduces idle LocalAdmin heap use; it still requires a fresh runtime acceptance.

## Verification

- `./run-native-tests.sh`: **594 checks passed**.
- `./run-ubsan-tests.sh`: **594 checks passed**.
- LocalAdmin lifecycle checks: **8/8 passed** in both runners.
- `python3 tests/test_host_runner_headers.py`: **3/3 passed**.
- `python3 tools/test_patch_esp8266_core.py`: **passed**; the project-local Core patch reapplies byte-identically.
- `./build-candidate.sh`: **passed** on ESP8266 Core 3.1.2 / PlatformIO ESP8266 4.2.1, ESP-12E / 4M1M.
- Public gate-zero firmware: **637,344 bytes**, SHA-256 `1c382be01fafb37e3527497076d8854705b22d79f1b5d38170e472d7ec9e6451`.
- Public app slot: **633,195 / 1,044,464 bytes**; IRAM **28,915 / 32,768 bytes**; static DRAM **45,536 bytes** plus `.noinit` **56 bytes**.
- Public LittleFS: **1,024,000 bytes**; all **11** allowlisted public files passed readback. Its root timestamp makes the complete image hash vary between builds.
- A separate gate-one C34 firmware was built outside the source tree for review: **637,344 bytes**, SHA-256 `022b685668d67da31c2fe5eecd833fb4a5c243148ca98e69937bc9a4b3981643`. It is not included in the public source package or GitHub. `platformio.ini` remains gate zero.
- Build warning: TFT_eSPI reports that `TOUCH_CS` is undefined (touch functions are unavailable). The separate physical TFT CS wiring is still unconfirmed.

## Production blockers

- C34 was installed to the running board at `0x000000` and passed readback verification. LittleFS was not written.
- A corrected 300-second passive capture (DTR/RTS low, no UART writes) observed LocalAdmin active, Alerts `httpCode=-1`, `GET=10,500 ms`, total `10,679 ms`, zero response bytes; weather preflight failed with a largest free block of `12,568` bytes. Maximum display gap was `10,536 ms`; no Soft WDT occurred. The sanitized capture had 31 lines; raw output and IP addresses were not retained in the source tree.
- C34 therefore remains a failed runtime candidate; Alerts and weather were not accepted, draw cadence exceeded target, and LocalAdmin write behavior was not re-tested.
- Valid-CSRF LocalAdmin save, browser certificate trust/rendering, full HomeView rotation, TFT CS mapping, independent recovery and a longer device soak remain open.
- The public candidate remains hardware-gated. C35 private gate-one firmware is outside the source tree and public package. No C35 Flash write was attempted because the target USB-UART port is absent from the host inventory; LittleFS remains untouched.

Compilation and host checks do not establish hardware acceptance or production readiness.
