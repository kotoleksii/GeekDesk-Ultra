#!/usr/bin/env python3
"""Stage 8C.4 client. Real device access is read-only; writes are loopback rehearsal only."""
import argparse
import getpass
import hashlib
import http.client
import ipaddress
import json
import os
from pathlib import Path
import re
import shutil
import sys
import zipfile

import prepare_wifi_session as session
import read_post_loader_fs as export
from factory_migration import FACTORY_NAME, FACTORY_FS_BYTES
from signed_admission import canonical, image_manifest, run_crypto
from ota_verify import manifest as ota_manifest

FACTORY_HOST = '192.168.0.122'
LOADER_HOST = '192.168.4.1'
KEY_PATTERN = re.compile(r'[0-9a-f]{32}')
READ_ROUTES = {'/status', '/factory-read', '/verify', '/verify-fs'}
SESSION_ROUTES = {'/install-begin', '/restore-begin', '/install-block', '/install-prepare', '/install-activate', '/install-abort'}


def object_json(data):
    def unique(pairs):
        result = {}
        for k, v in pairs:
            if k in result:
                raise ValueError('Duplicate JSON field')
            result[k] = v
        return result
    result = json.loads(data, object_pairs_hook=unique)
    if not isinstance(result, dict):
        raise ValueError('Expected JSON object')
    return result


def http_request(host, port, path, limit, body=None, key=None, binary=False, factory=False, timeout=35):
    """One HTTP connection, no redirects, no retry, bounded response."""
    conn = http.client.HTTPConnection(host, port, timeout=timeout)
    try:
        headers = {'Connection': 'close'}
        if body is not None:
            if not KEY_PATTERN.fullmatch(key or ''):
                raise ValueError('Invalid admission key')
            headers.update({'X-GeekDesk-Admission': key, 'Content-Type': 'application/octet-stream'})
        conn.request('GET' if body is None else 'POST', path, body=body, headers=headers)
        response = conn.getresponse()
        if response.status != 200:
            raise ValueError('HTTP request rejected; do not retry a session automatically')
        lengths = response.headers.get_all('Content-Length', [])
        if response.getheader('Transfer-Encoding') is not None or response.getheader('Content-Encoding') is not None:
            raise ValueError('Unsupported response encoding')
        if not factory:
            expected_type = 'application/octet-stream' if binary else 'application/json'
            if response.getheader('Content-Type') != expected_type or len(lengths) != 1:
                raise ValueError('Unexpected Loader response framing')
        if lengths:
            if len(lengths) != 1 or not lengths[0].isdigit():
                raise ValueError('Invalid response length')
            n = int(lengths[0])
            if not 0 < n <= limit or (binary and n != limit):
                raise ValueError('Unexpected response length')
            data = response.read(n)
            if len(data) != n:
                raise ValueError('Truncated response')
        else:
            data = response.read(limit + 1)
            if not 0 < len(data) <= limit:
                raise ValueError('Unexpected response length')
        return data
    finally:
        conn.close()


class LoaderTransport:
    """Physical transport cannot issue install/restore/activation requests."""
    def __init__(self, host=LOADER_HOST, port=80):
        if host != LOADER_HOST or port != 80:
            raise ValueError('Physical Loader address is fixed')
        self.host, self.port = host, port

    def fetch(self, path, limit, key=None, body=None):
        if path not in READ_ROUTES:
            raise ValueError('Physical write routes are disabled')
        if (path == '/status') != (body is None):
            raise ValueError('Unexpected request method')
        return http_request(self.host, self.port, path, limit, body, key, binary=path == '/factory-read')


class RehearsalTransport:
    """Write-capable protocol transport is restricted to IPv4 loopback."""
    def __init__(self, port):
        if type(port) is not int or not 1 <= port <= 65535:
            raise ValueError('Invalid loopback port')
        self.port = port

    def send(self, route, body, key):
        if route not in SESSION_ROUTES:
            raise ValueError('Unexpected session route')
        return object_json(http_request('127.0.0.1', self.port, route, 2048, body, key))


