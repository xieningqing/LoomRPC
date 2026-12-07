#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${LOOM_BUILD_ROOT:-${PROJECT_ROOT}/build/stage6}"
SERVER="${PROJECT_ROOT}/bin/provider_server"
CLIENT="${PROJECT_ROOT}/bin/rpc_e2e_test"
CONFIG="${PROJECT_ROOT}/bin/test.conf"

cmake -S "${PROJECT_ROOT}" -B "${BUILD_ROOT}" \
    -DLOOM_ENABLE_MUDUO=ON \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build "${BUILD_ROOT}" \
    --target provider_server rpc_e2e_test \
    -j"$(nproc)"

if [ ! -x "${SERVER}" ] || [ ! -x "${CLIENT}" ]; then
    echo "[FAIL] Stage 6 binaries were not built"
    exit 1
fi

SERVER_PID=""
cleanup() {
    if [ -n "${SERVER_PID}" ] && kill -0 "${SERVER_PID}" 2>/dev/null; then
        kill "${SERVER_PID}" 2>/dev/null || true
        wait "${SERVER_PID}" 2>/dev/null || true
    fi
}
trap cleanup EXIT

"${SERVER}" -i "${CONFIG}" >"${BUILD_ROOT}/provider_server.log" 2>&1 &
SERVER_PID=$!

for attempt in $(seq 1 20); do
    if nc -z 127.0.0.1 8000 2>/dev/null; then
        break
    fi

    if ! kill -0 "${SERVER_PID}" 2>/dev/null; then
        cat "${BUILD_ROOT}/provider_server.log"
        echo "[FAIL] provider_server exited before the RPC test"
        exit 1
    fi

    sleep 0.25
done

"${CLIENT}"
echo "[RESULT] Stage 6 checks passed"
