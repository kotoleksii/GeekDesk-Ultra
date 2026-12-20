#!/usr/bin/env python3
"""Offline validation and request rehearsal; no network operations or upload."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

from factory_migration import audit, transition, FACTORY_NAME, FACTORY_FS_BYTES
from esp8266_image import verify_image

BLOCK = 4096


def sha(data):
    return hashlib.sha256(data).hexdigest()


def checked_file(path, meta, limit):
    if type(meta.get('bytes')) is not int or not 0 < meta['bytes'] <= limit:
        raise ValueError('Invalid image size')
    with path.open('rb') as f:
        data = f.read(limit + 1)
    if len(data) != meta['bytes'] or sha(data) != meta.get('sha256'):
        raise ValueError('Image changed after build')
    return data


def backup_pair(path):
    with (path/'report.json').open() as f:
        report=json.load(f)
    if (report.get('status')!='POST_LOADER_FS_COPIES_MATCH' or
            report.get('full_factory_backup') is not False or report.get('bytes')!=FACTORY_FS_BYTES):
        raise ValueError('Not a complete post-Loader export')
    meta={'bytes': FACTORY_FS_BYTES, 'sha256': report.get('sha256')}
    a=checked_file(path/'post-loader-fs-a.bin',meta,FACTORY_FS_BYTES)
    b=checked_file(path/'post-loader-fs-b.bin',meta,FACTORY_FS_BYTES)
    if a!=b:
        raise ValueError('Copies differ')
    return a


def blocks(data):
    for offset in range(0,len(data),BLOCK):
        yield '/install-block',struct.pack('<I',offset)+data[offset:offset+BLOCK]


def requests(mode, app, fs, backup):
    """Generate protocol requests for offline replay only; activation separate."""
    if mode not in ('install','restore') or len(backup)!=FACTORY_FS_BYTES:
        raise ValueError('Invalid session')
    yield ('/install-begin' if mode=='install' else '/restore-begin'),hashlib.sha256(backup).digest()
    yield from blocks(app)
    yield from blocks(fs if mode=='install' else backup)
    yield '/install-prepare',b'\x01'


def prepare(workspace, factory_zip, backup=None, expected_stage="8C.3"):
    factory=audit(factory_zip)
    report=json.loads((workspace/'build-report.json').read_text())
    gates={'8C.3':'WIFI_ONLY_SESSION_BUILD_PASS','8C.5':'FIRST_INSTALL_BUILD_PASS'}
    if expected_stage not in gates or report.get('stage')!=expected_stage or report.get('build_gate')!=gates[expected_stage] or report.get('flash_write_enabled') is not False:
        raise ValueError('Unexpected candidate build policy')
    path=workspace/'application/.pio/build/ultra_candidate'
    app=checked_file(path/'firmware.bin',report['application'],1044464)
    fs=checked_file(path/'littlefs.bin',report['littlefs'],1024000)
    loader=checked_file(workspace/'loader/.pio/build/loader_candidate/firmware.bin',report['loader'],307200)
    with zipfile.ZipFile(factory_zip) as z:
        vendor=z.read(FACTORY_NAME)
    verify_image(app); verify_image(loader); verify_image(vendor)
    if app[:4096]!=loader[:4096] or len(fs)!=1024000 or factory['sha256']!=sha(vendor):
        raise ValueError('Image structure mismatch')
    for name,data in [('application',app),('littlefs',fs)]:
        pin=report['admission'] if name=='application' else report['admission']['littlefs']
        if pin.get('sha256')!=sha(data) or pin.get('bytes')!=len(data):
            raise ValueError('Admission mismatch')
    plan=transition(factory,len(loader),len(app),len(fs))
    if plan['factory_loader_fit']!='ESTIMATE_FITS':
        raise ValueError('Loader exceeds estimated factory OTA capacity')
    result={'status':'OFFLINE_ARTIFACTS_VERIFIED','installation':'BLOCKED',
            'loader_bytes':len(loader),'app_bytes':len(app),'littlefs_bytes':len(fs),
            'factory_bytes':len(vendor),'factory_ota_estimate_bytes':factory['factory_ota_estimate_bytes'],
            'backup':'NOT_AVAILABLE','activation':'NOT_SENT'}
    if backup is not None:
        old=backup_pair(backup)
        result['backup']='POST_LOADER_COPIES_MATCH'
        result['install_requests']=sum(1 for _ in requests('install',app,fs,old))
        result['restore_requests']=sum(1 for _ in requests('restore',vendor,b'',old))
    return result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--workspace',type=Path,required=True)
    p.add_argument('--factory-zip',type=Path,required=True)
    p.add_argument('--backup',type=Path)
    args=p.parse_args()
    try:
        print(json.dumps(prepare(args.workspace,args.factory_zip,args.backup),indent=2))
    except (OSError,ValueError,KeyError,TypeError,zipfile.BadZipFile):
        print(json.dumps({'status':'BLOCKED_ARTIFACT_CHECK','installation':'BLOCKED'}));return 2
    return 0


if __name__=='__main__':
    raise SystemExit(main())
