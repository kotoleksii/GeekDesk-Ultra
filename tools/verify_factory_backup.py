#!/usr/bin/env python3
"""Compare two complete, independently captured factory flash images."""

import argparse
from contextlib import ExitStack
import hashlib
import os
import stat
import sys
from pathlib import Path
from typing import BinaryIO, Tuple


class BackupVerificationError(ValueError):
    """Raised when backup files do not meet the verification requirements."""


def _file_signature(stream: BinaryIO) -> Tuple[int, int, int, int, int]:
    info = os.fstat(stream.fileno())
    return (info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns)


def _hash_open_file(stream: BinaryIO, label: str, expected_size: int) -> str:
    before = _file_signature(stream)
    if not stat.S_ISREG(os.fstat(stream.fileno()).st_mode):
        raise BackupVerificationError("потрібен звичайний файл: " + label)
    if before[2] != expected_size:
        raise BackupVerificationError(
            "неправильний розмір файла %s: %d байтів, очікується %d"
            % (label, before[2], expected_size)
        )

    digest = hashlib.sha256()
    total = 0
    while True:
        chunk = stream.read(1024 * 1024)
        if not chunk:
            break
        digest.update(chunk)
        total += len(chunk)

    after = _file_signature(stream)
    if total != expected_size or after != before:
        raise BackupVerificationError("файл змінився або прочитаний не повністю: " + label)
    return digest.hexdigest()


def _open_regular_file(path: str, label: str) -> BinaryIO:
    candidate = Path(path)
    before = candidate.stat()
    if not stat.S_ISREG(before.st_mode):
        raise BackupVerificationError("потрібен звичайний файл: " + label)
    stream = candidate.open("rb")
    opened = os.fstat(stream.fileno())
    if (opened.st_dev, opened.st_ino) != (before.st_dev, before.st_ino):
        stream.close()
        raise BackupVerificationError("файл змінився під час відкриття: " + label)
    return stream


def verify_factory_backups(first_path: str, second_path: str, expected_size: int) -> Tuple[str, str]:
    """Return SHA-256 digests after validating two distinct complete files."""
    if expected_size <= 0:
        raise BackupVerificationError("очікуваний розмір має бути додатним")

    with ExitStack() as stack:
        first = stack.enter_context(_open_regular_file(first_path, "A"))
        second = stack.enter_context(_open_regular_file(second_path, "B"))
        first_identity = _file_signature(first)[:2]
        second_identity = _file_signature(second)[:2]
        if first_identity == second_identity:
            raise BackupVerificationError("потрібні дві окремі копії, а не один файл або hard link")

        first_hash = _hash_open_file(first, "A", expected_size)
        second_hash = _hash_open_file(second, "B", expected_size)
    return first_hash, second_hash


def _positive_size(value: str) -> int:
    try:
        size = int(value, 0)
    except ValueError as error:
        raise argparse.ArgumentTypeError("вкажіть розмір у байтах, наприклад 4194304") from error
    if size <= 0:
        raise argparse.ArgumentTypeError("розмір має бути додатним")
    return size


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Офлайн-перевірка двох резервних копій повної SPI Flash."
    )
    parser.add_argument("--expected-size", required=True, type=_positive_size,
                        help="підтверджений розмір Flash у байтах")
    parser.add_argument("copy_a", help="перша незалежно зчитана копія")
    parser.add_argument("copy_b", help="друга незалежно зчитана копія")
    args = parser.parse_args(argv)

    try:
        first_hash, second_hash = verify_factory_backups(
            args.copy_a, args.copy_b, args.expected_size
        )
    except (OSError, BackupVerificationError) as error:
        print("Помилка перевірки: " + str(error), file=sys.stderr)
        return 2

    print("Копія A SHA-256: " + first_hash)
    print("Копія B SHA-256: " + second_hash)
    if first_hash != second_hash:
        print("ПОМИЛКА: резервні копії відрізняються.", file=sys.stderr)
        return 1
    print("Копії побайтно збігаються. Відновлення на тестовій платі не перевірене.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
