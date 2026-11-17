#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROTO_ROOT="${PROJECT_ROOT}/proto"
GENERATED_ROOT="${PROJECT_ROOT}/generated"

for relative_path in \
    "proto/rpc_header.proto" \
    "proto/user.proto"; do
    if [ ! -f "${PROJECT_ROOT}/${relative_path}" ]; then
        printf '[FAIL] missing contract file: %s\n' "$relative_path"
        exit 1
    fi
done

protoc \
    --proto_path="${PROTO_ROOT}" \
    --cpp_out="${GENERATED_ROOT}/loom" \
    "${PROTO_ROOT}/rpc_header.proto"

protoc \
    --proto_path="${PROTO_ROOT}" \
    --cpp_out="${GENERATED_ROOT}/example" \
    "${PROTO_ROOT}/user.proto"

printf '[RESULT] PASS\n'
