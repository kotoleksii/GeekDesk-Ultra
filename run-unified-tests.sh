#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
for mode in native ubsan; do
    flags=''; [ "$mode" = native ] || flags='-fsanitize=undefined -fno-sanitize-recover=all'
    ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic $flags -Iinclude tests/unified_boot_test.cpp -o "$TMP/test"
    "$TMP/test"
done
