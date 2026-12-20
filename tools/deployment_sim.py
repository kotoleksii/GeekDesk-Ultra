#!/usr/bin/env python3
"""Host-only sector-copy model. No device access, commands, or real flash writes."""
from dataclasses import dataclass
import hashlib

SECTOR = 4096
FLASH = 0x400000
FS_START, FS_END = 0x300000, 0x3FA000
FS_BYTES = FS_END - FS_START
LOADER_BUDGET, APP_BUDGET = 307200, 1044464


def rounded(n):
    return (n + SECTOR - 1) // SECTOR * SECTOR


@dataclass(frozen=True)
class Plan:
    loader_end: int
    app_start: int
    fs_stage: int


def plan(loader, app, fs, free):
    if not (0 < loader <= LOADER_BUDGET and 8 <= app <= APP_BUDGET and fs == FS_BYTES):
        raise ValueError('Invalid image sizes')
    if rounded(app) + fs > free or rounded(loader) + rounded(app) + fs > FS_START:
        raise ValueError('Insufficient staging capacity')
    start = FS_START - rounded(app)
    return Plan(rounded(loader), start, start - fs)


def digest(data):
    return hashlib.sha256(data).digest()


class Simulation:
    """Illustrate recovery boundaries, not actual eboot or SDK behavior."""
    def __init__(self, loader, app_bytes, app_pin, fs_pin, free=2101248):
        self.plan = plan(len(loader), app_bytes, FS_BYTES, free)
        self.app_bytes, self.app_pin, self.fs_pin = app_bytes, app_pin, fs_pin
        self.ram = bytearray(b'\xff') * FLASH
        self.ram[:len(loader)] = loader
        self.loader = bytes(self.ram[:self.plan.loader_end])
        self.phase = 'LOADER'

    def stage(self, app, fs, limit=None):
        if self.phase not in ('LOADER', 'STAGING_INCOMPLETE', 'STAGED'):
            raise ValueError('Invalid phase')
        self.phase = 'STAGING_INCOMPLETE'
        if len(app) != self.app_bytes or app[0] != 0xE9 or len(fs) != FS_BYTES:
            return False
        if digest(app) != self.app_pin or digest(fs) != self.fs_pin:
            return False
        # Stage both images without touching running loader or filesystem.
        chunks = [(self.plan.app_start + i, app[i:i+SECTOR]) for i in range(0,len(app),SECTOR)]
        chunks += [(self.plan.fs_stage + i, fs[i:i+SECTOR]) for i in range(0,len(fs),SECTOR)]
        for j,(addr,data) in enumerate(chunks):
            if limit is not None and j >= limit:
                return False
            self.ram[addr:addr+SECTOR] = b'\xff' * SECTOR
            self.ram[addr:addr+len(data)] = data
        if not self.staged_matches():
            return False
        self.phase = 'STAGED'
        return True

    def staged_matches(self):
        p = self.plan
        return (digest(self.ram[p.app_start:p.app_start+self.app_bytes]) == self.app_pin and
                digest(self.ram[p.fs_stage:p.app_start]) == self.fs_pin)

    def copy_fs(self, limit=None):
        if self.phase not in ('STAGED', 'FS_INCOMPLETE') or not self.staged_matches():
            return False
        self.phase = 'FS_INCOMPLETE'
        for j,i in enumerate(range(0,FS_BYTES,SECTOR)):
            if limit is not None and j >= limit:
                return False
            self.ram[FS_START+i:FS_START+i+SECTOR] = self.ram[self.plan.fs_stage+i:self.plan.fs_stage+i+SECTOR]
        if digest(self.ram[FS_START:FS_END]) != self.fs_pin:
            return False
        self.phase = 'FS_READY'
        return True

    def simulate_activation(self, limit=None):
        # Deliberately expose the point of no guaranteed return. Never called on a device.
        if self.phase != 'FS_READY' or not self.staged_matches() or digest(self.ram[FS_START:FS_END]) != self.fs_pin:
            return False
        self.phase = 'ACTIVATION_INCOMPLETE'
        for j,i in enumerate(range(0,rounded(self.app_bytes),SECTOR)):
            if limit is not None and j >= limit:
                return False
            self.ram[i:i+SECTOR] = self.ram[self.plan.app_start+i:self.plan.app_start+i+SECTOR]
        if digest(self.ram[:self.app_bytes]) != self.app_pin:
            return False
        self.phase = 'COPIED_NOT_BOOT_VERIFIED'
        return True

    def loader_intact(self):
        return self.ram[:self.plan.loader_end] == self.loader
