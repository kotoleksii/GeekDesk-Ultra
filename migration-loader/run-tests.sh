#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude tests/policy_test.cpp -o "$TMP/test"
"$TMP/test"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude tests/policy_test.cpp -o "$TMP/test-ubsan"
"$TMP/test-ubsan"
# OpenSSL is a host-only SHA-256 adapter; the target uses BearSSL.
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude ${OPENSSL_CFLAGS:-} tests/admission_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/admission"
"$TMP/admission"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude ${OPENSSL_CFLAGS:-} tests/admission_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/admission-ubsan"
"$TMP/admission-ubsan"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude ${OPENSSL_CFLAGS:-} tests/deployment_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/deployment"
"$TMP/deployment"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude ${OPENSSL_CFLAGS:-} tests/deployment_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/deployment-ubsan"
"$TMP/deployment-ubsan"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude ${OPENSSL_CFLAGS:-} tests/installer_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/installer"
"$TMP/installer"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude ${OPENSSL_CFLAGS:-} tests/installer_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/installer-ubsan"
"$TMP/installer-ubsan"

# Vendor image is optional for regressions, required for 8C.3 qualification.
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -Iinclude ${OPENSSL_CFLAGS:-} tests/session_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/session"
"$TMP/session" "$@"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude ${OPENSSL_CFLAGS:-} tests/session_test.cpp ${OPENSSL_LIBS:--lcrypto} -o "$TMP/session-ubsan"
"$TMP/session-ubsan" "$@"

# Exercise actual SDK adapter policy against a minimal host stub, not real Flash.
for profile in 0 1; do
    for mode in native ubsan; do
        flags=""
        if [ "$mode" = ubsan ]; then flags="-fsanitize=undefined -fno-sanitize-recover=all"; fi
        ${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic $flags -DGD_LOADER_WRITE_ENABLED=$profile -DGD_LOADER_FIRST_INSTALL=$profile -Itests/sdk-stubs -Iinclude tests/backend_gate_test.cpp -o "$TMP/backend"
        "$TMP/backend"
    done
done
if ${CXX:-c++} -std=c++11 -DGD_LOADER_WRITE_ENABLED=1 -Itests/sdk-stubs -Iinclude tests/backend_gate_test.cpp -o "$TMP/invalid" 2> "$TMP/invalid.log"; then
    echo 'Unsafe profile compiled'; exit 1
fi
grep -q 'Write-capable builds require' "$TMP/invalid.log"
