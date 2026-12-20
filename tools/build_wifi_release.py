#!/usr/bin/env python3
"""Build-only Unified candidate with an explicitly initialized local release authority."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import build_wifi_candidate as build
from build_wifi_admission import pipeline
from release_authority import initialize, reserve


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pio', default=os.environ.get('PIO','pio'))
    parser.add_argument('--init-authority', action='store_true', help='First use only; never replaces an existing authority')
    args = parser.parse_args(argv)
    report = {'stage':'8A.W5.2','build_gate':'BLOCKED_TOOLCHAIN','installation':'BLOCKED','flash_write_enabled':False}
    pio, openssl = shutil.which(os.path.expanduser(args.pio)), shutil.which('openssl')
    if not pio or not openssl or not build.toolchain_matches(os.path.abspath(pio)):
        print(json.dumps(report)); return 2
    old = os.umask(0o077)
    private = None
    try:
        directory = Path.home()/'.geekdesk-release-authority-v1'
        if args.init_authority:
            initialize(directory, openssl)
        with reserve(directory, openssl) as release:
            private = Path(tempfile.mkdtemp(prefix='.geekdesk-w52-',dir=Path.home()))
            report = pipeline(build.ROOT, private, os.path.abspath(pio), os.path.abspath(openssl), recovery=True, ota_test=True, unified=True, release=release)
        (private/'build-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    except (OSError, ValueError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
        # Never print paths, credentials or crypto diagnostic output in the shared report.
        report.update(build_gate='BLOCKED_AUTHORITY_OR_LOCAL_ERROR')
    finally:
        os.umask(old)
    print(json.dumps(report,indent=2))
    if private is not None:
        print('Private build directory (do not share): '+str(private),file=sys.stderr)
    return 0 if report['build_gate']=='RELEASE_AUTHORITY_BUILD_PASS' else 2


if __name__ == '__main__':
    sys.exit(main())
