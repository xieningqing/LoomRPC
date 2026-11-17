#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

required_paths=(
    "CMakeLists.txt"
    "src/CMakeLists.txt"
    "tests/CMakeLists.txt"
    "tests/proto_contract_test.cc"
    "proto/rpc_header.proto"
    "proto/user.proto"
    "config/test.conf"
)

required_generated=(
    "generated/loom/rpc_header.pb.h"
    "generated/loom/rpc_header.pb.cc"
    "generated/example/user.pb.h"
    "generated/example/user.pb.cc"
)

for relative_path in "${required_paths[@]}"; do
    if [ ! -f "${PROJECT_ROOT}/${relative_path}" ]; then
        printf '[FAIL] missing project structure or contract file: %s\n' "$relative_path"
        exit 1
    fi
done

for relative_path in "${required_generated[@]}"; do
    if [ ! -f "${PROJECT_ROOT}/${relative_path}" ]; then
        printf '[FAIL] missing generated Protobuf file: %s\n' "$relative_path"
        exit 1
    fi
done

printf '[PASS] stage 1 structure complete\n'
printf '[PASS] generated Protobuf files complete\n'
printf '[RESULT] STAGE 1 STRUCTURE PASS\n'
