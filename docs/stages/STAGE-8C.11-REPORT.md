# Stage 8C.11 — Weather and UkraineAlarm configuration

**Date:** 2026-12-20  
**Status:** source candidate only; not approved for installation.

## Scope

This writable source copy is based on the Stage 8C.10 source candidate supplied in Downloads. The Stage 8C.10 weather MFLN handshake fix is present and unchanged in this stage. No firmware or LittleFS image was built, and no device was accessed.

## Changes

- `/local.json` can now provide `ukraineAlarmRegionId` as a separate opaque string. The firmware never derives this ID from internal `territory: 12`.
- UkraineAlarm accepts a scoped response only when its exact ID, `State` type, explicit `activeAlerts` array, and `regionName="Запорізька область"` all match. A missing or different name remains Unknown.
- Missing or invalid provider ID or missing API token disables only alert polling. Wi-Fi and weather continue; the alert state remains Unknown. Boot diagnostics report only the problem category and never print the token or provider ID.
- Persisted warning restoration now happens after the final region configuration, so selecting the provider scope does not discard the existing stale warning.
- Weather keeps the Stage 8C.10 HTTP/1.1 keep-alive path and checks MFLN while the TLS connection is still open.

## Verification

- Native C++ suite: 570/570 passed.
- Native suite with UBSan: 570/570 passed.
- Python unit suite: 49/49 passed.
- The official UkraineAlarm SDK documents `regionName` on `AlertRegionModel`, `regionId` as a string, and the `/api/v3/regions` catalog. Those fields are used for the scoped check; this does not replace a live API response. See [AlertRegionModel](https://github.com/UkraineAlarm/UkraineAlarm-python/blob/master/docs/AlertRegionModel.md), [RegionsViewModel](https://github.com/UkraineAlarm/UkraineAlarm-python/blob/master/docs/RegionsViewModel.md), and [AlertsApi](https://github.com/UkraineAlarm/UkraineAlarm-python/blob/master/docs/AlertsApi.md).
- The live UkraineAlarm probe was not run because it needs the API key entered at its hidden prompt. No key was read from a local config, placed in the source, or printed.
- PlatformIO is unavailable in this environment, so target compilation and the ESP8266 Open-Meteo serial check remain unverified.

## Remaining acceptance work

1. Run `python3 tools/test_live_ukrainealarm.py` locally and enter the API key only at its hidden prompt. Confirm the catalog lookup, scoped HTTP 200 response, exact region name, and decoder result without sharing the key.
2. Add the returned provider ID to the private device `/local.json`; keep the token and other local credentials out of this source tree and any ZIP.
3. Build the target firmware with PlatformIO. On the device, confirm a weather log containing `status`, `connected`, `mfln4096`, `heap`, and `maxBlock`; a host test cannot establish the ESP8266 handshake result.
4. Keep `GD_VERIFIED_HARDWARE=0`. Hardware qualification, backup/recovery, and any physical write remain separate and unapproved.
