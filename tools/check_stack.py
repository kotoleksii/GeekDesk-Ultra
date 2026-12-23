#!/usr/bin/env python3
"""Check known deep call paths of a linked ELF against the ESP8266 loop-stack budget.

Frame sizes come from function prologues in the disassembly. The paths are listed by
hand, so add new deep paths here and confirm the result with stackFreeMin on the device.
"""
import re
import subprocess
import sys

LOOP_STACK = 4096
# Interrupt frames also land on this stack.
RESERVE = 600
LOOP = ("loop_wrapper()", "loop")
ADMIN = LOOP + ("geekdesk::LocalAdmin::handle()", "geekdesk::LocalAdmin::dispatch(")
JSON = ("geekdesk::LocalAdmin::sendJson(",)
FORMAT = ("sniprintf", "_svfiprintf_r", "_printf_i", "_printf_common")
TLS_WRITE = ("geekdesk::LocalAdmin::writeAll(", "BearSSL::WiFiClientSecureCtx::_write(", "BearSSL::WiFiClientSecureCtx::_run_until(",
             "WiFiClient::write(unsigned char const*", "ClientContext::_write_from_source(", "tcp_write", "tcp_output", "ip4_output_if_opt_src")
HEADERS = ("geekdesk::LocalAdmin::headers(",)
BODY = ("geekdesk::LocalAdmin::sendJsonBody(",)
STATUS = ADMIN + ("geekdesk::LocalAdmin::sendStatus(",) + JSON
SETTINGS = ADMIN + ("geekdesk::LocalAdmin::handlePost(", "geekdesk::LocalAdmin::sendSettings(") + JSON
CONNECT = ("(anonymous namespace)::alertRequest(", "(anonymous namespace)::fetch(", "HTTPClient::sendRequest(", "HTTPClient::connect()",
           "BearSSL::WiFiClientSecure::connect(", "BearSSL::WiFiClientSecureCtx::connect(", "BearSSL::WiFiClientSecureCtx::_connectSSL(",
           "BearSSL::WiFiClientSecureCtx::_wait_for_handshake()") + TLS_WRITE[2:]
DRAW = ("(anonymous namespace)::serviceForeground(", "(anonymous namespace)::draw(", "geekdesk::WeatherRenderer::render(",
        "geekdesk::DisplayRenderer::render(", "geekdesk::DisplayRenderer::weather(", "geekdesk::DisplayRenderer::centered(",
        "_ZN8geekdesk15DisplayRenderer5glyph", "geekdesk::DisplayRenderer::shade(", "geekdesk::TftSurface::span(",
        "TFT_eSPI::pushImage(int, int, int, int, unsigned short*)", "TFT_eSPI::pushPixels(", "TFT_eSPI::pushSwapBytePixels(")
PATHS = {
    "status headers, formatting": STATUS + HEADERS + FORMAT,
    "status headers, sending": STATUS + HEADERS + TLS_WRITE,
    "status body, sending": STATUS + BODY + TLS_WRITE,
    "settings headers after POST": SETTINGS + HEADERS + FORMAT,
    "settings save to flash": ADMIN + ("geekdesk::LocalAdmin::handlePost(", "geekdesk::LocalAdmin::applyPost(",
                                       "geekdesk::LittleFsStateStore::commit(", "geekdesk::LittleFsStateStore::writeNext(",
                                       "lfs_rename", "lfs_dir_commitcrc"),
    "redraw during alert request": LOOP + ("(anonymous namespace)::alertRequest(", "(anonymous namespace)::fetch(") + DRAW,
    "redraw during weather request": LOOP + ("(anonymous namespace)::weatherRequest(", "(anonymous namespace)::fetch(") + DRAW,
    "alert TLS handshake": LOOP + CONNECT,
    "certificate index at boot": ("loop_wrapper()", "setup", "_ZN12_GLOBAL__N_19provision", "(anonymous namespace)::openStorage(",
                                  "BearSSL::CertStore::initCertStore(", "siscanf", "__ssvfiscanf_r"),
}
PROLOGUE_LINES = 60
UNKNOWN = 1_000_000


def frame_sizes(disassembly):
    frames, name, position, registers = {}, None, 0, {}
    for line in disassembly.splitlines():
        start = re.match(r"^[0-9a-f]+ <(.*)>:$", line)
        if start:
            name, position, registers = start.group(1), 0, {}
            frames.setdefault(name, 0)
            continue
        position += 1
        if name is None or position > PROLOGUE_LINES:
            continue
        constant = re.search(r"\bmovi(?:\.n)?\s+(a\d+), (-?\w+)", line)
        if constant:
            registers[constant.group(1)] = int(constant.group(2), 0)
        small = re.search(r"\baddi\s+a1, a1, -(\d+)", line)
        large = re.search(r"\bsub\s+a1, a1, (a\d+)", line)
        if small:
            frames[name] += int(small.group(1))
        elif large:
            # An undecoded size only matters, and then fails the check, on a listed path.
            frames[name] += registers.get(large.group(1), UNKNOWN)
    return frames


def frame(frames, wanted):
    prefix = "(" in wanted or wanted.startswith("_ZN")
    matches = [size for name, size in frames.items()
               if name == wanted or (prefix and name.startswith(wanted) and "::__" not in name)]
    if not matches:
        raise ValueError(f"stack frame not found: {wanted}")
    return max(matches)


def main(objdump, elf):
    output = subprocess.run([objdump, "-dC", elf], check=True, capture_output=True, text=True).stdout
    frames = frame_sizes(output)
    limit, failed = LOOP_STACK - RESERVE, False
    for label, path in PATHS.items():
        used = sum(frame(frames, name) for name in path)
        failed |= used > limit
        print(f"Stack, {label}: {used} bytes (limit {limit}){' FAIL' if used > limit else ''}")
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: check_stack.py OBJDUMP ELF")
    try:
        sys.exit(main(sys.argv[1], sys.argv[2]))
    except ValueError as error:
        sys.exit(f"BLOCKED: {error}")
