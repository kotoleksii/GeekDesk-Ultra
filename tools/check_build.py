#!/usr/bin/env python3
"""Report target sections and create an explicitly unapproved build artifact."""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / ".pio/build/ultra_candidate"
FIRMWARE = BUILD / "firmware.bin"
ELF = BUILD / "firmware.elf"
FILESYSTEM = BUILD / "littlefs.bin"
CA_MANIFEST = ROOT / "assets/certs-manifest.json"
APP_CAPACITY = 1_044_464
LITTLEFS_CAPACITY = 1_024_000
LITTLEFS_PAGE_SIZE = 256
LITTLEFS_BLOCK_SIZE = 8_192
IRAM_CAPACITY = 32_768
DRAM_CAPACITY = 81_920

if not FIRMWARE.is_file() or not ELF.is_file() or not FILESYSTEM.is_file():
    sys.exit("BLOCKED: target firmware, ELF report, or LittleFS image is missing.")
ca_manifest = json.loads(CA_MANIFEST.read_text(encoding="utf-8"))
staged_ca = ROOT / ".pio/fs-data/certs.ar"
if not staged_ca.is_file() or staged_ca.stat().st_size != ca_manifest["bytes"]:
    sys.exit("BLOCKED: expected public CA archive is missing from LittleFS staging.")
if hashlib.sha256(staged_ca.read_bytes()).hexdigest() != ca_manifest["sha256"]:
    sys.exit("FAIL: LittleFS staging CA archive does not match the pinned public trust store.")
raw = FIRMWARE.read_bytes()
if len(raw) > APP_CAPACITY:
    sys.exit("FAIL: firmware binary exceeds the selected application slot")
if len(raw) < 8 or raw[0] != 0xE9:
    sys.exit("FAIL: unexpected ESP8266 image header")
if len(FILESYSTEM.read_bytes()) > LITTLEFS_CAPACITY:
    sys.exit("FAIL: LittleFS image exceeds the selected 4M1M partition")

pio_core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
size_tool = pio_core / "packages/toolchain-xtensa/bin/xtensa-lx106-elf-size"
if not size_tool.is_file():
    sys.exit(f"BLOCKED: Xtensa size tool not found: {size_tool}")
littlefs_tool = pio_core / "packages/tool-mklittlefs/mklittlefs"
if not littlefs_tool.is_file():
    sys.exit(f"BLOCKED: LittleFS image reader not found: {littlefs_tool}")
expected_files = {
    Path("certs.ar"),
    Path("www/index.html"),
    Path("www/assets/clock.png"),
    Path("www/assets/college-logo.png"),
    Path("www/assets/analog.png"),
    Path("www/assets/modular.png"),
    Path("www/assets/night.png"),
    Path("www/assets/weather-day.png"),
    Path("www/assets/alert.png"),
    Path("www/assets/alert-yellow.png"),
    Path("www/assets/alert-red.png"),
}
filesystem_readback_ok = False
with tempfile.TemporaryDirectory(prefix="geekdesk-littlefs-check-") as unpacked_dir:
    unpacked = Path(unpacked_dir)
    result = subprocess.run(
        [
            str(littlefs_tool), "-u", str(unpacked),
            "-p", str(LITTLEFS_PAGE_SIZE), "-b", str(LITTLEFS_BLOCK_SIZE),
            "-s", str(LITTLEFS_CAPACITY), str(FILESYSTEM),
        ],
        capture_output=True,
        text=True,
    )
    if result.returncode:
        sys.exit("FAIL: LittleFS image cannot be mounted and read back by mklittlefs.")
    extracted_files = {path.relative_to(unpacked) for path in unpacked.rglob("*") if path.is_file()}
    if extracted_files != expected_files:
        sys.exit("FAIL: LittleFS image file set does not match the approved public payload.")
    for relative in expected_files:
        staged = ROOT / ".pio/fs-data" / relative
        extracted = unpacked / relative
        if not staged.is_file() or extracted.read_bytes() != staged.read_bytes():
            sys.exit(f"FAIL: LittleFS image payload mismatch: {relative}")
    filesystem_readback_ok = True
result = subprocess.run([str(size_tool), "-A", str(ELF)], check=True, capture_output=True, text=True)
sections = {}
for line in result.stdout.splitlines():
    match = re.match(r"^(\.data|\.noinit|\.text|\.irom0\.text|\.text1|\.rodata|\.bss)\s+(\d+)\s+", line)
    if match:
        sections[match.group(1)] = int(match.group(2))
required = {".data", ".noinit", ".text", ".text1", ".irom0.text", ".rodata", ".bss"}
if not required.issubset(sections):
    sys.exit("BLOCKED: could not read all ESP8266 memory sections from ELF.")

objdump = size_tool.with_name(size_tool.name.replace("elf-size", "elf-objdump"))
if subprocess.run([sys.executable, str(ROOT / "tools/check_stack.py"), str(objdump), str(ELF)]).returncode:
    sys.exit("FAIL: LocalAdmin stack budget check did not pass.")

