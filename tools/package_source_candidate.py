#!/usr/bin/env python3
"""Create and verify a clean, non-installable Stage 8C.37 source archive."""
from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
import re
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]
ARCHIVE_PREFIX = "GeekDesk-Ultra-Stage8C.37-Source-Candidate-NOT-APPROVED"
MANIFEST_NAME = "SOURCE-SHA256SUMS-8C36.txt"
DEFAULT_ARCHIVE = f"{ARCHIVE_PREFIX}.zip"
EXCLUDED_DIRS = {".git", ".pio", "artifacts", "__pycache__", "__MACOSX"}
EXCLUDED_BASENAMES = {
    ".DS_Store",
    "SOURCE-SHA256SUMS-8C13.txt",
    "loader_local.h",
    "loader_image_pin.h",
    "local.json",
    "certs.idx",
    "release-envelope.bin",
    "release-signature.bin",
    "release-manifest.bin",
    "write-attempted.json",
    "activation-attempted.json",
    "prepared.json",
    "provenance.json",
}
PRIVATE_SUFFIXES = {".pem", ".key", ".p12", ".pfx"}
SECRET_PATTERNS = (
    re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
    re.compile(rb"(?i)\bBearer\s+[A-Za-z0-9._~+/=-]{40,}"),
)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def is_excluded(relative: Path) -> bool:
    if any(part in EXCLUDED_DIRS or part.startswith(".geekdesk-") for part in relative.parts):
        return True
    if relative.suffix.lower() == ".zip" and relative.name.startswith("GeekDesk-Ultra-Stage"):
        return True
    if relative.name.startswith("GeekDesk-Ultra-Stage") and relative.name.endswith(".zip.sha256"):
        return True
    if relative.name.startswith("QA-") and relative.suffix.lower() == ".log":
        return True
    if relative.name in EXCLUDED_BASENAMES:
        return True
    if relative.suffix.lower() in PRIVATE_SUFFIXES or relative.suffix.lower() in {".pyc", ".pyo"}:
        return True
    if relative.name.startswith("SOURCE-SHA256SUMS-") and relative.suffix.lower() == ".txt":
        return True
    return False


def collect_files(archive: Path, sidecar: Path) -> list[Path]:
    collected: list[Path] = []
    for current, directory_names, file_names in os.walk(ROOT, followlinks=False):
        current_path = Path(current)
        directory_names[:] = sorted(
            name for name in directory_names
            if name not in EXCLUDED_DIRS and not name.startswith(".geekdesk-")
        )
        for name in sorted(file_names):
            path = current_path / name
            relative = path.relative_to(ROOT)
            if is_excluded(relative) or path.resolve() in {archive.resolve(), sidecar.resolve()}:
                continue
            if path.is_symlink():
                raise RuntimeError(f"source tree contains a symlink: {relative.as_posix()}")
            if not path.is_file():
                continue
            data = path.read_bytes()
            for pattern in SECRET_PATTERNS:
                if pattern.search(data):
                    raise RuntimeError(f"possible private credential in source file: {relative.as_posix()}")
            collected.append(path)
    return sorted(collected, key=lambda path: path.relative_to(ROOT).as_posix())


def make_manifest(files: list[Path]) -> bytes:
    lines = [
        "# SHA-256 manifest for the Stage 8C.37 source candidate archive.",
        "# Hashes cover archived files except this manifest itself.",
        "# Generated .pio/artifacts, previous-stage archives and manifests, raw QA logs, OS caches and private credentials are excluded.",
        "# From the extracted package root, verify with: shasum -a 256 -c SOURCE-SHA256SUMS-8C36.txt",
    ]
    for path in files:
        relative = path.relative_to(ROOT).as_posix()
        lines.append(f"{sha256(path.read_bytes())}  {relative}")
    return ("\n".join(lines) + "\n").encode("utf-8")


