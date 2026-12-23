#!/usr/bin/env python3
"""Verify the pinned BearSSL timeout patch against isolated Core source copies."""
from pathlib import Path
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT_ROOT = Path(__file__).resolve().parents[1]
CORE = Path(os.environ.get("PLATFORMIO_CORE_DIR", PROJECT_ROOT / ".pio" / "platformio-core"))
RELATIVE = Path("packages/framework-arduinoespressif8266/libraries/ESP8266WiFi/src")
FILES = (
    "WiFiClientSecureBearSSL.h",
    "WiFiClientSecureBearSSL.cpp",
    "WiFiServerSecureBearSSL.h",
    "WiFiServerSecureBearSSL.cpp",
    "../../ESP8266HTTPClient/src/ESP8266HTTPClient.cpp",
    "../../../cores/esp8266/core_esp8266_postmortem.cpp",
)
SOURCE_DIR = CORE / RELATIVE

if not all((SOURCE_DIR / name).is_file() for name in FILES):
    raise SystemExit("BLOCKED: pinned ESP8266 Arduino Core source is incomplete.")

with tempfile.TemporaryDirectory(prefix="geekdesk-bearssl-patch-") as temporary:
    fixture_core = Path(temporary)
    fixture_dir = fixture_core / RELATIVE
    fixture_dir.mkdir(parents=True)
    paths = []
    for name in FILES:
        source_path = SOURCE_DIR / name
        relative_path = RELATIVE / name
        target_path = fixture_core / relative_path
        target_path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source_path, target_path)
        paths.append((name, target_path))

    env = {**os.environ, "PLATFORMIO_CORE_DIR": str(fixture_core)}
    command = [sys.executable, str(ROOT / "tools/patch_esp8266_core.py")]
    first = subprocess.run(command, env=env, capture_output=True, text=True)
    if first.returncode:
        sys.stderr.write(first.stdout)
        sys.stderr.write(first.stderr)
        raise SystemExit(first.returncode)

    header = (fixture_dir / FILES[0]).read_text(encoding="utf-8")
    source = (fixture_dir / FILES[1]).read_text(encoding="utf-8")
    server_header = (fixture_dir / FILES[2]).read_text(encoding="utf-8")
    http_source = (fixture_core / RELATIVE / FILES[4]).read_text(encoding="utf-8")
    postmortem = (fixture_core / RELATIVE / FILES[5]).read_text(encoding="utf-8")
    if "codeWord(values[0])" not in postmortem or "pos, values[0]" in postmortem:
        raise SystemExit("FAIL: crash dumps can expose raw stack contents.")
    required = (
        "void setSecureTimeout(uint32_t timeout) { _secureTimeout = timeout; }",
        "void setRequestTimeout(uint32_t timeout);",
        "_requestDeadlineActive",
        "if (_requestDeadlineActive && int32_t(millis() - _requestDeadline) >= 0) {",
        "    stop(1);",
        "    _requestDeadlineActive = false;",
    )
    if not all(item in header + source for item in required):
        raise SystemExit("FAIL: BearSSL timeout API or transaction-deadline checks are missing.")
    connected_start = source.index("uint8_t WiFiClientSecureCtx::connected() {")
    connected_end = source.index("\nint WiFiClientSecureCtx::availableForWrite", connected_start)
    connected_body = source[connected_start:connected_end]
    deadline_guard = "if (_requestDeadlineActive && int32_t(millis() - _requestDeadline) >= 0) {"
    if connected_body.index(deadline_guard) > connected_body.index("_engineConnected()"):
        raise SystemExit("FAIL: TLS request deadline is checked after the TLS engine state.")
    for signature in ("connect(IPAddress ip, uint16_t port) {", "connect(const char* name, uint16_t port) {"):
        start = source.index("int WiFiClientSecureCtx::" + signature)
        body = source[start:source.index("\n}\n", start)]
        if body.count("if (!result) _dropFailedHandshake();") != 1 or body.index("_connectSSL(") > body.index("_dropFailedHandshake"):
            raise SystemExit("FAIL: a failed TLS handshake can leave its socket open.")
    drop_start = source.index("void WiFiClientSecureCtx::_dropFailedHandshake() {")
    drop_body = source[drop_start:source.index("\n}\n", drop_start)]
    if "discard_received();" not in drop_body or "abort();" not in drop_body or "stop(" in drop_body.replace("until stop()", ""):
        raise SystemExit("FAIL: failed handshake cleanup must drop buffered records without a blocking flush.")
    if "const HandshakeStats& handshakeStats() const" not in header or "_handshakeStats.maxStepMs = stepMs" not in source or "_handshakeStats.resumed = " not in source:
        raise SystemExit("FAIL: TLS connection timing diagnostics are missing.")
    if source.count("GeekDesk shared TLS record arena") != 1 or "arenaSize = 9120" not in source:
        raise SystemExit("FAIL: shared TLS record arena is missing.")
    if "GeekDesk accepted-client handshake deadline" not in server_header:
        raise SystemExit("FAIL: accepted-client TLS handshake timeout is missing.")
    if "wipeString(_headers);" not in http_source or "sending request header (redacted)" not in http_source:
        raise SystemExit("FAIL: HTTP authorization cleanup or header-log redaction is missing.")

    hashes = {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in paths}
    second = subprocess.run(command, env=env, capture_output=True, text=True)
    if second.returncode:
        sys.stderr.write(second.stdout)
        sys.stderr.write(second.stderr)
        raise SystemExit(second.returncode)
    repeated = {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in paths}
    if hashes != repeated:
        raise SystemExit("FAIL: applying the BearSSL timeout patch twice changed Core sources.")

print("PASS: BearSSL deadlines and HTTP authorization wiping patch apply and repeat byte-identically (6 Core files).")
