#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
umask 077
cp include/geekdesk/OtaPolicy.h include/geekdesk/OtaBearSSL.h include/geekdesk/RecoveryCore.h include/geekdesk/RecoveryPolicy.h include/geekdesk/BootHealth.h include/geekdesk/SensitiveBytes.h include/geekdesk/OtaStage.h include/geekdesk/OtaStageEsp.h "$TMP/"
cat > "$TMP/RecoveryLocal.h" <<'CONFIG'
#pragma once
#define GD_RECOVERY_PRIVATE 1
#define GD_RECOVERY_AP_KEY "11111111111111111111111111111111"
#define GD_RECOVERY_AUTH_KEY "22222222222222222222222222222222"
CONFIG
PYTHONPATH=tools python3 - "$TMP" <<'PY'
from pathlib import Path
import sys,shutil,struct
from ota_verify import create_authority, create_fixture
from signed_admission import run_crypto
p=Path(sys.argv[1]); o=shutil.which('openssl'); image=p/'image.bin'; image.write_bytes(b'\xe9'+bytes(range(256))*4)
for name in ('good','other'):
    create_authority(p/name,o);create_fixture(image,p/name,o)
shutil.copyfile(p/'good/OtaLocal.h',p/'OtaLocal.h')
# Correct signature for a revision at the current floor: must still fail.
m=bytearray((p/'good/test-manifest.bin').read_bytes());m[8:12]=struct.pack('>I',1);(p/'old-manifest').write_bytes(m)
run_crypto(o,['dgst','-sha256','-sign',p/'good/signing-private.pem','-out',p/'old-sig',p/'old-manifest'])
(p/'old.bin').write_bytes(m+(p/'old-sig').read_bytes()+image.read_bytes())
PY
# Correctly signed envelopes must still match the image role.
PYTHONPATH=tools python3 - "$TMP" <<'PYROLE'
from pathlib import Path
import sys,shutil
from ota_verify import manifest
from signed_admission import run_crypto
p=Path(sys.argv[1]);o=shutil.which('openssl');data=(p/'image.bin').read_bytes()
for name in ('unified','unified-other','unified-old'):
    m=bytearray(manifest(data,2,2))
    if name=='unified-old': m[8:12]=(1).to_bytes(4,'big')
    (p/'role-manifest').write_bytes(m)
    key='other' if name=='unified-other' else 'good'
    run_crypto(o,['dgst','-sha256','-sign',p/key/'signing-private.pem','-out',p/'role-sig',p/'role-manifest'])
    (p/(name+'.bin')).write_bytes(m+(p/'role-sig').read_bytes()+data)
PYROLE
for mode in native ubsan; do
    flags=''; [ "$mode" = native ] || flags='-fsanitize=undefined -fno-sanitize-recover=all'
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -Wno-deprecated-declarations -pedantic $flags -I"$TMP" -Itests/recovery_fakes -Itests/ota_fakes tests/ota_verify_test.cpp -lcrypto -o "$TMP/ota"
    "$TMP/ota" "$TMP/good/test-envelope.bin" "$TMP/other/test-envelope.bin" "$TMP/old.bin" "$TMP/unified.bin"
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -Wno-deprecated-declarations -pedantic $flags -DGD_RECOVERY_UNIFIED=1 -I"$TMP" -Itests/recovery_fakes -Itests/ota_fakes tests/ota_verify_test.cpp -lcrypto -o "$TMP/unified"
    "$TMP/unified" "$TMP/unified.bin" "$TMP/unified-other.bin" "$TMP/unified-old.bin" "$TMP/good/test-envelope.bin"
done

# Real RSA signatures, structural test image, fake Flash/RTC; never a device operation.
PYTHONPATH=tools python3 - "$TMP" <<'PYWRITE'
from pathlib import Path
import sys,shutil
from ota_verify import manifest
from signed_admission import run_crypto
from test_esp8266_image import fixture
p=Path(sys.argv[1]);o=shutil.which('openssl');data=bytes(fixture(9000))
for name,key,revision in (('writer-good','good',2),('writer-other','other',2),('writer-old','good',1)):
    m=bytearray(manifest(data,2,2));m[8:12]=revision.to_bytes(4,'big');(p/'writer-manifest').write_bytes(m)
    run_crypto(o,['dgst','-sha256','-sign',p/key/'signing-private.pem','-out',p/'writer-sig',p/'writer-manifest'])
    (p/(name+'.bin')).write_bytes(m+(p/'writer-sig').read_bytes()+data)
PYWRITE
for mode in native ubsan; do
    flags=''; [ "$mode" = native ] || flags='-fsanitize=undefined -fno-sanitize-recover=all'
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -Wno-deprecated-declarations -pedantic $flags -DGD_RECOVERY_UNIFIED=1 -DGD_OTA_WRITE_ENABLED=1 -I"$TMP" -Itests/recovery_fakes -Itests/ota_fakes tests/ota_stage_test.cpp -lcrypto -o "$TMP/writer"
    "$TMP/writer" "$TMP/writer-good.bin" "$TMP/writer-other.bin" "$TMP/writer-old.bin"
done
