#!/usr/bin/env python3
"""Build-only W5.4 structural qualification with the existing local release authority."""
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

STAGE='8A.W5.4'
from esp8266_image import verify_image, APP_OFFSET


def describe_candidate(report, private):
    from build_wifi_installation import describe_candidate as previous
    result=previous(report, private)
    images={
        'application':private/'application/.pio/build/ultra_candidate/firmware.bin',
        'normal_application':private/'normal-application/.pio/build/ultra_candidate/firmware.bin',
        'loader':private/'loader/.pio/build/loader_candidate/firmware.bin',
    }
    result['image_structure']={}
    boot_digests={}
    for role,path in images.items():
        budget=build.LOADER_BUDGET if role=='loader' else build.APP_BUILD_BUDGET
        try:
            raw=path.read_bytes()
            expected=report[role]
            if not 8<=len(raw)<=budget or len(raw)!=expected['bytes'] or hashlib.sha256(raw).hexdigest()!=expected['sha256']:
                raise ValueError('Image changed after build')
            result['image_structure'][role]=verify_image(raw)
            boot_digests[role]=hashlib.sha256(raw[:APP_OFFSET]).hexdigest()
        except ValueError as err:
            result['image_structure'][role]={'status':'BLOCKED_STRUCTURE', 'reason':str(err)}
        except (OSError, KeyError):
            result['image_structure'][role]={'status':'BLOCKED_STRUCTURE', 'reason':'Missing local build evidence'}
    result['eboot_sector_check']='MATCH_ONLY' if len(boot_digests)==3 and len(set(boot_digests.values()))==1 else 'BLOCKED_EBOOT_MISMATCH_OR_UNVERIFIED'
    result['qualification']='CANDIDATE_STRUCTURE_ONLY' if (result['header_check']=='MATCH_ONLY' and result['eboot_sector_check']=='MATCH_ONLY' and all(v['status']=='STRUCTURE_CHECK_PASS' for v in result['image_structure'].values())) else 'BLOCKED_IMAGE_STRUCTURE_OR_HEADER'
    result['physical_geometry']='NOT_VERIFIED'
    result['factory_ota_capacity']='UNKNOWN'
    result['independent_recovery']='NOT_VERIFIED'
    result['network_write_routes']='DISABLED'
    return result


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
            private=Path(tempfile.mkdtemp(prefix='.geekdesk-w54-',dir=Path.home()))
            report=pipeline(build.ROOT,private,os.path.abspath(pio),os.path.abspath(openssl),recovery=True,ota_test=True,unified=True,release=release)
            report['stage']=STAGE
            if report['build_gate']=='RELEASE_AUTHORITY_BUILD_PASS':
                report['wireless_installer']=describe_candidate(report,private)
                report['build_gate']='QUALIFICATION_BUILD_PASS' if report['wireless_installer']['qualification']=='CANDIDATE_STRUCTURE_ONLY' else 'BLOCKED_IMAGE_QUALIFICATION'
        (private/'build-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    except (OSError,ValueError,KeyError,subprocess.TimeoutExpired,subprocess.CalledProcessError):
        report.update(build_gate='BLOCKED_AUTHORITY_OR_LOCAL_ERROR')
    finally:
        os.umask(old)
    print(json.dumps(report,indent=2))
    if private is not None:
        print('Private build directory (do not share): '+str(private),file=sys.stderr)
    return 0 if report['build_gate']=='QUALIFICATION_BUILD_PASS' else 2


if __name__=='__main__':
    sys.exit(main())
