#!/usr/bin/env python3
"""Stage the pinned PlatformIO platform and packages in this project workspace."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import shutil
import sys


ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(os.environ.get("PLATFORMIO_SOURCE_CORE_DIR", Path.home() / ".platformio")).expanduser()
TARGET = Path(os.environ.get("PLATFORMIO_CORE_DIR", ROOT / ".pio" / "platformio-core")).expanduser()


def source_fingerprint() -> str:
    digest = hashlib.sha256()
    for name in ("platforms", "packages"):
        base = SOURCE / name
        if not base.is_dir():
            raise FileNotFoundError(f"PlatformIO source directory is missing: {base}")
        for path in sorted(base.rglob("*")):
            rel = path.relative_to(SOURCE).as_posix()
            if path.is_symlink():
                item = f"L\0{rel}\0{os.readlink(path)}\n".encode()
            elif path.is_file():
                stat = path.stat()
                item = f"F\0{rel}\0{stat.st_size}\0{stat.st_mtime_ns}\n".encode()
            elif path.is_dir():
                item = f"D\0{rel}\n".encode()
            else:
                continue
            digest.update(item)
    return digest.hexdigest()


def main() -> int:
    source = SOURCE.resolve()
    target = TARGET.resolve()
    if source == target or source in target.parents:
        print("BLOCKED: isolated PlatformIO core must not be the global source directory.", file=sys.stderr)
        return 2
    if not all((source / name).is_dir() for name in ("platforms", "packages")):
        target.mkdir(parents=True, exist_ok=True)
        for name in ("platforms", "packages"):
            (target / name).mkdir(exist_ok=True)
        print(f"PASS: prepared fresh project-local PlatformIO core at {target}")
        return 0
    fingerprint = source_fingerprint()
    marker = target / ".source-platformio-snapshot.sha256"
    if marker.is_file() and marker.read_text(encoding="ascii").strip() == fingerprint and all(
        (target / name).is_dir() for name in ("platforms", "packages")
    ):
        print(f"PASS: using project-isolated PlatformIO core at {target}")
        return 0

    target.mkdir(parents=True, exist_ok=True)
    for name in ("platforms", "packages"):
        destination = target / name
        if destination.exists():
            shutil.rmtree(destination)
        shutil.copytree(SOURCE / name, destination, symlinks=True)
    marker.write_text(fingerprint + "\n", encoding="ascii")
    print(f"PASS: staged PlatformIO packages in project-local core {target}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError) as exc:
        print(f"BLOCKED: {exc}", file=sys.stderr)
        raise SystemExit(2)
