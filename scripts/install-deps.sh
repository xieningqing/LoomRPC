#!/usr/bin/env bash

set -euo pipefail

if [ "${EUID}" -ne 0 ]; then
    printf 'Please run as root: sudo %s\n' "$0"
    exit 1
fi

printf 'Installing LoomRPC system dependencies...\n'

apt-get update
apt-get install -y \
    build-essential \
    cmake \
    git \
    netcat-openbsd \
    protobuf-compiler \
    libprotobuf-dev \
    libgoogle-glog-dev \
    libzookeeper-mt-dev \
    zookeeperd \
    libmuduo-dev

printf '\nStarting ZooKeeper...\n'
systemctl enable --now zookeeper

printf '\nChecking installed dependencies...\n'
"$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/check-stage0.sh"
