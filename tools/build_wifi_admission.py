#!/usr/bin/env python3
"""Build-only W3.4: application and LittleFS, locally signed pair, then dry-run loader."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import build_wifi_candidate as build
from signed_admission import create_local_pin

STAGE = '8A.W3.4'
FS_CAPACITY = 1024000


def inspect_fs(path):
    # build_main has already run the allowlisted mklittlefs readback.
    if not path.is_file() or path.stat().st_size != FS_CAPACITY:
        return {'status': 'SIZE_OR_FILE_REJECTED'}
    data = path.read_bytes()
    if len(data) != FS_CAPACITY:
        return {'status': 'SIZE_OR_FILE_REJECTED'}
    return {'status': 'BUILD_READBACK_REPORTED', 'bytes': len(data),
            'sha256': hashlib.sha256(data).hexdigest(), 'wireless_deployment': 'BLOCKED'}


def pipeline(root, private, pio, openssl, recovery=False, ota_test=False, unified=False, release=None, first_install=False):
    report = {'stage': STAGE, 'installation': 'BLOCKED', 'flash_write_enabled': False,
              'application': {'status': 'NOT_RUN'}, 'littlefs': {'status': 'NOT_RUN'},
              'admission': {'status': 'NOT_RUN'}, 'loader': {'status': 'NOT_RUN'}, 'build_gate': 'BLOCKED'}
    try:
        if first_install and release is None:
            raise ValueError('First-install profile requires the persistent release authority')
        if release is not None and not (unified and recovery and ota_test):
            raise ValueError("Release authority requires Unified")
        if unified and not (recovery and ota_test):
            raise ValueError("Unified requires private OTA test profile")
        if ota_test and not recovery:
            raise ValueError('OTA test requires Recovery')
        if recovery:
            report['stage'] = '8A.W5.1' if unified else '8A.W4.4' if ota_test else '8A.W4.3'
            report['recovery_profile'] = 'PRIVATE_RAM_ONLY_BOOT_HEALTH'
            report['application_role'] = 'UNIFIED_HARDWARE_GATED' if unified else 'RECOVERY_ONLY'
            if unified:
                report['recovery_profile'] = 'PRIVATE_UNIFIED_BOOT_HEALTH'
                report['normal_runtime_enabled'] = False
                report['fallback_scope'] = 'BOOT_ONLY'
                report['target_runtime_verification'] = 'NOT_RUN'
            if release is not None:
                report['stage'] = '8A.W5.2'
                report['release_authority'] = {'status': 'LOCAL_PERSISTENT', 'public_key_pem_sha256': release.fingerprint, 'reserved_revision': release.revision, 'revision_policy': 'EMBEDDED_FLOOR_ONLY'}
            report['persistent_provisioning'] = 'HOST_TRANSACTION_ONLY_TARGET_READ_ONLY'
            report['normal_application'] = build.build_main(root, private, pio, profile_dir='normal-application')
            report['normal_application']['role'] = 'PUBLIC_HARDWARE_GATED'
            if report['normal_application']['status'] != 'BASIC_CHECK_ONLY':
                return report
            if ota_test:
                from ota_verify import create_authority
                report['ota_verification'] = {'status': 'NOT_RUN'}
                authority = private / ('release' if release is not None else 'ota-test-authority')
                if release is not None:
                    if first_install:
                        release.prepare(authority,writable=True)
                    else:
                        release.prepare(authority)
                    fingerprint = release.fingerprint
                else:
                    fingerprint = create_authority(authority, openssl)
                report['application'] = build.build_main(root, private, pio, recovery=True, ota_header=authority / 'OtaLocal.h', **({'unified': True} if unified else {}))
            else:
                report['application'] = build.build_main(root, private, pio, recovery=True)
        else:
            report['application'] = build.build_main(root, private, pio)
        if report['application']['status'] != 'BASIC_CHECK_ONLY':
            return report
        path = private / 'application/.pio/build/ultra_candidate'
        if ota_test:
            from ota_verify import create_fixture
            report['ota_verification'] = release.sign(path / 'firmware.bin', authority) if release is not None else create_fixture(path / 'firmware.bin', authority, openssl, role=2 if unified else 1)
            report['ota_verification']['public_key_pem_sha256'] = fingerprint
            if report['ota_verification']['image_sha256'] != report['application']['sha256']:
                report['ota_verification']['status'] = 'IMAGE_CHANGED'
                return report
        report['littlefs'] = inspect_fs(path / 'littlefs.bin')
        if report['littlefs']['status'] != 'BUILD_READBACK_REPORTED':
            return report
        directory = private / 'admission'
        report['admission'] = release.pin(path / 'firmware.bin', directory, path / 'littlefs.bin') if release is not None else create_local_pin(path / 'firmware.bin', directory, openssl, path / 'littlefs.bin')
        if any(report['admission'][field] != report['application'][field] for field in ('bytes', 'sha256')):
            report['admission']['status'] = 'IMAGE_CHANGED'
            return report
        if any(report['admission']['littlefs'][field] != report['littlefs'][field] for field in ('bytes', 'sha256')):
            report['admission']['status'] = 'FILESYSTEM_CHANGED'
            return report
        report['loader'] = (build.build_loader(root, private, pio, directory / 'loader_image_pin.h', first_install=True)
                            if first_install else build.build_loader(root, private, pio, directory / 'loader_image_pin.h'))
        if report['loader']['status'] == 'BASIC_CHECK_ONLY':
            report['build_gate'] = 'RELEASE_AUTHORITY_BUILD_PASS' if release is not None else 'UNIFIED_BUILD_PASS' if unified else 'OTA_VERIFY_BUILD_PASS' if ota_test else 'PROVISIONING_BUILD_PASS' if recovery else 'DEPLOYMENT_DRY_RUN_BUILD_PASS'
    except (OSError, ValueError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
        report['build_gate'] = 'BLOCKED_LOCAL_ERROR'
    finally:
        if ota_test and recovery:
            secret = private / 'ota-test-authority/signing-private.pem'
            if secret.exists():
                secret.unlink()
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pio', default=os.environ.get('PIO', 'pio'))
    args = parser.parse_args(argv)
    pio = shutil.which(os.path.expanduser(args.pio))
    openssl = shutil.which('openssl')
    if not pio or not build.toolchain_matches(os.path.abspath(pio)) or not openssl:
        print(json.dumps({'stage': STAGE, 'build_gate': 'BLOCKED_TOOLCHAIN', 'installation': 'BLOCKED'}))
        return 2
    old_umask = os.umask(0o077)
    try:
        private = Path(tempfile.mkdtemp(prefix='.geekdesk-w34-', dir=Path.home()))
        report = pipeline(build.ROOT, private, os.path.abspath(pio), os.path.abspath(openssl))
        rendered = json.dumps(report, indent=2)
        (private / 'build-report.json').write_text(rendered + '\n', encoding='utf-8')
        print(rendered)
        print('Private build directory (do not share): ' + str(private), file=sys.stderr)
        return 0 if report['build_gate'] == 'DEPLOYMENT_DRY_RUN_BUILD_PASS' else 2
    finally:
        os.umask(old_umask)


if __name__ == '__main__':
    sys.exit(main())
