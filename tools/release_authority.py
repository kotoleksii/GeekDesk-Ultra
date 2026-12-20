#!/usr/bin/env python3
"""Local persistent signing authority; no network or device operations."""
from contextlib import contextmanager
import fcntl
import hashlib
import json
import os
from pathlib import Path
import stat
import subprocess
import tempfile

from ota_verify import manifest, BUDGET
from signed_admission import canonical, image_manifest, private_write, run_crypto, verify_and_pin

MAX_REVISION = 0xffffffff
SCHEMA = 'geekdesk-release-authority-v1'


def checked(path, directory=False):
    s = path.lstat()
    kind = stat.S_ISDIR if directory else stat.S_ISREG
    if not kind(s.st_mode) or s.st_uid != os.getuid() or s.st_mode & 0o077 or (not directory and s.st_nlink != 1):
        raise ValueError('Unsafe authority permissions or file type')


def sync_dir(path):
    fd = os.open(path, os.O_RDONLY | os.O_DIRECTORY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def store_state(directory, state):
    fd, name = tempfile.mkstemp(prefix='.state-', dir=directory)
    try:
        with os.fdopen(fd, 'wb') as out:
            out.write(canonical(state))
            out.flush()
            os.fsync(out.fileno())
        os.replace(name, directory / 'state.json')
        sync_dir(directory)
    finally:
        if os.path.exists(name):
            os.unlink(name)


def public_info(directory, openssl):
    secret, public = directory / 'signing-private.pem', directory / 'signing-public.pem'
    checked(secret)
    checked(public)
    # Verify the private key still matches the pinned public key.
    derived = subprocess.check_output([openssl, 'pkey', '-in', str(secret), '-passin', 'pass:', '-pubout'], stderr=subprocess.DEVNULL, timeout=30)
    if derived != public.read_bytes():
        raise ValueError('Authority key mismatch')
    der = subprocess.check_output([openssl, 'rsa', '-pubin', '-in', str(public), '-RSAPublicKey_out', '-outform', 'DER'], stderr=subprocess.DEVNULL, timeout=30)
    # Canonical PKCS#1 DER for a 2048-bit modulus and exponent 65537.
    if len(der) != 270 or der[:9] != bytes.fromhex('3082010a0282010100') or der[-5:] != bytes.fromhex('0203010001'):
        raise ValueError('Unsupported public key')
    modulus = der[9:-5]
    if modulus[0] < 128 or not modulus[-1] & 1:
        raise ValueError('Invalid modulus')
    return hashlib.sha256(derived).hexdigest(), modulus


def initialize(directory, openssl):
    # Explicit first-use only. Never recreate a missing key in an existing store.
    directory.mkdir(mode=0o700)
    sync_dir(directory.parent)
    private_write(directory / 'lock', b'')
    secret, public = directory / 'signing-private.pem', directory / 'signing-public.pem'
    old = os.umask(0o077)
    try:
        run_crypto(openssl, ['genpkey','-algorithm','RSA','-pkeyopt','rsa_keygen_bits:2048','-pkeyopt','rsa_keygen_pubexp:65537','-out',secret])
        run_crypto(openssl, ['pkey','-in',secret,'-pubout','-out',public])
        for p in (secret, public, directory / 'lock'):
            p.chmod(0o600)
            with p.open('rb') as f:
                os.fsync(f.fileno())
        fingerprint, _ = public_info(directory, openssl)
        store_state(directory, {'schema': SCHEMA, 'fingerprint': fingerprint, 'last_reserved': 1})
    finally:
        os.umask(old)


class Reservation:
    def __init__(self, directory, openssl, fingerprint, modulus, revision):
        self.directory, self.openssl = directory, openssl
        self.fingerprint, self.modulus, self.revision = fingerprint, modulus, revision
        self.used = False

    def prepare(self, output, writable=False):
        output.mkdir(mode=0o700)
        header = '#pragma once\n#include <stdint.h>\n#define GD_OTA_VERIFY 1\n'
        header += f'#define GD_OTA_REVISION_FLOOR {self.revision}u\n'
        if writable:
            header += '#define GD_OTA_WRITE_ENABLED 1\n'
        header += 'constexpr uint8_t GD_OTA_MODULUS[256] = {' + ','.join(f'0x{x:02x}' for x in self.modulus) + '};\n'
        private_write(output / 'OtaLocal.h', header.encode('ascii'))

    def sign(self, image, output):
        if self.used:
            raise ValueError('Reservation already used')
        self.used = True
        with image.open('rb') as f:
            data = f.read(BUDGET + 1)
        m = manifest(data, self.revision, role=2)
        mp, sp = output / 'release-manifest.bin', output / 'release-signature.bin'
        private_write(mp, m)
        self._sign_verify(mp, sp)
        sig = sp.read_bytes()
        if len(sig) != 256:
            raise ValueError('Invalid signature length')
        private_write(output / 'release-envelope.bin', m + sig + data)
        return {'status':'LOCAL_RELEASE_SIGNATURE_VERIFIED', 'image_sha256':hashlib.sha256(data).hexdigest(),
                'release_revision':self.revision, 'revision_floor':self.revision,
                'public_key_pem_sha256':self.fingerprint, 'envelope_bytes':len(m)+len(sig)+len(data),
                'scope':'UNIFIED_RECOVERY_DRY_RUN_ONLY','target_verification':'NOT_RUN',
                'self_revision_policy':'REJECT_EQUAL_OR_OLDER'}

    def _sign_verify(self, manifest_path, signature):
        run_crypto(self.openssl, ['dgst','-sha256','-sign',self.directory/'signing-private.pem','-out',signature,manifest_path])
        run_crypto(self.openssl, ['dgst','-sha256','-verify',self.directory/'signing-public.pem','-signature',signature,manifest_path])

    def pin(self, image, output, fs):
        output.mkdir(mode=0o700)
        mp, sp = output/'manifest.json', output/'manifest.sig'
        private_write(mp, canonical(image_manifest(image, fs)))
        self._sign_verify(mp, sp)
        result = verify_and_pin(image, mp, sp, self.directory/'signing-public.pem', output/'loader_image_pin.h', self.openssl, fs)
        return {'status':'LOCAL_SIGNATURE_VERIFIED_PINNED','bytes':result['bytes'],'sha256':result['sha256'],
                'littlefs':result['littlefs'],'public_key_pem_sha256':self.fingerprint}


@contextmanager
def reserve(directory: Path, openssl):
    checked(directory, directory=True)
    lock = directory / 'lock'
    checked(lock)
    fd = os.open(lock, os.O_RDWR | os.O_NOFOLLOW)
    try:
        # Serialize entire builds and never recycle a consumed revision.
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        state_path = directory / 'state.json'
        checked(state_path)
        if state_path.stat().st_size > 1024:
            raise ValueError('Invalid state size')
        state = json.loads(state_path.read_text(encoding='ascii'))
        fingerprint, modulus = public_info(directory, openssl)
        if not isinstance(state, dict) or set(state) != {'schema','fingerprint','last_reserved'} or state['schema'] != SCHEMA or state['fingerprint'] != fingerprint or type(state['last_reserved']) is not int or not 1 <= state['last_reserved'] < MAX_REVISION:
            raise ValueError('Invalid or exhausted authority state')
        state['last_reserved'] += 1
        store_state(directory, state)
        yield Reservation(directory, openssl, fingerprint, modulus, state['last_reserved'])
    finally:
        os.close(fd)
