import hashlib
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import esp8266_image as img
import build_wifi_qualification as q


def pack_image(entry, segments):
    out=bytearray(struct.pack('<BBBBI',0xe9,len(segments),2,0x40,entry))
    checksum=0xef
    for address,payload in segments:
        out+=struct.pack('<II',address,len(payload))+payload
        for b in payload: checksum^=b
    out+=b'\0'*((-len(out)-1)%16)+bytes([checksum])
    return out


def seal(raw):
    raw[img.CRC_OFFSET:img.CRC_OFFSET+8]=b'\0'*8
    crc=img.image_crc(raw)
    struct.pack_into('<II',raw,img.CRC_OFFSET,len(raw),crc)
    return raw


def fixture(size=32):
    boot=pack_image(0x4010f000,[(0x4010f000,b'T'*32),(0x4010f020,b'R'*8)])
    boot+=b'\xaa'*(4096-len(boot))
    app=pack_image(0x40100000,[(0x40201010,b'\0'*8+b'A'*size),(0x40100000,b'T'*16),
        (0x40100010,b'U'*8),(0x3ffe8000,b'D'*8),(0x3ffe8008,b'R'*8)])
    return seal(boot+app)


class ImageTests(unittest.TestCase):
    def test_known_crc(self):
        self.assertEqual(img.image_crc(b'123456789'),0x0376e6e7)

    def test_valid(self):
        result=img.verify_image(fixture());self.assertEqual(result['status'],'STRUCTURE_CHECK_PASS')
        self.assertEqual(result['application']['segment_count'],5)
        self.assertEqual(result['eboot']['segment_count'],2)

    def test_truncate_append(self):
        for data in (fixture()[:-1],fixture()[:-16],fixture()+b'\0'*16,seal(fixture()+b'\0'*16),b''):
            with self.subTest(length=len(data)),self.assertRaises(ValueError): img.verify_image(data)

    def test_changed_crc_and_size(self):
        for offset in (img.CRC_OFFSET,img.CRC_OFFSET+4,0,16,4096+24,len(fixture())-1):
            data=fixture();data[offset]^=1
            with self.subTest(offset=offset),self.assertRaises(ValueError): img.verify_image(data)

    def test_invalid_even_with_fresh_crc(self):
        for offset,value in ((0,0),(1,1),(2,3),(3,0x20),(4,0xff),(8,0xff),(12,0xff),
                            (100,0),(4096,0),(4097,4),(4098,3),(4099,0x4f),
                            (4104,0),(4108,0xff),(4120,0), (len(fixture())-1,0)):
            data=fixture(); data[offset]=value
            with self.subTest(offset=offset),self.assertRaises(ValueError): img.verify_image(seal(data))

    def test_config_policy(self):
        for path in (q.build.ROOT/'platformio.ini',q.build.ROOT/'migration-loader/platformio.ini'):
            text=path.read_text();self.assertIn('board_build.flash_mode = dio',text);self.assertIn('board_build.f_flash = 40000000L',text)

    def test_report_gate(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);report={}
            for name,project,env in [('application','application','ultra_candidate'),('normal_application','normal-application','ultra_candidate'),('loader','loader','loader_candidate')]:
                path=root/project/'.pio/build'/env/'firmware.bin';path.parent.mkdir(parents=True);path.write_bytes(fixture())
                report[name]={'bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
            fs=root/'application/.pio/build/ultra_candidate/littlefs.bin';fs.write_bytes(b'F'*q.FS_BYTES)
            report['littlefs']={'bytes':fs.stat().st_size,'sha256':hashlib.sha256(fs.read_bytes()).hexdigest()}
            r=q.describe_candidate(report,root)
            self.assertEqual(r['qualification'],'CANDIDATE_STRUCTURE_ONLY');self.assertEqual(r['target_write'],'BLOCKED')
            self.assertEqual(r['eboot_sector_check'],'MATCH_ONLY');self.assertEqual(r['physical_geometry'],'NOT_VERIFIED');self.assertEqual(r['network_write_routes'],'DISABLED')
            path=root/'normal-application/.pio/build/ultra_candidate/firmware.bin'
            data=fixture(); data[16]^=1
            # Recompute eboot XOR and outer CRC so the structure remains valid.
            data[63]^=1; seal(data); path.write_bytes(data)
            report['normal_application']['sha256']=hashlib.sha256(data).hexdigest()
            r=q.describe_candidate(report,root)
            self.assertEqual(r['image_structure']['normal_application']['status'],'STRUCTURE_CHECK_PASS')
            self.assertEqual(r['eboot_sector_check'],'BLOCKED_EBOOT_MISMATCH_OR_UNVERIFIED')
            self.assertEqual(r['qualification'],'BLOCKED_IMAGE_STRUCTURE_OR_HEADER')
            data=fixture();data[-1]^=1;path.write_bytes(data)
            report['normal_application']['sha256']=hashlib.sha256(data).hexdigest()
            self.assertEqual(q.describe_candidate(report,root)['qualification'],'BLOCKED_IMAGE_STRUCTURE_OR_HEADER')

    def test_blocked_toolchain(self):
        with patch.object(q.shutil,'which',return_value=None),patch.object(q,'reserve') as reserve:
            self.assertEqual(q.main([]),2);reserve.assert_not_called()


if __name__=='__main__': unittest.main()
