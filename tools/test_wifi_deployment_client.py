import hashlib
import json
from pathlib import Path
import shutil
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import wifi_deployment_client as c
import wifi_rehearsal_server as server
import prepare_wifi_session as s
from test_esp8266_image import fixture
from factory_migration import FACTORY_FS_BYTES, FACTORY_NAME
from signed_admission import canonical, image_manifest, run_crypto
from ota_verify import manifest

KEY='a'*32


class ClientTests(unittest.TestCase):
    def test_no_physical_writes(self):
        with patch.object(c,'http_request') as request:
            for route in c.SESSION_ROUTES|{'/update','/format'}:
                with self.assertRaises(ValueError): c.LoaderTransport().fetch(route,2048,KEY,b'x')
            request.assert_not_called()
        with self.assertRaises(ValueError): c.LoaderTransport('127.0.0.1')
        with self.assertRaises(ValueError): c.transmit_rehearsal(c.LoaderTransport(),'install',b'x',b'y',b'z',KEY)

    def test_factory_get_only(self):
        def fetch(host,port,path,limit,**kwargs):
            self.assertEqual((host,port),('192.168.0.122',80))
            self.assertEqual(kwargs,{'factory':True})
            return json.dumps({'m':'SmallTV-Ultra','v':'Ultra-V9.0.50'} if path=='/v.json' else {'total':FACTORY_FS_BYTES,'free':1244684}).encode()
        self.assertEqual(c.factory_check(fetch=fetch)['status'],'FACTORY_READ_ONLY_MATCH')
        with self.assertRaises(ValueError): c.factory_check('8.8.8.8',fetch)
        with self.assertRaises(ValueError): c.factory_check(fetch=lambda *a,**k:b'{}')

    def test_duplicate_json(self):
        for bad in (b'{"a":1,"a":2}',b'[]',b'null'):
            with self.assertRaises(ValueError): c.object_json(bad)

    def status(self):
        return {'stage':'8C.3','installation':'BLOCKED','write_enabled':False,
                'physical_flash_bytes':4194304,'configured_flash_bytes':4194304,
                'linker_matches_candidate':True,'factory_read_scope':'POST_LOADER_CANDIDATE_FS_ONLY',
                'sketch_bytes':290608,'candidate_staging_fits':True,'flash_mode':2,'installer_scope':'SESSION_COMPILE_ONLY'}

    def test_loader_identity(self):
        for field, value in [('stage','8C.2'),('sketch_bytes',290000),('flash_mode',3),('candidate_staging_fits',False),('write_enabled',True)]:
            state=self.status();state[field]=value
            with self.assertRaises(ValueError): c.loader_status(lambda *a:json.dumps(state).encode(),290608)
        self.assertEqual(c.loader_status(lambda *a:json.dumps(self.status()).encode(),290608),self.status())

    def test_verify_pins(self):
        paths=[]
        def fetch(path,size,key=None,body=None):
            paths.append(path)
            if path=='/status':return json.dumps(self.status()).encode()
            self.assertEqual(key,KEY)
            self.assertEqual(body,b'app' if path=='/verify' else b'fs')
            return b'{"admission":"PIN_MATCH_ONLY","installation":"BLOCKED"}'
        report={'loader':{'bytes':290608}}
        self.assertEqual(c.verify_loader(fetch,KEY,report,b'app',b'fs')['status'],'LOADER_PINS_MATCH_ONLY')
        self.assertEqual(paths,['/status','/verify','/verify-fs','/status'])
        def bad(path,*a):return fetch(path,*a) if path=='/status' else b'{"admission":"REJECTED"}'
        with self.assertRaises(ValueError): c.verify_loader(bad,KEY,report,b'app',b'fs')

    def test_loopback_both_modes(self):
        app=b'a'*623520;fs=b'f'*1024000;vendor=b'v'*505200
        result=server.rehearse(app,fs,vendor)
        self.assertEqual(result['install']['requests'],(len(app)+4095)//4096+250+3)
        self.assertEqual(result['restore']['requests'],(len(vendor)+4095)//4096+(FACTORY_FS_BYTES+4095)//4096+3)
        self.assertEqual(result['restore']['activation'],'SIMULATED_ONLY')

    def test_wrong_key_and_offsets(self):
        backup=b'b'*FACTORY_FS_BYTES
        for case in ('key','offset','early','digest'):
            peer=server.Peer(b'app',b'fs',b'vendor',backup,KEY)
            with server.server(peer) as transport:
                begin=hashlib.sha256(backup).digest()
                if case=='key':
                    with self.assertRaises(ValueError): transport.send('/install-begin',begin,'b'*32)
                    self.assertEqual(peer.calls,0);continue
                if case=='digest':
                    with self.assertRaises(ValueError): transport.send('/install-begin',bytes(32),KEY)
                    continue
                transport.send('/install-begin',begin,KEY)
                with self.assertRaises(ValueError): transport.send('/install-activate' if case=='early' else '/install-block',b'\x01' if case=='early' else struct.pack('<I',1)+b'app',KEY)
                self.assertEqual(peer.phase,'failed')

    def test_fail_stop_no_retry(self):
        backup=b'b'*FACTORY_FS_BYTES
        peer=server.Peer(b'expected',b'fs',b'vendor',backup,KEY)
        with server.server(peer) as transport:
            with self.assertRaises(ValueError): c.transmit_rehearsal(transport,'install',b'wrong',b'fs',backup,KEY,True)
        self.assertEqual(peer.calls,2)
        self.assertEqual(peer.phase,'failed')

    def test_network_failure_no_retry(self):
        with patch.object(c,'http_request',side_effect=OSError('disconnect')) as send:
            with self.assertRaises(OSError): c.transmit_rehearsal(c.RehearsalTransport(12345),'restore',b'a',b'b',b'c'*FACTORY_FS_BYTES,KEY,True)
            send.assert_called_once()

    @unittest.skipUnless(shutil.which('openssl'),'OpenSSL required')
    def test_signature_revalidation(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d); path=root/'application/.pio/build/ultra_candidate';path.mkdir(parents=True)
            app=bytes(fixture(256));fs=b'f'*1024000;vendor=bytes(fixture(64))
            (path/'firmware.bin').write_bytes(app);(path/'littlefs.bin').write_bytes(fs)
            zpath=root/'factory.zip'
            with zipfile.ZipFile(zpath,'w') as z:z.writestr(FACTORY_NAME,vendor)
            openssl=shutil.which('openssl');priv=root/'key.pem';pub=root/'pub.pem'
            run_crypto(openssl,['genpkey','-algorithm','RSA','-pkeyopt','rsa_keygen_bits:2048','-out',priv])
            run_crypto(openssl,['pkey','-in',priv,'-pubout','-out',pub])
            fp=s.sha(pub.read_bytes())
            report={'installation':'BLOCKED','release_authority':{'status':'LOCAL_PERSISTENT','reserved_revision':8,'public_key_pem_sha256':fp},
                    'admission':{'public_key_pem_sha256':fp},'ota_verification':{'public_key_pem_sha256':fp,'release_revision':8,'image_sha256':s.sha(app)},
                    'application':{'bytes':len(app),'sha256':s.sha(app)},'littlefs':{'bytes':len(fs),'sha256':s.sha(fs)}}
            (root/'build-report.json').write_text(json.dumps(report))
            for folder, mname, sig, data in [('admission','manifest.json','manifest.sig',canonical(image_manifest(path/'firmware.bin',path/'littlefs.bin'))),('release','release-manifest.bin','release-signature.bin',manifest(app,8,role=2))]:
                dest=root/folder;dest.mkdir();(dest/mname).write_bytes(data)
                run_crypto(openssl,['dgst','-sha256','-sign',priv,'-out',dest/sig,dest/mname])
            env=root/'release/release-envelope.bin'
            env.write_bytes((root/'release/release-manifest.bin').read_bytes()+(root/'release/release-signature.bin').read_bytes()+app)
            with patch.object(c.session,'prepare',return_value={}):
                self.assertEqual(c.artifacts(root,zpath,pub)[0]['ota_signature'],'REVERIFIED')
                bad=root/'admission/manifest.sig'; original=bad.read_bytes();bad.write_bytes(bytes(256))
                with self.assertRaises(ValueError):c.artifacts(root,zpath,pub)
                bad.write_bytes(original)
                env.write_bytes(b'x')
                with self.assertRaises(ValueError):c.artifacts(root,zpath,pub)

if __name__=='__main__': unittest.main()
