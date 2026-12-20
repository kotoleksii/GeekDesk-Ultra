#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
umask 077
cp include/geekdesk/OtaPolicy.h include/geekdesk/OtaBearSSL.h include/geekdesk/RecoveryCore.h include/geekdesk/RecoveryPolicy.h include/geekdesk/BootHealth.h include/geekdesk/SensitiveBytes.h "$TMP/"
cat > "$TMP/RecoveryLocal.h" <<'CONFIG'
#pragma once
#define GD_RECOVERY_PRIVATE 1
#define GD_RECOVERY_UNIFIED 1
#define GD_RECOVERY_AP_KEY "11111111111111111111111111111111"
#define GD_RECOVERY_AUTH_KEY "22222222222222222222222222222222"
CONFIG
PYTHONPATH=tools python3 - "$TMP" <<'PY'
from pathlib import Path
import shutil,sys
from release_authority import initialize,reserve
from ota_verify import manifest
from signed_admission import run_crypto
p=Path(sys.argv[1]);o=shutil.which('openssl');initialize(p/'authority',o);initialize(p/'other',o)
for n in (2,3,4):
    image=p/f'i{n}.bin';image.write_bytes(b'\xe9'+bytes([n])*1024)
    with reserve(p/'authority',o) as r:
        assert r.revision==n;r.prepare(p/f'r{n}');r.sign(image,p/f'r{n}')
with reserve(p/'other',o): pass
with reserve(p/'other',o) as r:
    r.prepare(p/'other-r3');r.sign(p/'i3.bin',p/'other-r3')
with reserve(p/'other',o) as r:
    r.prepare(p/'other-r4');r.sign(p/'i4.bin',p/'other-r4')
# Correct authority, newer revision, but wrong image role.
for n in (3,4):
    data=(p/f'i{n}.bin').read_bytes();m=manifest(data,n,1);mp=p/f'wrong{n}.manifest';sp=p/f'wrong{n}.sig';mp.write_bytes(m)
    run_crypto(o,['dgst','-sha256','-sign',p/'authority/signing-private.pem','-out',sp,mp]);(p/f'wrong{n}.bin').write_bytes(m+sp.read_bytes()+data)
PY
for mode in native ubsan; do
    flags=''; [ "$mode" = native ] || flags='-fsanitize=undefined -fno-sanitize-recover=all'
    for floor in 2 3; do
        next=$((floor+1))
        cp "$TMP/r$floor/OtaLocal.h" "$TMP/OtaLocal.h"
        ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -Wno-deprecated-declarations -pedantic $flags -I"$TMP" -Itests/recovery_fakes -Itests/ota_fakes tests/ota_verify_test.cpp -lcrypto -o "$TMP/release"
        echo "Release floor $floor / $mode"
        "$TMP/release" "$TMP/r$next/release-envelope.bin" "$TMP/other-r$next/release-envelope.bin" "$TMP/r$floor/release-envelope.bin" "$TMP/wrong$next.bin"
        if [ "$floor" = 3 ]; then
            echo "Release floor 3 / older revision 2 / $mode"
            "$TMP/release" "$TMP/r4/release-envelope.bin" "$TMP/other-r4/release-envelope.bin" "$TMP/r2/release-envelope.bin" "$TMP/wrong4.bin"
        fi
    done
done
