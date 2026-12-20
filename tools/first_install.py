#!/usr/bin/env python3
"""8C.5 private Loader build and explicit Wi-Fi session client; no automatic factory OTA."""
import argparse
import getpass
import http.client
from html.parser import HTMLParser
import json
import os
from pathlib import Path
import shutil
import sys
import subprocess
import tempfile
import zipfile

import build_wifi_candidate as build
import build_wifi_qualification as qualification
from release_authority import reserve
import wifi_deployment_client as client
import prepare_wifi_session as session
import read_post_loader_fs as export
from factory_migration import audit, transition, FACTORY_FS_BYTES
from esp8266_image import verify_image
from signed_admission import private_write

STAGE = '8C.5'
RISK = 'I ACCEPT WIFI ONLY RISK'
ACTIVATE = 'ACTIVATE PREPARED IMAGE'
STAGE_CONFIRM = 'WRITE STAGING AND FILESYSTEM'


def unique_candidate(path):
    if path is not None:
        return path.resolve()
    found = []
    for p in Path.home().glob('.geekdesk-8c5-*'):
        try:
            if client.object_json((p/'build-report.json').read_bytes()).get('build_gate') == 'FIRST_INSTALL_BUILD_PASS':
                found.append(p)
        except (OSError, ValueError):
            pass
    if len(found) != 1:
        raise ValueError('Specify --candidate; zero or multiple first-install candidates')
    return found[0]


def identity(report):
    return {'revision': report['release_authority']['reserved_revision'],
            'authority': report['release_authority']['public_key_pem_sha256'],
            'app_sha256': report['application']['sha256'], 'fs_sha256': report['littlefs']['sha256']}


def loader_path(candidate):
    return candidate/'loader/.pio/build/loader_candidate/firmware.bin'


def build_candidate(factory_zip, public_key, pio):
    evidence = audit(factory_zip)
    pio = shutil.which(str(pio))
    openssl = shutil.which('openssl')
    result = {'stage': STAGE, 'build_gate':'BLOCKED_TOOLCHAIN', 'installation':'NOT_APPROVED',
              'device_write':'NOT_ATTEMPTED', 'factory_evidence':evidence}
    if not pio or not openssl or not build.toolchain_matches(os.path.abspath(pio)):
        return result
    with reserve(Path.home()/'.geekdesk-release-authority-v1',openssl) as authority:
        if session.sha(public_key.read_bytes()) != authority.fingerprint:
            raise ValueError('Release key mismatch')
        private=Path(tempfile.mkdtemp(prefix='.geekdesk-8c5-',dir=Path.home()))
        result=qualification.pipeline(build.ROOT,private,os.path.abspath(pio),os.path.abspath(openssl),
                                     recovery=True,ota_test=True,unified=True,release=authority,first_install=True)
        result.update(stage=STAGE,installation='NOT_APPROVED',flash_write_enabled=False,
                      factory_evidence=evidence,device_write='NOT_ATTEMPTED',factory_ota_capacity='UNKNOWN',
                      pre_loader_backup='NOT_AVAILABLE',independent_recovery='NOT_VERIFIED')
        if result.get('build_gate')=='RELEASE_AUTHORITY_BUILD_PASS':
            result['wireless_installer']=qualification.describe_candidate(result,private)
            plan=transition(evidence,result['loader']['bytes'],result['application']['bytes'],result['littlefs']['bytes'])
            plan.update(network_write_routes='PRIVATE_REQUEST_SCOPED_AFTER_BOOT',activation='PREPARED_SESSION_REQUIRED',pre_loader_backup='NOT_AVAILABLE_WIFI_ONLY')
            result['factory_transition']=plan
            ok=(result['wireless_installer']['qualification']=='CANDIDATE_STRUCTURE_ONLY' and plan['factory_loader_fit']=='ESTIMATE_FITS')
            result.update(build_gate='FIRST_INSTALL_BUILD_PASS' if ok else 'BLOCKED_IMAGE_QUALIFICATION',
                          source=identity(result),write_policy='PRIVATE_AUTHENTICATED_REQUEST_SCOPED',
                          recovery_ota_writer='SIGNED_FIRMWARE_ONLY_TARGET_COMPILE',normal_runtime_enabled=False)
            result['wireless_installer'].update(status='PRIVATE_WRITER_COMPILE_ONLY',network_write_routes='PRIVATE_REQUEST_SCOPED_AFTER_BOOT',
                                               activation='EXPLICIT_PREPARED_SESSION_ONLY',target_write='NOT_ATTEMPTED')
            result['ota_verification']['scope']='PRIVATE_RECOVERY_SIGNED_FIRMWARE_ONLY'
        private_write(private/'build-report.json',(json.dumps(result,indent=2)+'\n').encode())
        print('Private candidate (do not share): '+str(private),file=sys.stderr)
    return result


