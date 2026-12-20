#!/usr/bin/env python3
"""Private test authority and GDO1 envelope; offline only, never an upload."""
import hashlib
from pathlib import Path
import struct
import subprocess
from signed_admission import private_write, run_crypto

PUBLIC = '#pragma once\n// Public source has no local OTA verification authority.\n#define GD_OTA_VERIFY 0\n'
BUDGET = 1044464
FLOOR = 1


def manifest(data, revision, role=1):
    if role not in (1, 2):
        raise ValueError("Invalid image role")
    if not isinstance(revision, int) or not FLOOR < revision <= 0xffffffff:
        raise ValueError('Revision outside diagnostic policy')
    if not 8 <= len(data) <= BUDGET or data[0] != 0xe9:
        raise ValueError('Invalid diagnostic image')
    return struct.pack('>4sBBBBII32s', b'GDO1', role, 1, 0, 0, revision, len(data), hashlib.sha256(data).digest())


def create_authority(directory, openssl):
    directory.mkdir(mode=0o700)
    secret = directory / 'signing-private.pem'
    public = directory / 'signing-public.pem'
    run_crypto(openssl, ['genpkey', '-algorithm', 'RSA', '-pkeyopt', 'rsa_keygen_bits:2048', '-pkeyopt', 'rsa_keygen_pubexp:65537', '-out', secret])
    secret.chmod(0o600)
    run_crypto(openssl, ['pkey', '-in', secret, '-pubout', '-out', public])
    output = subprocess.check_output([openssl, 'rsa', '-pubin', '-in', str(public), '-modulus', '-noout'], stderr=subprocess.DEVNULL, timeout=30)
    if not output.startswith(b'Modulus='):
        raise ValueError('Unexpected modulus encoding')
    modulus = bytes.fromhex(output[8:].decode('ascii').strip())
    if len(modulus) != 256 or modulus[0] < 128 or not modulus[-1] & 1:
        raise ValueError('Expected RSA-2048 modulus')
    header = '#pragma once\n#include <stdint.h>\n#define GD_OTA_VERIFY 1\nconstexpr uint8_t GD_OTA_MODULUS[256] = {' + ','.join(f'0x{x:02x}' for x in modulus) + '};\n'
    private_write(directory / 'OtaLocal.h', header.encode('ascii'))
    return hashlib.sha256(public.read_bytes()).hexdigest()


def create_fixture(image, directory, openssl, revision=2, role=1):
    with image.open('rb') as f:
        data = f.read(BUDGET + 1)
    m = manifest(data, revision, role)
    mp, sp = directory / 'test-manifest.bin', directory / 'test-signature.bin'
    private_write(mp, m)
    run_crypto(openssl, ['dgst', '-sha256', '-sign', directory / 'signing-private.pem', '-out', sp, mp])
    run_crypto(openssl, ['dgst', '-sha256', '-verify', directory / 'signing-public.pem', '-signature', sp, mp])
    signature = sp.read_bytes()
    if len(signature) != 256:
        raise ValueError('Wrong RSA signature size')
    private_write(directory / 'test-envelope.bin', m + signature + data)
    return {'status': 'LOCAL_TEST_SIGNATURE_VERIFIED', 'image_sha256': hashlib.sha256(data).hexdigest(),
            'test_revision': revision, 'revision_floor': FLOOR, 'envelope_bytes': len(m)+len(signature)+len(data),
            'scope': 'UNIFIED_RECOVERY_DRY_RUN_ONLY' if role == 2 else 'RECOVERY_DRY_RUN_ONLY', 'target_verification': 'NOT_RUN'}
