#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${PROJECT_ROOT}/build/stage12"
SERVER_BINARY="${PROJECT_ROOT}/bin/provider_server"
CLIENT_BINARY="${PROJECT_ROOT}/bin/concurrency_e2e_test"
CONFIG="${PROJECT_ROOT}/config/test.conf"
SERVER_LOG="${BUILD_ROOT}/provider.log"
CLIENT_LOG="${BUILD_ROOT}/concurrency.log"
SERVER_PID=""
CLIENT_PID=""

count_fds()
{
    find "/proc/$1/fd" -mindepth 1 -maxdepth 1 -type l | wc -l
}

cleanup()
{
    if [[ -n "${CLIENT_PID}" ]] && kill -0 "${CLIENT_PID}" 2>/dev/null; then
        kill "${CLIENT_PID}" 2>/dev/null || true
        wait "${CLIENT_PID}" 2>/dev/null || true
    fi
    if [[ -n "${SERVER_PID}" ]] && kill -0 "${SERVER_PID}" 2>/dev/null; then
        kill -TERM "${SERVER_PID}" 2>/dev/null || true
        wait "${SERVER_PID}" 2>/dev/null || true
    fi
}
trap cleanup EXIT

cmake -S "${PROJECT_ROOT}" -B "${BUILD_ROOT}" \
    -DLOOM_ENABLE_MUDUO=ON \
    -DLOOM_ENABLE_ZOOKEEPER=OFF \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build "${BUILD_ROOT}" \
    --target provider_server concurrency_e2e_test \
    -j"$(nproc)"

"${SERVER_BINARY}" -i "${CONFIG}" >"${SERVER_LOG}" 2>&1 &
SERVER_PID=$!

for attempt in $(seq 1 120); do
    if grep -q "LoomProvider listening" "${SERVER_LOG}" 2>/dev/null; then
        break
    fi
    if ! kill -0 "${SERVER_PID}" 2>/dev/null; then
        cat "${SERVER_LOG}"
        exit 1
    fi
    sleep 0.05
done

if ! grep -q "LoomProvider listening" "${SERVER_LOG}"; then
    cat "${SERVER_LOG}"
    echo "[FAIL] provider did not become ready"
    exit 1
fi

fd_before=$(count_fds "${SERVER_PID}")
"${CLIENT_BINARY}" -i "${CONFIG}" >"${CLIENT_LOG}" 2>&1 &
CLIENT_PID=$!
fd_peak="${fd_before}"

while kill -0 "${CLIENT_PID}" 2>/dev/null; do
    current_fds=$(count_fds "${SERVER_PID}")
    if (( current_fds > fd_peak )); then
        fd_peak="${current_fds}"
    fi
    sleep 0.02
done

if ! wait "${CLIENT_PID}"; then
    cat "${CLIENT_LOG}"
    echo "[FAIL] concurrency client failed"
    exit 1
fi
CLIENT_PID=""

fd_after=$(count_fds "${SERVER_PID}")
connection_count=$(grep -c "connection established" "${SERVER_LOG}" || true)
cat "${CLIENT_LOG}"
printf 'provider_fd_before=%s provider_fd_peak=%s provider_fd_after=%s\n' \
    "${fd_before}" "${fd_peak}" "${fd_after}"
printf 'provider_connections=%s\n' "${connection_count}"

if ! grep -q "success=10000 failure=0" "${CLIENT_LOG}"; then
    echo "[FAIL] expected 10000 successful requests"
    exit 1
fi

if (( connection_count > 64 )); then
    echo "[FAIL] connection count grew beyond pool capacity"
    exit 1
fi

echo "[RESULT] Stage 12 checks passed"
