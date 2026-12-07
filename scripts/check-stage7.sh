#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${LOOM_BUILD_ROOT:-${PROJECT_ROOT}/build/stage7}"
TEST_BINARY="${PROJECT_ROOT}/bin/zk_test"
ZK_CLIENT_SOURCE="${PROJECT_ROOT}/src/zookeeperutil.cc"
ZK_CLIENT_HEADER="${PROJECT_ROOT}/src/include/zookeeperutil.h"

if [ ! -f "${ZK_CLIENT_SOURCE}" ] || [ ! -f "${ZK_CLIENT_HEADER}" ]; then
    echo "[FAIL] Stage 7 core implementation is incomplete:"
    echo "       ${ZK_CLIENT_HEADER}"
    echo "       ${ZK_CLIENT_SOURCE}"
    exit 1
fi

cmake -S "${PROJECT_ROOT}" -B "${BUILD_ROOT}" \
    -DLOOM_ENABLE_MUDUO=OFF \
    -DLOOM_ENABLE_ZOOKEEPER=ON \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build "${BUILD_ROOT}" --target zk_test -j"$(nproc)"

if [ ! -x "${TEST_BINARY}" ]; then
    echo "[FAIL] zk_test was not built: ${TEST_BINARY}"
    exit 1
fi

if command -v nc >/dev/null 2>&1; then
    if ! nc -z 127.0.0.1 2181; then
        echo "[FAIL] ZooKeeper is not accepting connections on 127.0.0.1:2181"
        exit 1
    fi
fi

timeout 30s "${TEST_BINARY}" -i "${PROJECT_ROOT}/bin/test.conf"
echo "[RESULT] Stage 7 checks passed"
