#!/usr/bin/env python3
"""Offline migration inventory. Never contacts or updates a device."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

MODEL = "SmallTV-Ultra"
VERSION = "Ultra-V9.0.50"
LOADER_BUDGET = 300 * 1024  # Engineering target, not measured factory OTA capacity.
APP_BUILD_BUDGET = 1_044_464  # Existing candidate build profile, not measured OTA space.
MAX_IDENTITY_BYTES = 4096


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate JSON key")
        result[key] = value
    return result


def identity_matches(path):
    with path.open("rb") as source:
        data = source.read(MAX_IDENTITY_BYTES + 1)
    if len(data) > MAX_IDENTITY_BYTES:
        raise ValueError("Identity response is too large")
    obj = json.loads(data, object_pairs_hook=unique_object)
    return isinstance(obj, dict) and obj.get("m") == MODEL and obj.get("v") == VERSION


def inspect_binary(path, budget):
    # This is a bounded size/header/hash check, not ESP image validation.
    if path is None:
        return {"status": "MISSING", "budget_bytes": budget}
    with path.open("rb") as source:
        raw = source.read(budget + 1)
    if len(raw) > budget:
        return {"status": "OVER_BUDGET", "budget_bytes": budget}
    if len(raw) < 8 or raw[0] != 0xE9:
        return {"status": "HEADER_REJECTED", "budget_bytes": budget, "bytes": len(raw)}
    return {"status": "BASIC_CHECK_ONLY", "budget_bytes": budget,
            "bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest()}


def report(identity, loader=None, application=None):
    matched = identity_matches(identity)
    return {
        "factory_identity": "MATCH" if matched else "MISMATCH",
        "loader": inspect_binary(loader, LOADER_BUDGET),
        "application": inspect_binary(application, APP_BUILD_BUDGET),
        "factory_ota_capacity_verified": False,
        "physical_flash_verified": False,
        "image_format_verified": False,
        "filesystem_migration_verified": False,
        "independent_recovery_verified": False,
        "installation": "BLOCKED",
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("identity", type=Path, help="Saved local /v.json response")
    parser.add_argument("--loader", type=Path, help="Optional local loader candidate")
    parser.add_argument("--application", type=Path, help="Optional local application candidate")
    args = parser.parse_args(argv)
    try:
        result = report(args.identity, args.loader, args.application)
    except (OSError, ValueError, RecursionError):
        print(json.dumps({"status": "INVALID_INPUT", "installation": "BLOCKED"}))
        return 2
    print(json.dumps(result, indent=2))
    # No input can turn this inventory into installation approval.
    return 2


if __name__ == "__main__":
    sys.exit(main())
