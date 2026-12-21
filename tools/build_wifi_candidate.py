#!/usr/bin/env python3
"""Build-only W3.2 orchestration. No device access; loader outputs stay private."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from migration_preflight import LOADER_BUDGET, APP_BUILD_BUDGET

ROOT = Path(__file__).resolve().parents[1]
PIO_VERSION = 'PlatformIO Core, version 6.1.18'
LOADER_FILES = ('platformio.ini', 'create-local-config.py', 'include/LoaderPolicy.h',
                'include/AdmissionPolicy.h', 'include/DeploymentPolicy.h', 'include/HttpAdmission.h',
                'include/InstallerCore.h', 'include/InstallSession.h', 'include/EspInstallerBackend.h', 'src/main.cpp')
MAIN_FILES = ('platformio.ini', 'build-candidate.sh', 'tools/prepare_littlefs.py',
              'tools/test_patch_esp8266_core.py', 'tools/patch_esp8266_core.py', 'tools/check_build.py',
              'assets/certs.ar', 'assets/certs-manifest.json', 'web/index.html',
              'design/renders/college-logo.png',
              'design/renders/clock-unknown.png', 'design/renders/night-unknown.png',
              'design/renders/analog-day.png', 'design/renders/modular-day.png',
              'design/weather-renders/weather-day.png', 'design/alert-renders/alert.png',
              'design/alert-renders/alert-yellow.png', 'design/alert-renders/alert-red.png')


def inspect_image(path, budget):
    if not path.is_file():
        return {'status': 'MISSING', 'budget_bytes': budget}
    size = path.stat().st_size
    result = {'status': 'OVER_BUDGET', 'bytes': size, 'budget_bytes': budget}
    if size > budget:
        return result
    with path.open('rb') as stream:
        data = stream.read(budget + 1)
    if len(data) != size or len(data) < 8 or data[0] != 0xE9:
        result['status'] = 'HEADER_REJECTED'
        return result
    result.update(status='BASIC_CHECK_ONLY', sha256=hashlib.sha256(data).hexdigest(),
                  budget_remaining_bytes=budget-size)
    return result


def private_run(args, cwd, log, env=None):
    # Compiler commands and local credentials must never enter the shared report.
    with log.open('wb') as out:
        return subprocess.run(args, cwd=cwd, env=env, stdout=out, stderr=subprocess.STDOUT).returncode


def toolchain_matches(pio):
    try:
        result = subprocess.run([pio, '--version'], capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        return False
    return result.returncode == 0 and result.stdout.strip() == PIO_VERSION


def build_loader(root, private, pio, pin=None, first_install=False):
    project = private / 'loader'
    project.mkdir(mode=0o700)
    for relative in LOADER_FILES:
        target = project / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / 'migration-loader' / relative, target)
    if pin is not None:
        shutil.copyfile(pin, project / 'include/loader_image_pin.h')
    if first_install:
        if pin is None:
            raise ValueError('Private first-install profile requires a verified pin')
        config = project / 'platformio.ini'
        text = config.read_text()
        locked = 'build_flags = -DGD_LOADER_WRITE_ENABLED=0'
        if text.count(locked) != 1:
            raise ValueError('Unexpected public Loader policy')
        config.write_text(text.replace(locked, 'build_flags = -DGD_LOADER_WRITE_ENABLED=1 -DGD_LOADER_FIRST_INSTALL=1'))
    if private_run([sys.executable, 'create-local-config.py'], project, private / 'loader-config.log'):
        return {'status': 'CONFIG_FAILED'}
    if private_run([pio, 'run', '-e', 'loader_candidate'], project, private / 'loader-build.log'):
        return {'status': 'BUILD_FAILED'}
    build = project / '.pio/build/loader_candidate'
    if not (build / 'firmware.elf').is_file():
        return {'status': 'ELF_MISSING'}
    result = inspect_image(build / 'firmware.bin', LOADER_BUDGET)
    if result['status'] == 'BASIC_CHECK_ONLY':
        if private_run([pio, 'run', '-e', 'loader_candidate', '-t', 'size'], project, private / 'loader-size.log'):
            result['status'] = 'SIZE_REPORT_FAILED'
        elif inspect_image(build / 'firmware.bin', LOADER_BUDGET) != result:
            result['status'] = 'IMAGE_CHANGED_AFTER_SIZE'
    return result


def build_main(root, private, pio, recovery=False, profile_dir="application", ota_header=None, unified=False):
    project = private / profile_dir
    project.mkdir(mode=0o700)
    # Fresh workspace: no stale .pio outputs, local configuration or credentials.
    for relative in MAIN_FILES:
        target = project / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / relative, target)
    for directory in ('src', 'include'):
        for source in (root / directory).rglob('*'):
            if source.is_file() and source.suffix in ('.cpp', '.h', '.hpp', '.c'):
                target = project / source.relative_to(root)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source, target)
    if unified and not recovery:
        raise ValueError("Unified profile requires private recovery configuration")
    if recovery:
        from recovery_private import configure
        configure(project, unified=unified)
    if ota_header is not None:
        from ota_verify import PUBLIC
        target = project / "include/geekdesk/OtaLocal.h"
        if not recovery or target.read_text(encoding="ascii") != PUBLIC:
            raise ValueError("OTA test authority requires private Recovery profile")
        shutil.copyfile(ota_header, target)
    env = dict(os.environ, PIO=pio)
    if private_run(['sh', 'build-candidate.sh'], project, private / ('main-build.log' if profile_dir == 'application' else profile_dir + '-build.log'), env):
        return {'status': 'BUILD_OR_READBACK_FAILED'}
    return inspect_image(project / '.pio/build/ultra_candidate/firmware.bin', APP_BUILD_BUDGET)


def main(argv=None):
    # W3.3 requires a fresh application before its digest-bound loader.
    from build_wifi_admission import main as admission_main
    return admission_main(argv)


if __name__ == '__main__':
    sys.exit(main())
