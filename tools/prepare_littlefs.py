#!/usr/bin/env python3
"""Stage public web assets for a non-secret LittleFS image."""
from pathlib import Path
import hashlib
import json
import os
import shutil

ROOT = Path(__file__).resolve().parents[1]
STAGING = ROOT / ".pio" / "fs-data"
ASSETS = {
    "analog.png": ROOT / "design/renders/analog-day.png",
    "modular.png": ROOT / "design/renders/modular-day.png",
    "clock.png": ROOT / "design/renders/clock-unknown.png",
    "college-logo.png": ROOT / "design/renders/college-logo.png",
    "night.png": ROOT / "design/renders/night-unknown.png",
    "weather-day.png": ROOT / "design/weather-renders/weather-day.png",
    "alert.png": ROOT / "design/alert-renders/alert.png",
    "alert-yellow.png": ROOT / "design/alert-renders/alert-yellow.png",
    "alert-red.png": ROOT / "design/alert-renders/alert-red.png",
}
CA_ARCHIVE = ROOT / "assets/certs.ar"
CA_MANIFEST = ROOT / "assets/certs-manifest.json"
SOURCE_DATE_EPOCH = 1_704_067_200  # 2024-01-01T00:00:00Z
EXPECTED_STAGED_FILES = {
    Path("certs.ar"),
    Path("www/index.html"),
    *(Path("www/assets") / name for name in ASSETS),
}
EXPECTED_STAGED_PATHS = EXPECTED_STAGED_FILES | {Path("www"), Path("www/assets")}

def main() -> None:
    if STAGING.is_symlink() or (STAGING.exists() and not STAGING.is_dir()):
        raise SystemExit("BLOCKED: LittleFS staging має бути звичайною директорією.")
    if STAGING.exists():
        unexpected = [
            path.relative_to(STAGING)
            for path in STAGING.rglob("*")
            if path.is_symlink() or path.relative_to(STAGING) not in EXPECTED_STAGED_PATHS
        ]
        if unexpected:
            names = ", ".join(str(path) for path in sorted(unexpected))
            raise SystemExit(f"BLOCKED: у LittleFS staging знайдено непогоджені файли: {names}")
    manifest = json.loads(CA_MANIFEST.read_text(encoding="utf-8"))
    archive = CA_ARCHIVE.read_bytes()
    if len(archive) != manifest["bytes"] or hashlib.sha256(archive).hexdigest() != manifest["sha256"]:
        raise SystemExit("BLOCKED: контрольна сума публічного CA-архіву не збігається з маніфестом.")
    site = STAGING / "www"
    assets = site / "assets"
    assets.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(ROOT / "web/index.html", site / "index.html")
    for name, source in ASSETS.items():
        shutil.copyfile(source, assets / name)
    shutil.copyfile(CA_ARCHIVE, STAGING / "certs.ar")
    for path in (STAGING, *STAGING.rglob("*")):
        os.utime(path, (SOURCE_DATE_EPOCH, SOURCE_DATE_EPOCH))
    print(f"Підготовлено публічні вебресурси та {manifest['certificate_count']} CA-корені в {STAGING}; credentials і приватні ключі не копіювалися.")

if __name__ == "__main__":
    main()
