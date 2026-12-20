#!/usr/bin/env python3
"""Build-only W5.3 installer core with the existing local release authority."""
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
from build_wifi_admission import pipeline
from release_authority import reserve
from deployment_sim import plan, rounded, FS_BYTES, FS_START, FS_END

STAGE='8A.W5.3'


def header(path, expected, budget):
    # Revalidate the exact binary named by the pipeline, not just its first byte.
    if not path.is_file() or not 8 <= path.stat().st_size <= budget:
        raise ValueError('Missing or oversized image')
    data=path.read_bytes()
    if len(data)!=expected['bytes'] or hashlib.sha256(data).hexdigest()!=expected['sha256'] or data[0]!=0xe9:
        raise ValueError('Image changed after build')
    return {'flash_mode_code':data[2], 'flash_size_code':data[3]>>4, 'flash_frequency_code':data[3]&15}


def describe_candidate(report, private):
    app=report['application']; loader=report['loader']; fs=report['littlefs']
    a=header(private/'application/.pio/build/ultra_candidate/firmware.bin',app,build.APP_BUILD_BUDGET)
    l=header(private/'loader/.pio/build/loader_candidate/firmware.bin',loader,build.LOADER_BUDGET)
    path=private/'application/.pio/build/ultra_candidate/littlefs.bin'
    if not path.is_file() or path.stat().st_size!=FS_BYTES or fs['bytes']!=FS_BYTES or hashlib.sha256(path.read_bytes()).hexdigest()!=fs['sha256']:
        raise ValueError('Filesystem changed after build')
    # This budget is calculated from candidate linker geometry, not factory free space.
    p=plan(loader['bytes'],app['bytes'],fs['bytes'],FS_START-rounded(loader['bytes']))
    if p.app_start<rounded(app['bytes']):
        raise ValueError('Activation range overlaps source')
    # Require matching header mode/size/frequency before a future qualified path.
    # Code 4 is 4 MiB in ESP8266 image headers; no physical inference is made.
    match=a==l and a['flash_mode_code'] in (0,1,2,3) and a['flash_size_code']==4 and a['flash_frequency_code'] in (0,1,2,15)
    return {'status':'COMPILE_ONLY', 'header_check':'MATCH_ONLY' if match else 'BLOCKED_HEADER_MISMATCH_OR_UNSUPPORTED',
            'application_header':a,'loader_header':l,
            'geometry':'CANDIDATE_4M1M_ONLY','loader_end':p.loader_end,
            'firmware_stage':[p.app_start,FS_START],'littlefs_stage':[p.fs_stage,p.app_start],
            'littlefs_target':[FS_START,FS_END], 'activation':'PROPOSAL_ONLY',
            'target_write':'BLOCKED','target_runtime_verification':'NOT_RUN'}


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pio',default=os.environ.get('PIO','pio'))
    args=parser.parse_args(argv)
    report={'stage':STAGE,'build_gate':'BLOCKED_TOOLCHAIN','installation':'BLOCKED','flash_write_enabled':False}
    pio,openssl=shutil.which(os.path.expanduser(args.pio)),shutil.which('openssl')
    if not pio or not openssl or not build.toolchain_matches(os.path.abspath(pio)):
        print(json.dumps(report));return 2
    old=os.umask(0o077); private=None
    try:
        with reserve(Path.home()/'.geekdesk-release-authority-v1',openssl) as release:
            private=Path(tempfile.mkdtemp(prefix='.geekdesk-w53-',dir=Path.home()))
            report=pipeline(build.ROOT,private,os.path.abspath(pio),os.path.abspath(openssl),recovery=True,ota_test=True,unified=True,release=release)
            report['stage']=STAGE
            if report['build_gate']=='RELEASE_AUTHORITY_BUILD_PASS':
                report['wireless_installer']=describe_candidate(report,private)
                report['build_gate']='INSTALLER_CORE_BUILD_PASS'
        (private/'build-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    except (OSError,ValueError,KeyError,subprocess.TimeoutExpired,subprocess.CalledProcessError):
        report.update(build_gate='BLOCKED_AUTHORITY_OR_LOCAL_ERROR')
    finally:
        os.umask(old)
    print(json.dumps(report,indent=2))
    if private is not None:
        print('Private build directory (do not share): '+str(private),file=sys.stderr)
    return 0 if report['build_gate']=='INSTALLER_CORE_BUILD_PASS' else 2


if __name__=='__main__':
    sys.exit(main())
