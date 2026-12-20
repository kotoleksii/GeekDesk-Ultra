# Stage 8A.W3.2 — Target build gate (2026-12-04)

**SOURCE NOT APPROVED — target compilation BLOCKED_TOOLCHAIN.**

## Scope

W3.1 archive checksum manifest verified before changes. Main application W1 and diagnostic loader W3.1 runtime sources are unchanged. No device interaction. No firmware image generated. Optimization is deferred until actual compiler/size measurements exist.

- `tools/build_wifi_candidate.py`: pinned PlatformIO Core 6.1.18, clean private build directories under the user's home, local loader AP key generation, separate private compiler logs, explicit loader and application budget checks and SHA-256, loader ELF presence and size target, existing main build/LittleFS readback. The Core package cache is reused; the existing main build patches that cache as before. This is not byte-for-byte reproducibility proof. No serial, device, upload or flash write commands. The installation field remains BLOCKED even on a basic build pass.
- `tools/check_build.py`: added direct application binary length check in addition to existing linked section checks.
- Diagnostic loader budget 307200 bytes; application build profile limit 1044464 bytes. Neither establishes measured factory OTA space. E9 check is not full image-format validation. The main runtime still has GD_VERIFIED_HARDWARE=0; Loader remains diagnostic-only with write gate 0.
- Private AP key and its derived binary never placed in the source tree by the new wrapper; only share the JSON report, not private workspace, compiler logs, credentials or binaries. Both targets use separate clean source copies. Main uses existing pinned platform and build script.

## QA

12 wrapper tests (mock compiler orchestration and synthetic image boundaries, not real target build); 49 existing Python tests; 22 Loader native checks and 22 UBSan checks; 1 key generator test. Target command executed and returned exit 2 BLOCKED_TOOLCHAIN. PlatformIO 6.1.18 install attempt failed (no distribution available here); Xtensa absent. No target binary size or optimization result can be reported. Main native/UBSan results from W3.1 are historical; main runtime unchanged.

## macOS build-only

From the extracted project root, with existing PlatformIO 6.1.18 available:

```sh
python3 tools/build_wifi_candidate.py
```

Or pass an existing executable path with `--pio /absolute/path/to/pio`. If no environment exists, create one outside the source tree and install `platformio==6.1.18` with pip, then supply its `bin/pio` path. Optional `--loader-only` does not verify the application. Send only stdout JSON; private build directory path is printed to stderr for the operator. If blocked, inspect logs locally and share redacted error text only. A basic build pass is not installation approval. No need to connect GeekMagic.

## Next gate

Obtain actual local ESP8266 build and binary measurements; optimize only if required. Then signed-image admission, LittleFS migration and independent recovery design. No installation until physical compatibility and recovery gates are met.
