"""Strict offline parser for the pinned Arduino Core 3.1.2 elf2bin format.

Not a generic ESP8266 parser, a signature check, or a hardware qualification.
"""
import struct

APP_OFFSET = 4096
CRC_OFFSET = APP_OFFSET + 16
HEADER = (2, 4, 0)  # DIO / 4 MiB / 40 MHz, candidate policy only.


def _crc_table():
    result = []
    for b in range(256):
        c = b << 24
        for _ in range(8):
            c = ((c << 1) ^ (0x04c11db7 if c & 0x80000000 else 0)) & 0xffffffff
        result.append(c)
    return tuple(result)


CRC_TABLE = _crc_table()


def image_crc(data):
    """Non-reflected CRC-32, init all ones, no final XOR (elf2bin)."""
    c = 0xffffffff
    for b in data:
        c = ((c << 8) & 0xffffffff) ^ CRC_TABLE[(c >> 24) ^ b]
    return c


def _image(data, start, limit, count, application=False):
    if start + 8 > limit:
        raise ValueError('Truncated image header')
    magic, n, mode, size_freq, entry = struct.unpack_from('<BBBBI', data, start)
    if magic != 0xe9 or n != count:
        raise ValueError('Unexpected magic or segment count')
    if (mode, size_freq >> 4, size_freq & 15) != HEADER:
        raise ValueError('Candidate flash header mismatch')
    pos = start + 8
    segments = []
    checksum = 0xef
    for i in range(n):
        if pos + 8 > limit:
            raise ValueError('Truncated segment header')
        addr, length = struct.unpack_from('<II', data, pos)
        pos += 8
        if length > limit-pos or addr + length > 0x100000000:
            raise ValueError('Invalid segment length or address overflow')
        if application and i == 0 and (addr != 0x40201010 or length < 8):
            raise ValueError('Invalid IROM segment or missing CRC words')
        # Pinned linker emits IRAM/DRAM and, for the app, mapped IROM.
        ranges = [(0x3ffe0000,0x40000000),(0x40100000,0x40110000)]
        if application and i == 0:
            ranges = [(0x40201010,0x40300000)]
        if not any(lo <= addr < hi and addr+length <= hi for lo,hi in ranges):
            raise ValueError('Segment outside supported memory range')
        if length and any(oldlen and addr < old+oldlen and old < addr+length for old,oldlen in segments):
            raise ValueError('Overlapping load segments')
        for b in data[pos:pos+length]:
            checksum ^= b
        segments.append((addr,length))
        pos += length
    if not any(addr <= entry < addr+length for addr,length in segments):
        raise ValueError('Entry point outside image segments')
    end = start + ((pos-start+1+15)//16)*16
    if end > limit or any(data[pos:end-1]) or data[end-1] != checksum:
        raise ValueError('Invalid padding or segment XOR checksum')
    return end, {'segment_count': n, 'entry_point': hex(entry), 'image_end': end}


def verify_image(raw):
    """Verify exact two-image layout, checksums, padding and embedded CRC."""
    if len(raw) < CRC_OFFSET+8 or len(raw) % 16:
        raise ValueError('Truncated or unaligned image')
    size, stored_crc = struct.unpack_from('<II', raw, CRC_OFFSET)
    if size != len(raw):
        raise ValueError('Embedded image size mismatch')
    # elf2bin adds size/CRC after segment XOR is written; linker reserved zero words.
    data = bytearray(raw)
    data[CRC_OFFSET:CRC_OFFSET+8] = b'\0'*8
    if image_crc(data) != stored_crc:
        raise ValueError('Embedded image CRC mismatch')
    boot_end, boot = _image(data, 0, APP_OFFSET, 2)
    if boot_end > APP_OFFSET-8 or any(b != 0xaa for b in data[boot_end:APP_OFFSET]):
        raise ValueError('Invalid eboot sector fill')
    app_end, app = _image(data, APP_OFFSET, len(data), 5, application=True)
    if app_end != len(data):
        raise ValueError('Unexpected trailing data')
    return {'status':'STRUCTURE_CHECK_PASS', 'format':'ARDUINO_ESP8266_3_1_2',
            'eboot':boot, 'application':app, 'embedded_crc32':f'{stored_crc:08x}'}
