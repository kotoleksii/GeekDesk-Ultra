#!/usr/bin/env python3
"""Prepare a private LittleFS image from two verified full Flash backups.

This tool only handles local files. It never opens a serial port or writes Flash.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tempfile

if __package__:
    from .prepare_littlefs import ASSETS, ROOT
    from .verify_factory_backup import BackupVerificationError, verify_factory_backups
else:
    from prepare_littlefs import ASSETS, ROOT
    from verify_factory_backup import BackupVerificationError, verify_factory_backups

FLASH_SIZE = 4 * 1024 * 1024
FS_OFFSET = 0x300000
FS_SIZE = 1024000
PAGE_SIZE = 256
BLOCK_SIZE = 8192
WEB_FILES = {Path("www/index.html")} | {Path("www/assets") / name for name in ASSETS}


class PreparationError(ValueError):
    pass


def outside_source(path):
    return path != ROOT and ROOT not in path.parents


def contents(directory):
    files = {}
    for path in directory.rglob("*"):
        if path.is_symlink() or not (path.is_dir() or path.is_file()):
            raise PreparationError("unsupported filesystem entry")
        if path.is_file():
            files[path.relative_to(directory)] = path.read_bytes()
    return files


def run_mklittlefs(tool, action, directory, image):
    result = subprocess.run(
        [str(tool), action, str(directory), "-a", "-p", str(PAGE_SIZE),
         "-b", str(BLOCK_SIZE), "-s", str(FS_SIZE), str(image)],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
    if result.returncode:
        raise PreparationError("LittleFS extraction or creation failed")


def prepare(first, second, output, tool):
    first, second, output = (Path(p).resolve() for p in (first, second, output))
    if not all(outside_source(p) for p in (first, second, output)):
        raise PreparationError("backups and output must be outside the repository")
    parent = output.parent.stat()
    if not stat.S_ISDIR(parent.st_mode) or parent.st_uid != os.getuid() or parent.st_mode & 0o077:
        raise PreparationError("output directory must be private and owned by the current user")
    if output.exists():
        raise PreparationError("output already exists")
    hashes = verify_factory_backups(str(first), str(second), FLASH_SIZE)
    if hashes[0] != hashes[1]:
        raise PreparationError("full Flash backups differ")
    flash = first.read_bytes()
    if len(flash) != FLASH_SIZE or hashlib.sha256(flash).hexdigest() != hashes[0] or flash != second.read_bytes():
        raise PreparationError("full Flash backups changed or differ")
    with tempfile.TemporaryDirectory(prefix=".geekdesk-", dir=output.parent) as temporary:
        work = Path(temporary)
        source_image = work / "source.bin"
        source_image.write_bytes(flash[FS_OFFSET:FS_OFFSET + FS_SIZE])
        original = work / "original"
        original.mkdir()
        run_mklittlefs(tool, "-u", original, source_image)
        before = contents(original)
        # Only the public page and its preview images may change.
        for relative in WEB_FILES:
            public = ROOT / "web/index.html" if relative == Path("www/index.html") else ASSETS[relative.name]
            destination = original / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(public, destination)
        expected = dict(before)
        for relative in WEB_FILES:
            expected[relative] = (original / relative).read_bytes()
        candidate = work / "candidate.bin"
        run_mklittlefs(tool, "-c", original, candidate)
        if candidate.stat().st_size != FS_SIZE:
            raise PreparationError("unexpected LittleFS image size")
        readback = work / "readback"
        readback.mkdir()
        run_mklittlefs(tool, "-u", readback, candidate)
        if contents(readback) != expected:
            raise PreparationError("LittleFS readback differs from the expected files")
        image = candidate.read_bytes()
        # Never replace an existing output, including one created during preparation.
        fd = os.open(output, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        try:
            with os.fdopen(fd, "wb") as stream:
                stream.write(image)
                stream.flush()
                os.fsync(stream.fileno())
        except OSError:
            output.unlink(missing_ok=True)
            raise
    return len(image), hashlib.sha256(image).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--copy-a", required=True)
    parser.add_argument("--copy-b", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--mklittlefs", required=True)
    args = parser.parse_args()
    try:
        size, digest = prepare(args.copy_a, args.copy_b, args.output, args.mklittlefs)
    except (OSError, BackupVerificationError, PreparationError):
        # Paths and filesystem contents may contain private information.
        print("BLOCKED: перевірте копії, права приватного каталогу та інструмент LittleFS.", file=sys.stderr)
        return 1
    print(f"LittleFS: {size} байтів, SHA-256 {digest}. Перевірка вмісту пройдена.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
