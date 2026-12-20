#!/usr/bin/env python3
"""Future read-only post-Loader collection. Not an installation tool or full backup."""
import argparse
import getpass
import hashlib
import http.client
import json
import os
from pathlib import Path
import re
import struct
import sys

from factory_migration import FACTORY_FS_BYTES

CHUNK = 16384
HOST = '192.168.4.1'


def request(path, size, key=None, body=None):
    conn = http.client.HTTPConnection(HOST, 80, timeout=10)
    try:
        headers = {'Connection': 'close'}
        if key is not None:
            headers.update({'X-GeekDesk-Admission': key, 'Content-Type': 'application/octet-stream'})
        conn.request('GET' if body is None else 'POST', path, body=body, headers=headers)
        response = conn.getresponse()
        expected_type = 'application/json' if body is None else 'application/octet-stream'
        lengths = response.headers.get_all('Content-Length', [])
        if (response.status != 200 or response.getheader('Content-Type') != expected_type or
                response.getheader('Transfer-Encoding') is not None or len(lengths) != 1 or
                not lengths[0].isdigit()):
            raise ValueError('Unexpected response')
        length = int(lengths[0])
        if not 0 < length <= size or (body is not None and length != size):
            raise ValueError('Unexpected response size')
        data = response.read(length)
        if len(data) != length:
            raise ValueError('Incomplete response')
        return data
    finally:
        conn.close()


def validate_status(raw):
    status = json.loads(raw)
    required = { 'installation': 'BLOCKED', 'write_enabled': False,
                'physical_flash_bytes': 4194304, 'configured_flash_bytes': 4194304,
                'linker_matches_candidate': True, 'factory_read_scope': 'POST_LOADER_CANDIDATE_FS_ONLY'}
    if not isinstance(status, dict) or status.get('stage') not in ('8C.2','8C.3') or any(type(status.get(k)) is not type(v) or status.get(k) != v for k,v in required.items()):
        raise ValueError('Unexpected Loader status')
    if type(status.get('sketch_bytes')) is not int or not 0 < status['sketch_bytes'] <= 307200:
        raise ValueError('Unexpected Loader size')
    return status


def collect(destination, key, fetch=request, validate=validate_status):
    if not re.fullmatch('[0-9a-f]{32}', key):
        raise ValueError('Invalid admission key')
    validate(fetch('/status', 2048))
    destination = Path(destination).resolve()
    # Never overwrite or put a raw dump inside the shared source tree.
    if Path(__file__).resolve().parents[1] in destination.parents or destination == Path(__file__).resolve().parents[1]:
        raise ValueError('Choose a private directory outside the source tree')
    destination.mkdir(mode=0o700, parents=False, exist_ok=False)
    digests = []
    for name in ('post-loader-fs-a.bin', 'post-loader-fs-b.bin'):
        validate(fetch('/status', 2048))
        digest = hashlib.sha256()
        with os.fdopen(os.open(destination/name, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'wb') as out:
            for offset in range(0, FACTORY_FS_BYTES, CHUNK):
                count = min(CHUNK, FACTORY_FS_BYTES-offset)
                data = fetch('/factory-read', count, key, struct.pack('<I', offset//CHUNK))
                if len(data) != count:
                    raise ValueError('Truncated block')
                out.write(data); digest.update(data)
            out.flush(); os.fsync(out.fileno())
        digests.append(digest.hexdigest())
    if digests[0] != digests[1]:
        raise ValueError('Two captures disagree; no verified export')
    with os.fdopen(os.open(destination/'report.json', os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'w') as out:
        json.dump({'status': 'POST_LOADER_FS_COPIES_MATCH', 'bytes': FACTORY_FS_BYTES,
                   'sha256': digests[0], 'full_factory_backup': False, 'installation': 'BLOCKED'}, out, indent=2)
    return digests[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--read-post-loader', action='store_true', help='Explicitly enable future read-only collection')
    args = parser.parse_args()
    if not args.read_post_loader:
        parser.error('No device operation without --read-post-loader')
    old = os.umask(0o077)
    try:
        collect(args.output, getpass.getpass('Private Loader admission key: '))
        print('POST_LOADER_FS_COPIES_MATCH; installation remains BLOCKED')
    except (OSError, ValueError, http.client.HTTPException):
        print('BLOCKED_EXPORT; retain any partial files privately', file=sys.stderr); return 2
    finally:
        os.umask(old)
    return 0


if __name__ == '__main__':
    sys.exit(main())
