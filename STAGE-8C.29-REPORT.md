# Stage 8C.29 — LocalAdmin status request lifecycle

**Status: SOURCE CANDIDATE / TARGET BUILD PASS / NOT APPROVED FOR INSTALL.** `GD_VERIFIED_HARDWARE=0`; this stage has not been installed.

## Change

When the LocalAdmin tab goes into the background, it now cancels any pending `/api/status` request as well as its refresh timer. Returning to the foreground starts a fresh request. Starting a newer refresh cancels the older request, and the older response cannot overwrite newer UI state. The existing 8-second client deadline and one-minute visible-tab refresh remain. Browser polling of Alerts.in.ua and Open-Meteo was not added.

The source package and target-artifact tools now identify this release as Stage 8C.29; the previous build tool had emitted new artifacts under a Stage 8C.28 directory.

## Verification

- LocalAdmin status lifecycle harness: **6 scenarios passed** (replacement, abort propagation, a deliberately late old response, stale-response suppression, hidden-page cancellation, control recovery).
- Full native and UBSan suites: **PASS**.
- `./build-candidate.sh`: **PASS**; Core patch idempotence and LittleFS payload readback **11/11**.
- Firmware: **635,696 bytes**, SHA-256 `d52aed1fe05a6bb0b06e1be4aadaf3f2ca6c78560394f784a297adb8ec60dd56` (unchanged from C28).
- OTA application slot: **631,547 / 1,044,464 bytes**; IRAM **28,915 / 32,768 bytes**; static DRAM **45,456 bytes**, `.noinit` **56 bytes**.
- LittleFS: **1,024,000 bytes**, 11 allowlisted public files read back byte-for-byte. The full image hash depends on the build timestamp embedded by mklittlefs.
- Full Flash recovery capture: two independent **4,194,304-byte** reads passed `tools/verify_factory_backup.py` and matched byte-for-byte. Copies are kept locally with mode 0600 inside a mode 0700 directory; the backup and derived private image are excluded from the source archive and GitHub.
- Private C29 LittleFS installation image: prepared for the confirmed **0x300000** region and unpacked again. All **7 non-web payloads** (configuration, certificates, CA index and persisted state) match the original byte-for-byte; all **10 current public web files** match the C29 staging tree byte-for-byte. The previous device image lacked the college-logo preview asset; the candidate includes it.

## Production blockers

- The current candidate has not been installed, so the updated cancellation behavior and LocalAdmin valid-CSRF save still need real-browser/device confirmation.
- TFT CS and the exact physical display wiring remain unresolved.
- Alerts/weather still use synchronous upstream HTTP work; measured device stalls have reached several seconds.
- Recovery-image integrity is now backed by two matching full reads, but restoring the image on a test device remains unverified.
- A sustained on-device soak remains unverified.

No firmware or LittleFS image was written to the device in this stage. C20's earlier firmware-only authorization does not cover installing the prepared C29 LittleFS image.
