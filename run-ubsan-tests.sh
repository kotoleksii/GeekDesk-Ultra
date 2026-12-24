#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
CXX=${CXX:-c++}
COMMON="-std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude"
for name in boot_splash_test active_alerts_scan_test alert_state_test core_test display_test alerts_in_ua_test settings_test runtime_test persistence_test warning_persistence_test wifi_diagnostics_test; do
  $CXX $COMMON "tests/$name.cpp" -o "$TMP/$name"
  if [ "$name" = display_test ] && [ -n "${1:-}" ]; then "$TMP/$name" "$1"; else "$TMP/$name"; fi
done
$CXX $COMMON tests/sensitive_bytes_test.cpp -o "$TMP/sensitive_bytes_test"
"$TMP/sensitive_bytes_test"
$CXX $COMMON tests/alerts_in_ua_live_probe.cpp -o "$TMP/alerts_in_ua_live_probe"
printf '%s' 'NNNNNNNNNNNNNNNNNNNNNNNNNNN' | "$TMP/alerts_in_ua_live_probe"
$CXX $COMMON -DARDUINO_ARCH_ESP8266 -Itests/fakes tests/littlefs_store_test.cpp -o "$TMP/littlefs_store_test"
"$TMP/littlefs_store_test"
ARDUINOJSON_DIR=${ARDUINOJSON_DIR:-.pio/libdeps/ultra_candidate/ArduinoJson/src}
if [ -f "$ARDUINOJSON_DIR/ArduinoJson.h" ]; then
  $CXX $COMMON -I"$ARDUINOJSON_DIR" tests/local_admin_status_payload_test.cpp -o "$TMP/local_admin_status_payload_test"
  "$TMP/local_admin_status_payload_test"
else
  echo 'SKIP: LocalAdmin status JSON capacity test needs the PlatformIO ArduinoJson dependency.'
fi
JSON_C_INCLUDEDIR=$(pkg-config --variable=includedir json-c)
JSON_C_LIBS=$(pkg-config --libs json-c)
# Do not reclassify the compiler default system directory.
if [ "$JSON_C_INCLUDEDIR" = /usr/include ]; then
  $CXX -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude tests/weather_test.cpp -o "$TMP/weather_test" $JSON_C_LIBS
else
  $CXX -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -isystem "$JSON_C_INCLUDEDIR" -Iinclude tests/weather_test.cpp -o "$TMP/weather_test" $JSON_C_LIBS
fi
"$TMP/weather_test" "${1:-}"
python3 -m unittest tests/test_local_admin_secret_wiping.py
