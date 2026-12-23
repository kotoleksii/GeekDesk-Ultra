#!/usr/bin/env python3
"""Fail when a LocalAdmin response path leaves too little of the ESP8266 loop stack."""
from pathlib import Path
import re
import subprocess
import sys

LOOP_STACK = 4096
# Room below writeAll() for the TLS record writer, lwIP and vsnprintf frames.
RESERVE = 700
BASE = ("loop_wrapper()", "loop", "LocalAdmin::handle()", "LocalAdmin::dispatch(")
PATHS = {
    "GET /api/status body": ("sendStatus(", "sendJson(", "sendJsonBody(", "writeAll("),
    "GET /api/status headers": ("sendStatus(", "sendJson(", "headers(", "writeAll("),
    "GET /api/settings body": ("sendSettings(", "sendJson(", "sendJsonBody(", "writeAll("),
    "POST /api/settings body": ("handlePost(", "saveSettings(", "sendSettings(", "sendJson(", "sendJsonBody(", "writeAll("),
    "GET static file": ("sendStatic(", "headers(", "writeAll("),
}
PROLOGUE_LINES = 45


def frame_sizes(disassembly):
    frames, name, line_number, a9 = {}, None, 0, 0
    for line in disassembly.splitlines():
        start = re.match(r"^[0-9a-f]+ <(.*)>:$", line)
        if start:
            name, line_number, a9 = start.group(1), 0, 0
            frames[name] = 0
            continue
        line_number += 1
        if name is None or line_number > PROLOGUE_LINES:
            continue
        constant = re.search(r"\bmovi\s+a9, (\S+)", line)
        if constant:
            a9 = int(constant.group(1), 0)
        small = re.search(r"\baddi\s+a1, a1, -(\d+)", line)
        if small:
            frames[name] += int(small.group(1))
        elif re.search(r"\bsub\s+a1, a1, a9\b", line):
            frames[name] += a9
    return frames


def find(frames, wanted):
    if wanted in ("loop", "loop_wrapper()"):
        matches = [size for name, size in frames.items() if name == wanted]
    else:
        needle = wanted if wanted.startswith("LocalAdmin::") else "LocalAdmin::" + wanted
        matches = [size for name, size in frames.items() if "geekdesk::" + needle in name]
    if not matches:
        raise ValueError(f"stack frame not found: {wanted}")
    return max(matches)


def main(objdump, elf):
    output = subprocess.run([objdump, "-dC", elf], check=True, capture_output=True, text=True).stdout
    frames = frame_sizes(output)
    failed = False
    for label, path in PATHS.items():
        used = sum(find(frames, name) for name in BASE + path)
        print(f"Stack {label}: {used}/{LOOP_STACK} bytes before TLS write")
        failed |= used > LOOP_STACK - RESERVE
    if failed:
        print("FAIL: a LocalAdmin response path leaves too little loop stack.", file=sys.stderr)
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: check_stack.py OBJDUMP ELF")
    try:
        sys.exit(main(sys.argv[1], sys.argv[2]))
    except ValueError as error:
        sys.exit(f"BLOCKED: {error}")