def make_archive(files: list[Path], manifest: bytes, archive: Path) -> None:
    archive.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(prefix=".stage8c34-source-", suffix=".zip", dir=archive.parent, delete=False) as handle:
        temporary = Path(handle.name)
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as package:
            for path in files:
                relative = path.relative_to(ROOT).as_posix()
                info = zipfile.ZipInfo(f"{ARCHIVE_PREFIX}/{relative}", date_time=(2020, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                info.create_system = 3
                mode = path.stat().st_mode
                info.external_attr = ((0o755 if mode & 0o111 else 0o644) & 0xFFFF) << 16
                package.writestr(info, path.read_bytes())
            manifest_info = zipfile.ZipInfo(f"{ARCHIVE_PREFIX}/{MANIFEST_NAME}", date_time=(2020, 1, 1, 0, 0, 0))
            manifest_info.compress_type = zipfile.ZIP_DEFLATED
            manifest_info.create_system = 3
            manifest_info.external_attr = (0o644 & 0xFFFF) << 16
            package.writestr(manifest_info, manifest)
        temporary.replace(archive)
    finally:
        temporary.unlink(missing_ok=True)


def verify_archive(files: list[Path], manifest: bytes, archive: Path, sidecar: Path) -> tuple[int, int]:
    expected: dict[str, str] = {}
    for line in manifest.decode("utf-8").splitlines():
        if line and not line.startswith("#"):
            digest, relative = line.split("  ", 1)
            expected[relative] = digest

    with zipfile.ZipFile(archive, "r") as package:
        bad_entry = package.testzip()
        if bad_entry:
            raise RuntimeError(f"archive CRC check failed: {bad_entry}")
        members = set(package.namelist())
        manifest_path = f"{ARCHIVE_PREFIX}/{MANIFEST_NAME}"
        if package.read(manifest_path) != manifest:
            raise RuntimeError("archive manifest does not match generated manifest")
        for path in files:
            relative = path.relative_to(ROOT).as_posix()
            member = f"{ARCHIVE_PREFIX}/{relative}"
            if member not in members:
                raise RuntimeError(f"archive is missing {relative}")
            if sha256(package.read(member)) != expected[relative]:
                raise RuntimeError(f"archive content hash mismatch: {relative}")
        if members != {f"{ARCHIVE_PREFIX}/{name}" for name in expected} | {manifest_path}:
            raise RuntimeError("archive contains an unmanifested member")
        for member in members:
            relative = Path(member).relative_to(ARCHIVE_PREFIX)
            if relative.as_posix() != MANIFEST_NAME and is_excluded(relative):
                raise RuntimeError(f"excluded file found in archive: {relative.as_posix()}")

    archive_hash = sha256(archive.read_bytes())
    sidecar.write_text(f"{archive_hash}  {archive.name}\n", encoding="ascii")
    return len(files), archive.stat().st_size


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", default=DEFAULT_ARCHIVE, help="archive path relative to the project root")
    args = parser.parse_args()
    archive = Path(args.output)
    if not archive.is_absolute():
        archive = ROOT / archive
    archive = archive.resolve()
    if ROOT not in archive.parents:
        parser.error("archive must be written inside the project root")
    sidecar = Path(f"{archive}.sha256")
    manifest_path = ROOT / MANIFEST_NAME

    files = collect_files(archive, sidecar)
    manifest = make_manifest(files)
    manifest_path.write_bytes(manifest)
    make_archive(files, manifest, archive)
    count, size = verify_archive(files, manifest, archive, sidecar)
    print(f"PASS: source archive CRC and SHA-256 manifest verified ({count} files)")
    print(f"Archive: {archive.relative_to(ROOT)} ({size} bytes)")
    print(f"Archive SHA-256 sidecar: {sidecar.relative_to(ROOT)}")
    print("Excluded: .pio, artifacts, previous-stage manifests, raw QA logs, archive sidecars, OS caches and private credentials")
    print("Status: source candidate only; public GD_VERIFIED_HARDWARE=0; device installation status is documented in docs/stages/STAGE-8C.37-REPORT.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
