#!/usr/bin/env python3
"""Private build-only Unified runtime candidate; no access to device or upload targets."""
import argparse
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
import build_wifi_candidate as build
from build_wifi_admission import pipeline


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pio', default=os.environ.get('PIO', 'pio'))
    args = parser.parse_args()
    pio = shutil.which(os.path.expanduser(args.pio))
    openssl = shutil.which('openssl')
    if not pio or not build.toolchain_matches(os.path.abspath(pio)) or not openssl:
        print(json.dumps({'stage':'8A.W5.1','build_gate':'BLOCKED_TOOLCHAIN','installation':'BLOCKED'}))
        return 2
    old = os.umask(0o077)
    try:
        private = Path(tempfile.mkdtemp(prefix='.geekdesk-w51-', dir=Path.home()))
        report = pipeline(build.ROOT, private, os.path.abspath(pio), os.path.abspath(openssl), recovery=True, ota_test=True, unified=True)
        rendered = json.dumps(report, indent=2)
        (private / 'build-report.json').write_text(rendered+'\n',encoding='utf-8')
        print(rendered)
        print('Private build directory (do not share): '+str(private),file=sys.stderr)
        return 0 if report['build_gate']=='UNIFIED_BUILD_PASS' else 2
    finally:
        os.umask(old)

if __name__ == '__main__':
    sys.exit(main())