def check_candidate(candidate, report, app, fs, factory_zip):
    meta = client.object_json((candidate/'build-report.json').read_bytes())
    if (meta.get('stage') != STAGE or meta.get('build_gate') != 'FIRST_INSTALL_BUILD_PASS' or
            meta.get('source') != identity(report) or meta.get('write_policy') != 'PRIVATE_AUTHENTICATED_REQUEST_SCOPED' or
            meta.get('recovery_ota_writer') != 'SIGNED_FIRMWARE_ONLY_TARGET_COMPILE' or
            meta.get('ota_verification',{}).get('scope') != 'PRIVATE_RECOVERY_SIGNED_FIRMWARE_ONLY'):
        raise ValueError('First-install candidate does not match signed source')
    raw = session.checked_file(loader_path(candidate), meta['loader'], 307200)
    verify_image(raw)
    if raw[:4096] != app[:4096] or transition(audit(factory_zip), len(raw), len(app), len(fs))['factory_loader_fit'] != 'ESTIMATE_FITS':
        raise ValueError('First-install candidate changed')
    return meta


class FirmwareForm(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.valid = False
        self.firmware = False
    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag == 'form':
            self.valid = (a.get('method','').lower() == 'post' and a.get('action','') in ('','/update') and
                          a.get('enctype','').lower() == 'multipart/form-data')
        if tag == 'input' and self.valid and a.get('type','').lower() == 'file' and a.get('name') == 'firmware':
            self.firmware = True
    def handle_endtag(self, tag):
        if tag == 'form':
            self.valid = False


def factory_ready(host, fetch=client.http_request):
    result = client.factory_check(host,fetch)
    form = FirmwareForm()
    form.feed(fetch(host,80,'/update',8192,factory=True).decode('utf-8'))
    if not form.firmware:
        raise ValueError('Expected factory multipart firmware form missing')
    result.update(status='FACTORY_MATCH_LOADER_BUILD_ONLY', update_form='GET_FORM_MATCH',
                  first_ota='MANUAL_SEPARATE_DECISION',normal_runtime_enabled=False)
    return result


def status(fetch, meta):
    raw = client.object_json(fetch('/status', 2048))
    expected = {'stage': STAGE, 'installer_scope': 'PRIVATE_REQUEST_SCOPED', 'installation': 'NOT_APPROVED',
                'write_enabled': False, 'physical_flash_bytes': 4194304, 'configured_flash_bytes': 4194304,
                'flash_mode': 2, 'linker_matches_candidate': True, 'flash_config_ok': True,
                'candidate_staging_fits': True, 'factory_read_scope': 'POST_LOADER_CANDIDATE_FS_ONLY',
                'sketch_bytes': meta['loader']['bytes']}
    if any(type(raw.get(k)) is not type(v) or raw.get(k) != v for k,v in expected.items()):
        raise ValueError('Private Loader status or geometry mismatch')
    if (type(raw.get('chip_id')) is not int or not 0 < raw['chip_id'] <= 0xffffff or
            type(raw.get('free_heap_bytes')) is not int or raw['free_heap_bytes'] < 12000 or
            type(raw.get('factory_export_allowed')) is not bool or
            raw.get('session_phase') not in ('idle','receiving','staged','prepared','failed','activation_armed') or
            raw.get('session_mode') not in ('none','install','restore')):
        raise ValueError('Private Loader facts or heap rejected')
    return raw


def verify_pins(fetch, meta, app, fs, key):
    start = status(fetch, meta)
    for route, data in (('/verify',app),('/verify-fs',fs)):
        if client.object_json(fetch(route,2048,key,data)) != {'admission':'PIN_MATCH_ONLY','installation':'BLOCKED'}:
            raise ValueError('Target pin mismatch')
    end = status(fetch, meta)
    if end['chip_id'] != start['chip_id']:
        raise ValueError('Loader changed')
    return end


def bound_backup(destination, fetch, meta, app, fs, key):
    st = verify_pins(fetch, meta, app, fs, key)
    if st['session_phase'] != 'idle' or not st['factory_export_allowed']:
        raise ValueError('Backup allowed only before first session')
    def checked_fetch(route, limit, key=None, body=None):
        if route == '/status':
            current = status(fetch, meta)
            if current['chip_id'] != st['chip_id'] or current['session_phase'] != 'idle' or not current['factory_export_allowed']:
                raise ValueError('Loader changed during export')
            return json.dumps(current).encode()
        return fetch(route, limit, key, body)
    digest = export.collect(destination, key, checked_fetch, validate=client.object_json)
    checked_fetch('/status',2048)
    private_write(destination/'provenance.json', json.dumps({'chip_id':st['chip_id'], 'loader_sha256':meta['loader']['sha256'],
                  'source':meta['source'], 'sha256':digest},indent=2).encode())
    return {'status':'POST_LOADER_FS_COPIES_MATCH', 'sha256':digest, 'full_factory_backup':False}


def checked_backup(path, st, meta):
    old = session.backup_pair(path)
    expected = {'chip_id':st['chip_id'], 'loader_sha256':meta['loader']['sha256'], 'source':meta['source'], 'sha256':session.sha(old)}
    if client.object_json((path/'provenance.json').read_bytes()) != expected:
        raise ValueError('Backup provenance mismatch')
    return old


class PrivateSessionTransport:
    """Authenticated physical protocol, no factory upload, no automatic retry."""
    def send(self, route, body, key):
        if route not in client.SESSION_ROUTES:
            raise ValueError('Unexpected physical session route')
        return client.object_json(client.http_request(client.LOADER_HOST,80,route,2048,body,key,timeout=120))


def send_exact(transport, route, body, key):
    if transport.send(route, body, key) != {'session':'OK'}:
        raise ValueError('Session rejected; no automatic retry')


def durable_record(path, record):
    # Exclusive local record; flush before any following device mutation.
    fd = os.open(path, os.O_WRONLY|os.O_CREAT|os.O_EXCL, 0o600)
    with os.fdopen(fd,'wb') as out:
        out.write((json.dumps(record,indent=2)+'\n').encode())
        out.flush(); os.fsync(out.fileno())


def stage_session(transport, fetch, meta, app, fs, vendor, backup_dir, key, mode, confirm):
    if mode not in ('install','restore') or confirm != STAGE_CONFIRM:
        raise ValueError('Explicit staging confirmation required')
    st = verify_pins(fetch,meta,app,fs,key)
    old = checked_backup(backup_dir,st,meta)
    marker = backup_dir/'prepared.json'
    attempt = backup_dir/'write-attempted.json'
    if st['session_phase'] == 'activation_armed':
        raise ValueError('Activation already armed; no further session')
    # A pending marker must not survive an ambiguous or interrupted new attempt.
    if mode == 'install':
        if marker.exists() or attempt.exists() or st['session_phase'] != 'idle' or not st['factory_export_allowed']:
            raise ValueError('Install requires untouched Loader session')
    else:
        if marker.exists():
            marker.unlink()
        send_exact(transport,'/install-abort',b'\x01',key)
    if not attempt.exists():
        durable_record(attempt, {'source':meta['source'],'chip_id':st['chip_id'],'first_mode':mode})
    count = 0
    for route, body in session.requests(mode,app if mode=='install' else vendor,fs,old):
        send_exact(transport,route,body,key)
        count += 1
    after = status(fetch,meta)
    if after['chip_id'] != st['chip_id'] or after['session_phase'] != 'prepared' or after['session_mode'] != mode:
        raise ValueError('Prepared state not confirmed')
    record = {'mode':mode,'chip_id':st['chip_id'],'loader_sha256':meta['loader']['sha256'],
              'source':meta['source'],'backup_sha256':session.sha(old)}
    durable_record(marker,record)
    return {'status':'PREPARED_NOT_ACTIVATED','mode':mode,'requests':count,'activation':'NOT_SENT'}


def activate_session(transport, fetch, meta, backup_dir, key, confirm):
    if confirm != ACTIVATE:
        raise ValueError('Explicit activation confirmation required')
    st = status(fetch,meta)
    old = checked_backup(backup_dir,st,meta)
    marker = backup_dir/'prepared.json'
    pending = client.object_json(marker.read_bytes())
    if (not (backup_dir/'write-attempted.json').is_file() or pending != {'mode':st['session_mode'],'chip_id':st['chip_id'],'loader_sha256':meta['loader']['sha256'],
                    'source':meta['source'],'backup_sha256':session.sha(old)} or
            st['session_phase'] != 'prepared' or st['session_mode'] not in ('install','restore')):
        raise ValueError('No matching prepared session')
    # Consume before sending: lost ACK is ambiguous, never retry activation.
    attempted = backup_dir/'activation-attempted.json'
    if not attempted.exists():
        durable_record(attempted,pending)
    marker.unlink()
    send_exact(transport,'/install-activate',b'\x01',key)
    return {'status':'ACTIVATION_ACKNOWLEDGED_BOOT_UNVERIFIED','mode':st['session_mode']}


def recovery_check(meta, key):
    if not client.KEY_PATTERN.fullmatch(key):
        raise ValueError('Invalid Recovery key')
    conn=http.client.HTTPConnection(client.LOADER_HOST,80,timeout=10)
    try:
        conn.request('GET','/status',headers={'X-GeekDesk-Recovery':key,'Connection':'close'})
        response=conn.getresponse();lengths=response.headers.get_all('Content-Length',[])
        if (response.status!=200 or response.getheader('Content-Type')!='application/json' or
                response.getheader('Transfer-Encoding') is not None or response.getheader('Content-Encoding') is not None or
                len(lengths)!=1 or not lengths[0].isdigit() or not 0<int(lengths[0])<=2048):
            raise ValueError('Invalid Recovery response')
        raw=response.read(int(lengths[0]))
        if len(raw)!=int(lengths[0]):raise ValueError('Truncated Recovery response')
        st=client.object_json(raw)
        if (st.get('stage')!=STAGE or st.get('mode') not in ('UNIFIED_RECOVERY','SAFE_MODE') or
                st.get('ota_writer')!='SIGNED_FIRMWARE_ONLY' or st.get('ota_revision_floor')!=meta['source']['revision']):
            raise ValueError('Unexpected Recovery profile')
        return {'status':'RECOVERY_PROFILE_MATCH','boot_health':st.get('boot_health'),
                'rtc_ok':st.get('rtc_ok'),'mode':st['mode'],'ota_writer':st['ota_writer'],
                'ota_revision_floor':st['ota_revision_floor'],'normal_runtime_enabled':False}
    finally:conn.close()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action',choices=('build','factory-ready','loader-check','backup','install-stage','restore-stage','activate','recovery-check'))
    parser.add_argument('--factory-zip',required=True,type=Path)
    parser.add_argument('--candidate',type=Path)
    parser.add_argument('--public-key',type=Path,default=Path.home()/'.geekdesk-release-authority-v1/signing-public.pem')
    parser.add_argument('--pio',default=os.environ.get('PIO','pio'))
    parser.add_argument('--factory-ip',default=client.FACTORY_HOST)
    parser.add_argument('--backup-dir',type=Path)
    args = parser.parse_args(argv)
    old = os.umask(0o077)
    try:
        if args.action == 'build':
            result = build_candidate(args.factory_zip,args.public_key,args.pio)
            print(json.dumps(result,indent=2))
            return 0 if result['build_gate']=='FIRST_INSTALL_BUILD_PASS' else 2
        candidate = unique_candidate(args.candidate)
        _, report, app, fs, vendor = client.artifacts(candidate,args.factory_zip,args.public_key,expected_stage=STAGE)
        meta = check_candidate(candidate,report,app,fs,args.factory_zip)
        if args.action == 'factory-ready':
            result = factory_ready(args.factory_ip)
            result['loader_bytes'] = meta['loader']['bytes']
        elif args.action == 'recovery-check':
            result=recovery_check(meta,getpass.getpass('Private Unified Recovery auth key: '))
        else:
            if args.action != 'loader-check' and args.backup_dir is None:
                raise ValueError('Explicit private --backup-dir required')
            key = getpass.getpass('Private 8C.5 Loader admission key: ')
            if not client.KEY_PATTERN.fullmatch(key):
                raise ValueError('Invalid key')
            fetch = client.LoaderTransport().fetch
            if args.action == 'loader-check':
                result = {'status':'LOADER_GEOMETRY_AND_PINS_MATCH','facts':verify_pins(fetch,meta,app,fs,key)}
            elif args.action == 'backup':
                result = bound_backup(args.backup_dir,fetch,meta,app,fs,key)
            else:
                if input('Type '+RISK+': ') != RISK:
                    raise ValueError('Wi-Fi-only risk not accepted')
                transport = PrivateSessionTransport()
                if args.action == 'activate':
                    result = activate_session(transport,fetch,meta,args.backup_dir,key,input('Type '+ACTIVATE+': '))
                else:
                    mode = 'install' if args.action == 'install-stage' else 'restore'
                    result = stage_session(transport,fetch,meta,app,fs,vendor,args.backup_dir,key,mode,input('Type '+STAGE_CONFIRM+': '))
        print(json.dumps({'stage':STAGE,**result},indent=2))
        return 0
    except (OSError, ValueError, KeyError, TypeError, RuntimeError, http.client.HTTPException, zipfile.BadZipFile, EOFError, subprocess.SubprocessError) as exc:
        print(json.dumps({'stage':STAGE,'status':'STOPPED_NO_AUTOMATIC_RETRY','error_type':type(exc).__name__,
                          'device_outcome':'UNKNOWN_IF_WRITE_OR_ACTIVATION_WAS_SENT'},indent=2))
        return 2
    finally:
        os.umask(old)


if __name__ == '__main__':
    sys.exit(main())