iram = sections[".text"] + sections[".text1"]
dram = sections[".data"] + sections[".rodata"] + sections[".bss"]
dram_with_noinit = dram + sections[".noinit"]
flash = sections[".data"] + sections[".text"] + sections[".text1"] + sections[".irom0.text"] + sections[".rodata"]
if flash > APP_CAPACITY or iram > IRAM_CAPACITY or dram_with_noinit > DRAM_CAPACITY:
    sys.exit("FAIL: linked image exceeds the selected ESP8266 memory regions.")

sha256 = hashlib.sha256(raw).hexdigest()
filesystem_sha256 = hashlib.sha256(FILESYSTEM.read_bytes()).hexdigest()
private_recovery = "#define GD_RECOVERY_PRIVATE 1" in (ROOT / "include/geekdesk/RecoveryLocal.h").read_text()
stage = "8C.36-PRIVATE-RECOVERY" if private_recovery else "8C.36-PUBLIC-HARDWARE-GATED"
artifact_dir = ROOT / f"artifacts/Stage-{stage}-CANDIDATE-NOT-APPROVED"
artifact_dir.mkdir(parents=True, exist_ok=True)
artifact = artifact_dir / "firmware.bin"
shutil.copyfile(FIRMWARE, artifact)
(artifact_dir / "littlefs.bin").write_bytes(FILESYSTEM.read_bytes())
(artifact_dir / "SHA256SUMS.txt").write_text(
    f"{sha256}  firmware.bin\n{filesystem_sha256}  littlefs.bin\n"
)
manifest = f"""# Stage {stage} build record

**Кандидат, НЕ схвалений для встановлення.** Компіляція не підтверджує сумісність плати, GPIO, Flash-розмітки або відновлення.

- PlatformIO ESP8266 ESP-12E profile; 4M1M layout selected for this build
- Firmware binary: {len(raw)} bytes
- SHA-256: `{sha256}`
- OTA application slot: {APP_CAPACITY} bytes; linked Flash sections: {flash} bytes; slot remainder: {APP_CAPACITY - flash} bytes
- IRAM code: {iram} / {IRAM_CAPACITY} bytes; remaining: {IRAM_CAPACITY - iram} bytes
- Static DRAM: {dram} bytes; `.noinit`: {sections['.noinit']} bytes; combined: {dram_with_noinit} / {DRAM_CAPACITY} bytes
- LittleFS image: {FILESYSTEM.stat().st_size} / {LITTLEFS_CAPACITY} bytes; SHA-256 `{filesystem_sha256}`
- LittleFS readback: all {len(expected_files)} allowlisted files extracted and byte-checked with the matching mklittlefs geometry ({LITTLEFS_PAGE_SIZE}-byte page, {LITTLEFS_BLOCK_SIZE}-byte block)
- Reproducibility: firmware binary is checked by SHA-256; LittleFS payload file timestamps are normalized to 2024-01-01 UTC, but mklittlefs stamps the volume root with host wall-clock time, so the complete filesystem image hash changes between builds
- Public TLS trust store: {ca_manifest['certificate_count']} Mozilla CA roots; {ca_manifest['bytes']} bytes; SHA-256 `{ca_manifest['sha256']}`
- The build-only Core patch applies bounded DNS/TCP/TLS and request deadlines and wipes the HTTPClient plaintext Authorization header copies before releasing their String buffers
- No home Wi-Fi credentials, service API tokens, server certificate, or signing private key included. Private recovery profile: {private_recovery}; if true, firmware contains unique recovery access credentials and must not be shared.
- Hardware initialization gate: `GD_VERIFIED_HARDWARE=0`

The firmware header and size were checked. This is not a complete image-format, OTA-acceptance, or hardware-compatibility check. Do not flash or upload either image without the separately required hardware verification, factory backup, and recovery approval.
"""
(artifact_dir / "BUILD-MANIFEST.md").write_text(manifest)

print(f"Firmware binary: {len(raw)} bytes")
print(f"SHA-256: {sha256}")
print(f"OTA app slot: {flash}/{APP_CAPACITY} bytes; {APP_CAPACITY - flash} bytes remain")
print(f"IRAM: {iram}/{IRAM_CAPACITY} bytes; {IRAM_CAPACITY - iram} bytes remain")
print(f"Static DRAM: {dram}/{DRAM_CAPACITY} bytes; .noinit {sections['.noinit']} bytes")
print(f"LittleFS image: {FILESYSTEM.stat().st_size}/{LITTLEFS_CAPACITY} bytes")
print(f"LittleFS SHA-256: {filesystem_sha256}")
print(f"Public CA roots: {ca_manifest['certificate_count']} ({ca_manifest['bytes']} bytes)")
print(f"LittleFS readback: {'PASS' if filesystem_readback_ok else 'FAIL'} ({len(expected_files)} files)")
print(f"Stage {stage} candidates only: {artifact} and {artifact_dir / 'littlefs.bin'}")
