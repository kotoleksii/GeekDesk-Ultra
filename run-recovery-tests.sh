#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
cp include/geekdesk/OtaPolicy.h include/geekdesk/OtaBearSSL.h include/geekdesk/OtaLocal.h include/geekdesk/BootHealth.h include/geekdesk/RecoveryCore.h include/geekdesk/RecoveryPolicy.h include/geekdesk/SensitiveBytes.h "$TMP/"
# Deliberately public mock keys: never used by an ESP8266 build.
cat > "$TMP/RecoveryLocal.h" <<'CONFIG'
#pragma once
#define GD_RECOVERY_PRIVATE 1
#define GD_RECOVERY_AP_KEY "11111111111111111111111111111111"
#define GD_RECOVERY_AUTH_KEY "22222222222222222222222222222222"
CONFIG
for mode in native ubsan; do
    flags=''
    [ "$mode" = native ] || flags='-fsanitize=undefined -fno-sanitize-recover=all'
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic $flags -Iinclude tests/boot_health_test.cpp -o "$TMP/boot"
    "$TMP/boot"
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic $flags -Iinclude tests/recovery_policy_test.cpp -o "$TMP/policy"
    "$TMP/policy"
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic $flags -I"$TMP" -Itests/recovery_fakes tests/recovery_core_test.cpp -o "$TMP/core"
    "$TMP/core"
done
