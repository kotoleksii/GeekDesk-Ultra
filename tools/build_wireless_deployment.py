#!/usr/bin/env python3
"""8C.2 build-only migration audit; never communicates with hardware."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

import build_wifi_qualification as q
import factory_migration as f


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--factory-zip', required=True, type=Path)
    parser.add_argument('--pio', default=os.environ.get('PIO', 'pio'))
    args = parser.parse_args(argv)
    report = {'stage': '8C.2', 'build_gate': 'BLOCKED_FACTORY_EVIDENCE',
              'installation': 'BLOCKED', 'flash_write_enabled': False}
    try:
        factory = f.audit(args.factory_zip)
        report['factory_evidence'] = factory
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile):
        print(json.dumps(report, indent=2)); return 2
    report['build_gate'] = 'BLOCKED_TOOLCHAIN'
    pio, openssl = shutil.which(os.path.expanduser(args.pio)), shutil.which('openssl')
    if not pio or not openssl or not q.build.toolchain_matches(os.path.abspath(pio)):
        print(json.dumps(report, indent=2)); return 2
    old = os.umask(0o077); private = None
    try:
        with q.reserve(Path.home()/'.geekdesk-release-authority-v1', openssl) as release:
            private = Path(tempfile.mkdtemp(prefix='.geekdesk-8c2-', dir=Path.home()))
            report = q.pipeline(q.build.ROOT, private, os.path.abspath(pio), os.path.abspath(openssl),
                                recovery=True, ota_test=True, unified=True, release=release)
            report.update(stage='8C.2', factory_evidence=factory, installation='BLOCKED', flash_write_enabled=False)
            if report['build_gate'] == 'RELEASE_AUTHORITY_BUILD_PASS':
                report['wireless_installer'] = q.describe_candidate(report, private)
                transition = f.transition(factory, report['loader']['bytes'], report['application']['bytes'], report['littlefs']['bytes'])
                report['factory_transition'] = transition
                ok = (report['wireless_installer']['qualification'] == 'CANDIDATE_STRUCTURE_ONLY' and
                      transition['factory_loader_fit'] == 'ESTIMATE_FITS')
                report['build_gate'] = 'WIRELESS_DEPLOYMENT_BUILD_PASS' if ok else 'BLOCKED_MIGRATION_QUALIFICATION'
        (private/'build-report.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
        report['build_gate'] = 'BLOCKED_AUTHORITY_OR_LOCAL_ERROR'
    finally:
        os.umask(old)
    print(json.dumps(report, indent=2))
    if private is not None:
        print('Private build directory (do not share): '+str(private), file=sys.stderr)
    return 0 if report['build_gate'] == 'WIRELESS_DEPLOYMENT_BUILD_PASS' else 2


if __name__ == '__main__':
    sys.exit(main())
