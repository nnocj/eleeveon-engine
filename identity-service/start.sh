#!/bin/bash

set -eu

echo "[Eleeveon Accounts] Container entry point reached"

echo "[Eleeveon Accounts] Checking memory limit"

if [ -r /sys/fs/cgroup/memory.max ]; then
    cat /sys/fs/cgroup/memory.max
elif [ -r /sys/fs/cgroup/memory/memory.limit_in_bytes ]; then
    cat /sys/fs/cgroup/memory/memory.limit_in_bytes
fi

echo "[Eleeveon Accounts] Checking Java runtime"

java -version

echo "[Eleeveon Accounts] Checking Keycloak version"

/opt/keycloak/bin/kc.sh --version

echo "[Eleeveon Accounts] Launching Keycloak"

exec /opt/keycloak/bin/kc.sh "$@"
