#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
if [ -n "${PIO:-}" ]; then
  PIO=$PIO
elif [ -x .pio/venv/bin/pio ]; then
  PIO=.pio/venv/bin/pio
else
  PIO=pio
fi
if ! command -v "$PIO" >/dev/null 2>&1 && [ ! -x "$PIO" ]; then
  echo 'BLOCKED: install PlatformIO Core locally before compiling.' >&2
  exit 2
fi
PLATFORMIO_CORE_DIR="$(pwd)/.pio/platformio-core"
export PLATFORMIO_CORE_DIR
python3 tools/prepare_isolated_platformio.py
python3 tools/generate_college_logo_mask.py --check
python3 tools/prepare_littlefs.py
"$PIO" pkg install -e ultra_candidate
python3 tools/test_patch_esp8266_core.py
python3 tools/patch_esp8266_core.py
"$PIO" run -e ultra_candidate
"$PIO" run -e ultra_candidate -t size
"$PIO" run -e ultra_candidate -t buildfs
python3 tools/check_build.py
