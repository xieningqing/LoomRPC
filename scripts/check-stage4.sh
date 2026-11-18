#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${PROJECT_ROOT}/build/stage4"
SERVER="${PROJECT_ROOT}/bin/provider_server"
CONFIG="${PROJECT_ROOT}/bin/test.conf"

cmake -S "${PROJECT_ROOT}" -B "${BUILD_ROOT}" \
    -DLOOM_ENABLE_MUDUO=ON \
    -DCMAKE_BUILD_TYPE=Debug
cmake --build "${BUILD_ROOT}" --target provider_server -j

if [ ! -x "${SERVER}" ]; then
    echo "[FAIL] provider_server was not built: ${SERVER}"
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
    if ! kill -0 "${SERVER_PID}" 2>/dev/null; then
        cat "${BUILD_ROOT}/provider_server.log"
        echo "[FAIL] provider_server exited before accepting connections"
        exit 1
    fi

    if nc -z 127.0.0.1 8000 2>/dev/null; then
        echo "[PASS] TCP connection accepted on 127.0.0.1:8000"
        echo "[PASS] provider_server remained alive during connection check"
        exit 0
    fi

    sleep 0.25
done

cat "${BUILD_ROOT}/provider_server.log"
echo "[FAIL] provider_server did not accept 127.0.0.1:8000"
exit 1