def artifacts(workspace, factory_zip, public_key, expected_stage="8C.3"):
    # Reuse the exact 8C.3 build without reserving a new release revision.
    workspace = workspace.resolve()
    summary = (session.prepare(workspace, factory_zip) if expected_stage=="8C.3" else
               session.prepare(workspace, factory_zip, expected_stage=expected_stage))
    report = object_json((workspace/'build-report.json').read_bytes())
    authority = report['release_authority']
    if (authority.get('status') != 'LOCAL_PERSISTENT' or type(authority.get('reserved_revision')) is not int or
            authority['reserved_revision'] <= 1 or report.get('installation') != ('BLOCKED' if expected_stage=='8C.3' else 'NOT_APPROVED')):
        raise ValueError('Invalid release state')
    fingerprint = session.sha(public_key.read_bytes())
    if any(record.get('public_key_pem_sha256') != fingerprint for record in
           (authority, report['admission'], report['ota_verification'])):
        raise ValueError('Release key fingerprint mismatch')
    if (report['ota_verification'].get('release_revision') != authority['reserved_revision'] or
            report['ota_verification'].get('image_sha256') != report['application']['sha256']):
        raise ValueError('Release revision or image mismatch')
    path = workspace/'application/.pio/build/ultra_candidate'
    manifest, signature = workspace/'admission/manifest.json', workspace/'admission/manifest.sig'
    if manifest.stat().st_size > 2048 or manifest.read_bytes() != canonical(image_manifest(path/'firmware.bin', path/'littlefs.bin')):
        raise ValueError('Paired manifest mismatch')
    if signature.stat().st_size != 256:
        raise ValueError('Unexpected RSA signature length')
    openssl = shutil.which('openssl')
    if not openssl:
        raise ValueError('OpenSSL is required')
    run_crypto(openssl, ['dgst', '-sha256', '-verify', public_key, '-signature', signature, manifest])
    app = session.checked_file(path/'firmware.bin', report['application'], 1044464)
    fs = session.checked_file(path/'littlefs.bin', report['littlefs'], 1024000)
    release = workspace/'release'
    rm, rs, envelope = (release/'release-manifest.bin', release/'release-signature.bin', release/'release-envelope.bin')
    expected = ota_manifest(app, authority['reserved_revision'], role=2)
    if rm.stat().st_size != len(expected) or rm.read_bytes() != expected or rs.stat().st_size != 256:
        raise ValueError('OTA manifest or signature size mismatch')
    run_crypto(openssl, ['dgst', '-sha256', '-verify', public_key, '-signature', rs, rm])
    if envelope.stat().st_size != len(expected)+256+len(app) or envelope.read_bytes() != expected+rs.read_bytes()+app:
        raise ValueError('OTA envelope mismatch')
    with zipfile.ZipFile(factory_zip) as z:
        vendor = z.read(FACTORY_NAME)
    summary.update(stage='8C.4' if expected_stage=='8C.3' else expected_stage, source_build_stage=expected_stage, release_revision=authority['reserved_revision'],
                   paired_signature='REVERIFIED', ota_signature='REVERIFIED', physical_write='BLOCKED')
    return summary, report, app, fs, vendor


def factory_check(host=FACTORY_HOST, fetch=http_request):
    addr = ipaddress.IPv4Address(host)
    if not any(addr in ipaddress.IPv4Network(net) for net in ('10.0.0.0/8','172.16.0.0/12','192.168.0.0/16')):
        raise ValueError('Expected local factory IPv4 address')
    version = object_json(fetch(str(addr), 80, '/v.json', 2048, factory=True))
    space = object_json(fetch(str(addr), 80, '/space.json', 2048, factory=True))
    if version.get('m') != 'SmallTV-Ultra' or version.get('v') != 'Ultra-V9.0.50':
        raise ValueError('Unexpected factory model or version')
    if (type(space.get('total')) is not int or space['total'] != FACTORY_FS_BYTES or
            type(space.get('free')) is not int or not 0 <= space['free'] <= space['total']):
        raise ValueError('Unexpected factory filesystem report')
    return {'status':'FACTORY_READ_ONLY_MATCH', 'model':version['m'], 'version':version['v'],
            'filesystem_total':space['total'], 'filesystem_free':space['free'],
            'actual_ota_capacity':'UNKNOWN', 'installation':'BLOCKED'}


def loader_status(fetch, expected_loader_bytes):
    raw = fetch('/status', 2048)
    object_json(raw)
    status = export.validate_status(raw)
    if (status['stage'] != '8C.3' or status['sketch_bytes'] != expected_loader_bytes or
            status.get('candidate_staging_fits') is not True or status.get('flash_mode') != 2 or
            status.get('installer_scope') != 'SESSION_COMPILE_ONLY'):
        raise ValueError('Loader identity/geometry check failed')
    return status


