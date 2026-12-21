#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
for name in alert_state_test core_test display_test alerts_in_ua_test http_response_policy_test settings_test runtime_test persistence_test warning_persistence_test wifi_diagnostics_test; do
  ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude "tests/$name.cpp" -o "$TMP/$name"
  if [ "$name" = display_test ] && [ -n "${1:-}" ]; then "$TMP/$name" "$1"; else "$TMP/$name"; fi
done
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude tests/sensitive_bytes_test.cpp -o "$TMP/sensitive_bytes_test"
"$TMP/sensitive_bytes_test"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude tests/alerts_in_ua_live_probe.cpp -o "$TMP/alerts_in_ua_live_probe"
printf '%s' 'NNNNNNNNNNNNNNNNNNNNNNNNNNN' | "$TMP/alerts_in_ua_live_probe"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -DARDUINO_ARCH_ESP8266 -Itests/fakes -Iinclude tests/littlefs_store_test.cpp -o "$TMP/littlefs_store_test"
"$TMP/littlefs_store_test"
JSON_C_INCLUDEDIR=$(pkg-config --variable=includedir json-c)
JSON_C_LIBS=$(pkg-config --libs json-c)
# Do not reclassify the compiler default system directory.
if [ "$JSON_C_INCLUDEDIR" = /usr/include ]; then
  ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude tests/weather_test.cpp -o "$TMP/weather_test" $JSON_C_LIBS
else
  ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -isystem "$JSON_C_INCLUDEDIR" -Iinclude tests/weather_test.cpp -o "$TMP/weather_test" $JSON_C_LIBS
fi
"$TMP/weather_test" "${1:-}"
