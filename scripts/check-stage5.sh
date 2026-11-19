#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_ROOT="${PROJECT_ROOT}/build/stage5"
TEST_BINARY="${PROJECT_ROOT}/bin/frame_codec_test"

cmake -S "${PROJECT_ROOT}" -B "${BUILD_ROOT}" \
    -DLOOM_ENABLE_MUDUO=ON \
    -DCMAKE_BUILD_TYPE=Debug
cmake --build "${BUILD_ROOT}" --target frame_codec_test -j

if [ ! -x "${TEST_BINARY}" ]; then
    echo "[FAIL] frame_codec_test was not built: ${TEST_BINARY}"
    exit 1
fi

"${TEST_BINARY}"
echo "[RESULT] Stage 5 checks passed"