def verify_loader(fetch, key, report, app, fs):
    loader_status(fetch, report['loader']['bytes'])
    expected = {'admission':'PIN_MATCH_ONLY','installation':'BLOCKED'}
    for path, data in (('/verify', app), ('/verify-fs', fs)):
        if object_json(fetch(path, 2048, key, data)) != expected:
            raise ValueError('Loader pin mismatch')
    loader_status(fetch, report['loader']['bytes'])
    return {'status':'LOADER_PINS_MATCH_ONLY', 'installation':'BLOCKED'}


def backup_loader(fetch, key, report, app, fs, destination):
    verify_loader(fetch, key, report, app, fs)
    # Check exact candidate identity before each export pass.
    def checked_fetch(path, limit, key=None, body=None):
        if path == '/status':
            return json.dumps(loader_status(fetch, report['loader']['bytes'])).encode()
        return fetch(path, limit, key, body)
    digest = export.collect(destination, key, checked_fetch)
    # Keep export provenance local. No full backup or rollback claim.
    return {'status':'POST_LOADER_FS_COPIES_MATCH','sha256':digest, 'installation':'BLOCKED'}


def transmit_rehearsal(transport, mode, app, fs, backup, key, activate=False):
    if type(transport) is not RehearsalTransport:
        raise ValueError('Session transport is loopback only')
    count = 0
    for route, body in session.requests(mode, app, fs, backup):
        if transport.send(route, body, key) != {'session':'OK'}:
            raise ValueError('Session response rejected; stopped without retry')
        count += 1
    if activate:
        if transport.send('/install-activate', b'\x01', key) != {'session':'OK'}:
            raise ValueError('Activation outcome unknown; no retry')
        count += 1
    return count


class WorkspaceSelectionError(ValueError):
    pass


def resolve_workspace(path):
    if path is not None:
        return path
    matches = sorted(p for p in Path.home().glob('.geekdesk-8c3-*') if (p/'build-report.json').is_file())
    valid = []
    for p in matches:
        try:
            r = object_json((p/'build-report.json').read_bytes())
            if r.get('build_gate') == 'WIFI_ONLY_SESSION_BUILD_PASS':
                valid.append(p)
        except (OSError, ValueError):
            continue
    if len(valid) != 1:
        raise WorkspaceSelectionError('Specify --workspace; zero or multiple successful private builds found')
    return valid[0]


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('preflight','factory-check','rehearse','loader-check','backup'))
    p.add_argument('--workspace', type=Path)
    p.add_argument('--factory-zip', type=Path, required=True)
    p.add_argument('--public-key', type=Path, default=Path.home()/'.geekdesk-release-authority-v1/signing-public.pem')
    p.add_argument('--factory-ip', default=FACTORY_HOST)
    p.add_argument('--output', type=Path)
    p.add_argument('--read-post-loader', action='store_true')
    args = p.parse_args(argv)
    old = os.umask(0o077)
    try:
        summary, report, app, fs, vendor = artifacts(resolve_workspace(args.workspace), args.factory_zip, args.public_key)
        if args.action == 'factory-check':
            summary['factory'] = factory_check(args.factory_ip)
        elif args.action == 'rehearse':
            from wifi_rehearsal_server import rehearse
            summary['rehearsal'] = rehearse(app, fs, vendor)
        elif args.action in ('loader-check','backup'):
            if not args.read_post_loader or (args.action == 'backup' and args.output is None):
                raise ValueError('Explicit --read-post-loader and backup --output required')
            key = getpass.getpass('Private Loader admission key: ')
            if not KEY_PATTERN.fullmatch(key):
                raise ValueError('Invalid admission key')
            fetch = LoaderTransport().fetch
            summary['loader'] = (backup_loader(fetch, key, report, app, fs, args.output)
                                 if args.action == 'backup' else verify_loader(fetch, key, report, app, fs))
        summary['client_gate'] = 'HOST_CLIENT_PASS'
        print(json.dumps(summary, indent=2))
        return 0
    except WorkspaceSelectionError:
        print(json.dumps({'stage':'8C.4','client_gate':'BLOCKED','installation':'BLOCKED',
                          'reason':'SPECIFY_WORKSPACE'}, indent=2))
        return 2
    except (OSError, ValueError, KeyError, TypeError, RuntimeError, http.client.HTTPException, zipfile.BadZipFile) as exc:
        # Avoid printing private paths, keys, network bodies or raw tracebacks.
        print(json.dumps({'stage':'8C.4','client_gate':'BLOCKED','installation':'BLOCKED','error_type':type(exc).__name__}, indent=2))
        return 2
    finally:
        os.umask(old)


if __name__ == '__main__':
    sys.exit(main())
