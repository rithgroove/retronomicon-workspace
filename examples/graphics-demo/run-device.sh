#!/bin/sh
# Run from any directory and preserve diagnostics even if the loader fails.
set -eu
cd "$(dirname "$0")"
uname -srm
if [ -r /etc/os-release ]; then
    grep '^PRETTY_NAME=' /etc/os-release || true
fi
if [ -r /proc/device-tree/model ]; then
    tr -d '\000' < /proc/device-tree/model
    echo
fi
if command -v getconf >/dev/null; then
    getconf GNU_LIBC_VERSION || true
fi
exec ./graphics-demo --device
