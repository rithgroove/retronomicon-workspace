#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir=${ARKOS_BUILD_DIR:-"$root/build-aarch64"}

cmake -S "$root" -B "$build_dir" \
    -DCMAKE_TOOLCHAIN_FILE="$root/ToolChain/TC-arkos.cmake" "$@"
cmake --build "$build_dir"
cmake -E copy_directory "$root/asset" "$build_dir/bin/asset"
