#!/usr/bin/env bash

set -u

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REFERENCE_ROOT="${KRPC_REFERENCE_ROOT:-${PROJECT_ROOT}/Krpc-reference}"
REFERENCE_COMMIT="1f1df522083f525025ad3c886c5d9a49d93a5b7e"
EXPECTED_REFERENCE_URL="https://github.com/youngyangyang04/Krpc.git"

FAILED=0

ok() {
    printf '[PASS] %s\n' "$1"
}

fail() {
    printf '[FAIL] %s\n' "$1"
    FAILED=1
}

info() {
    printf '[INFO] %s\n' "$1"
}

check_command() {
    local name="$1"
    if command -v "$name" >/dev/null 2>&1; then
        ok "command found: $name"
    else
        fail "command missing: $name"
    fi
}

check_library() {
    local pattern="$1"
    local label="$2"

    if ! command -v ldconfig >/dev/null 2>&1; then
        fail "ldconfig is unavailable; cannot verify $label"
        return
    fi

    if ldconfig -p 2>/dev/null | grep -Eq "$pattern"; then
        ok "library found: $label"
    else
        fail "library missing: $label"
    fi
}

printf 'LoomRPC stage 0 environment check\n'
printf 'project: %s\n' "$PROJECT_ROOT"
printf 'reference: %s\n\n' "$REFERENCE_ROOT"

info "checking required commands"
for name in g++ cmake protoc git bash nc; do
    check_command "$name"
done

info "recording command versions"
printf '  g++:     %s\n' "$(g++ --version 2>/dev/null | head -n 1)"
printf '  cmake:   %s\n' "$(cmake --version 2>/dev/null | head -n 1)"
printf '  protoc:  %s\n' "$(protoc --version 2>/dev/null)"
printf '  git:     %s\n' "$(git --version 2>/dev/null)"

info "checking C++ and runtime libraries"
check_library 'libmuduo_net' 'muduo_net'
check_library 'libmuduo_base' 'muduo_base'
check_library 'libzookeeper_mt' 'zookeeper_mt'
check_library 'libprotobuf' 'protobuf'
check_library 'libglog' 'glog'

info "checking ZooKeeper health endpoint"
if command -v nc >/dev/null 2>&1; then
    ZK_RESPONSE="$(
        printf 'ruok' |
            nc -w 2 127.0.0.1 2181 2>/dev/null |
            tr -d '\r\n'
    )"
    if [ "$ZK_RESPONSE" = "imok" ]; then
        ok "ZooKeeper returned imok"
    else
        fail "ZooKeeper did not return imok (got: ${ZK_RESPONSE:-no response})"
    fi
fi

info "checking fixed reference checkout"
if [ ! -d "$REFERENCE_ROOT/.git" ]; then
    fail "reference checkout missing: $REFERENCE_ROOT"
else
    ACTUAL_REFERENCE_URL="$(
        git -C "$REFERENCE_ROOT" remote get-url origin 2>/dev/null || true
    )"
    ACTUAL_COMMIT="$(
        git -C "$REFERENCE_ROOT" rev-parse HEAD 2>/dev/null || true
    )"
    EXPECTED_COMMIT="$(
        git -C "$REFERENCE_ROOT" rev-parse "$REFERENCE_COMMIT^{commit}" 2>/dev/null || true
    )"

    if [ "$ACTUAL_REFERENCE_URL" = "$EXPECTED_REFERENCE_URL" ]; then
        ok "reference origin matches $EXPECTED_REFERENCE_URL"
    else
        fail "reference origin mismatch (got: ${ACTUAL_REFERENCE_URL:-unknown})"
    fi

    if [ -n "$ACTUAL_COMMIT" ] && [ -n "$EXPECTED_COMMIT" ] && [ "$ACTUAL_COMMIT" = "$EXPECTED_COMMIT" ]; then
        ok "reference commit matches $REFERENCE_COMMIT"
    else
        fail "reference commit mismatch (expected: $REFERENCE_COMMIT, got: ${ACTUAL_COMMIT:-unknown})"
    fi
fi

printf '\n'
if [ "$FAILED" -eq 0 ]; then
    printf '[RESULT] PASS\n'
    exit 0
fi

printf '[RESULT] FAIL\n'
exit 1
