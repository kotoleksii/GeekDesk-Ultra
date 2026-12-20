#!/usr/bin/env python3
"""Local signing and pin generation; no network or device interaction."""
import hashlib
import json
import os
from pathlib import Path
import subprocess

from migration_preflight import APP_BUILD_BUDGET, MODEL, VERSION


FS_CAPACITY = 1024000


def image_manifest(image, fs=None):
    with image.open('rb') as source:
        data = source.read(APP_BUILD_BUDGET + 1)
    if not 8 <= len(data) <= APP_BUILD_BUDGET or data[0] != 0xE9:
        raise ValueError('Image fails basic size/header check')
    result = {'schema': 'geekdesk-admission-v1', 'artifact': 'application', 'model': MODEL,
            'factory_version': VERSION, 'profile': 'esp12e-4m1m', 'hardware_verified': False,
            'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
    if fs is not None:
        with fs.open('rb') as source:
            fs_data = source.read(FS_CAPACITY + 1)
        if len(fs_data) != FS_CAPACITY:
            raise ValueError('LittleFS size mismatch')
        result['schema'] = 'geekdesk-admission-v2'
        result['littlefs'] = {'bytes': len(fs_data), 'sha256': hashlib.sha256(fs_data).hexdigest()}
    return result


def canonical(obj):
    return (json.dumps(obj, sort_keys=True, separators=(',', ':'), ensure_ascii=True) + '\n').encode('ascii')


def private_write(path, data):
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, 'wb') as out:
        out.write(data)


def run_crypto(openssl, args):
    result = subprocess.run([openssl, *map(str, args)], stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL, timeout=60)
    if result.returncode:
        raise ValueError('OpenSSL operation failed')


def verify_and_pin(image, manifest, signature, trusted_public_key, output, openssl, fs=None):
    # Trust is local: the caller supplies the expected public key, never the manifest.
    expected = image_manifest(image, fs)
    if manifest.stat().st_size > 2048 or manifest.read_bytes() != canonical(expected):
        raise ValueError('Manifest does not bind exact image and target profile')
    if not 1 <= signature.stat().st_size <= 1024:
        raise ValueError('Invalid signature size')
    run_crypto(openssl, ['dgst', '-sha256', '-verify', trusted_public_key,
                         '-signature', signature, manifest])
    digest = ', '.join('0x' + expected['sha256'][i:i+2] for i in range(0, 64, 2))
    header = ('#pragma once\n#include <stdint.h>\n'
              f'constexpr uint32_t GD_PIN_BYTES = {expected["bytes"]}u;\n'
              f'constexpr uint8_t GD_PIN_SHA256[32] = {{{digest}}};\n')
    if fs is not None:
        fs_pin = expected['littlefs']
        digest = ', '.join('0x' + fs_pin['sha256'][i:i+2] for i in range(0, 64, 2))
        header += (f'constexpr uint32_t GD_FS_PIN_BYTES = {fs_pin["bytes"]}u;\n'
                   f'constexpr uint8_t GD_FS_PIN_SHA256[32] = {{{digest}}};\n')
    private_write(output, header.encode('ascii'))
    return expected


def create_local_pin(image, directory, openssl, fs=None):
    # Fresh per-build local authority, not a vendor or independent release signature.
    directory.mkdir(mode=0o700)
    secret = directory / 'signing-private.pem'
    public = directory / 'signing-public.pem'
    manifest = directory / 'manifest.json'
    signature = directory / 'manifest.sig'
    output = directory / 'loader_image_pin.h'
    old_umask = os.umask(0o077)
    try:
        run_crypto(openssl, ['genpkey', '-algorithm', 'RSA', '-pkeyopt', 'rsa_keygen_bits:2048', '-out', secret])
        run_crypto(openssl, ['pkey', '-in', secret, '-pubout', '-out', public])
        private_write(manifest, canonical(image_manifest(image, fs)))
        run_crypto(openssl, ['dgst', '-sha256', '-sign', secret, '-out', signature, manifest])
        pin = verify_and_pin(image, manifest, signature, public, output, openssl, fs)
        result = {'status': 'LOCAL_SIGNATURE_VERIFIED_PINNED', 'bytes': pin['bytes'], 'sha256': pin['sha256'],
                'public_key_pem_sha256': hashlib.sha256(public.read_bytes()).hexdigest()}
        if fs is not None:
            result['littlefs'] = pin['littlefs']
        return result
    finally:
        # Delete only the transient private key; not a secure erase guarantee.
        if secret.exists():
            secret.unlink()
        os.umask(old_umask)
