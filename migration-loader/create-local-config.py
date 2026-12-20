#!/usr/bin/env python3
"""Create a private per-build AP credential. Never prints the credential."""
import os
from pathlib import Path
import secrets

path = Path(__file__).resolve().parent / 'include' / 'loader_local.h'
try:
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
except FileExistsError:
    raise SystemExit('Private config already exists; not overwritten.')
with os.fdopen(fd, 'w', encoding='ascii') as f:
    f.write('#pragma once\n#define GD_LOADER_AP_KEY "' + secrets.token_hex(16) + '"\n'
            '#define GD_LOADER_ADMISSION_KEY "' + secrets.token_hex(16) + '"\n')
print('Private local configuration created. Do not share it or the resulting binary.')
