"""Generate per-build recovery AP and API keys only inside the private workspace."""
import os
from pathlib import Path
import secrets

PUBLIC = '#pragma once\n// Public source never contains private recovery credentials.\n#define GD_RECOVERY_PRIVATE 0\n'


def configure(project: Path, unified=False):
    path = project / 'include/geekdesk/RecoveryLocal.h'
    if path.read_text(encoding='ascii') != PUBLIC:
        raise ValueError('Unexpected public recovery configuration')
    ap, auth = secrets.token_hex(16), secrets.token_hex(16)
    if ap == auth:
        raise ValueError('Duplicate recovery keys')
    path.unlink()
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, 'w', encoding='ascii') as f:
        f.write('#pragma once\n#define GD_RECOVERY_PRIVATE 1\n' + ('#define GD_RECOVERY_UNIFIED 1\n' if unified else '') + '#define GD_RECOVERY_AP_KEY "' + ap + '"\n#define GD_RECOVERY_AUTH_KEY "' + auth + '"\n')
