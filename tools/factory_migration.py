"""Offline factory evidence and destructive-range audit. No device access."""
import hashlib
import zipfile
from pathlib import Path
from esp8266_image import verify_image
from deployment_sim import rounded, plan, FS_BYTES, FS_START, FS_END

FACTORY_NAME = 'FW-Smalltv-Ultra-V9.0.50.bin'
FACTORY_SHA256 = 'a40e79eb3ff557acb8e55c7114faa8e64c82974030a54328ffc21adb75c9d32e'
FACTORY_MD5 = 'a5fe50093ada3c2637225bbf306a62c3'
FACTORY_BYTES = 505200
FACTORY_FS_START = 0x100000
FACTORY_FS_BYTES = 3121152  # Reported by /space.json; matches the reference linker.
FACTORY_FS_FREE = 1244684  # Historical observation, not a live measurement.


def audit(path):
    with zipfile.ZipFile(path) as z:
        entries = z.infolist()
        if sorted(i.filename for i in entries) != sorted([FACTORY_NAME, 'md5sum.txt']):
            raise ValueError('Unexpected factory archive members')
        if z.getinfo(FACTORY_NAME).file_size != FACTORY_BYTES or z.getinfo('md5sum.txt').file_size > 512:
            raise ValueError('Unexpected factory archive size')
        raw = z.read(FACTORY_NAME)
        md5 = z.read('md5sum.txt').decode('ascii').split()
    if (len(raw) != FACTORY_BYTES or hashlib.sha256(raw).hexdigest() != FACTORY_SHA256 or
            hashlib.md5(raw).hexdigest() != FACTORY_MD5 or not md5 or md5[0] != FACTORY_MD5):
        raise ValueError('Factory archive identity mismatch')
    structure = verify_image(raw)
    structure['format'] = 'COMPATIBLE_WITH_REFERENCE_PARSER_VENDOR_CORE_UNKNOWN'
    return {'status': 'KNOWN_VENDOR_IMAGE_MATCH', 'sha256': FACTORY_SHA256,
            'bytes': len(raw), 'header': list((raw[2], raw[3] >> 4, raw[3] & 15)),
            'structure': structure, 'factory_fs_reported_bytes': FACTORY_FS_BYTES,
            'factory_layout': 'INFERRED_4M3M', 'factory_fs_range': [FACTORY_FS_START, FS_END],
            'factory_ota_estimate_bytes': FACTORY_FS_START - rounded(len(raw)),
            'actual_factory_ota_capacity': 'UNKNOWN', 'full_device_backup': 'NOT_AVAILABLE'}


def transition(factory, loader_bytes, app_bytes, fs_bytes):
    p = plan(loader_bytes, app_bytes, fs_bytes, FS_START-rounded(loader_bytes))
    if p.app_start < rounded(app_bytes):
        raise ValueError('Activation overlaps source')
    # Staging and filesystem target all consume the original filesystem address range.
    ranges = {'firmware_stage': [p.app_start, FS_START],
              'littlefs_stage': [p.fs_stage, p.app_start], 'littlefs_target': [FS_START, FS_END]}
    overlap = sum(max(0, min(b, FS_END)-max(a, FACTORY_FS_START)) for a,b in ranges.values())
    limit = factory['factory_ota_estimate_bytes']
    return {'status': 'OFFLINE_PLAN_ONLY', 'factory_loader_fit': 'ESTIMATE_FITS' if rounded(loader_bytes) <= limit else 'ESTIMATE_TOO_LARGE',
            'factory_loader_stage': [FACTORY_FS_START-rounded(loader_bytes), FACTORY_FS_START],
            'factory_ota_estimated_remaining_bytes': limit-rounded(loader_bytes),
            'factory_fs_overlap_bytes': overlap, **ranges,
            'post_loader_export': 'CANDIDATE_FS_ONLY', 'pre_loader_backup': 'REQUIRED_NOT_AVAILABLE',
            'independent_recovery': 'NOT_VERIFIED', 'activation': 'BLOCKED', 'network_write_routes': 'DISABLED'}


if __name__ == '__main__':
    import argparse, json
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('factory_zip', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.factory_zip), indent=2))
