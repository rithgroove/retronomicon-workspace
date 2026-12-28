#!/bin/sh
# Cross-build the SDL demo in Docker, test it with QEMU, and package it for muOS.
# Usage: ./build-muos.sh [output directory]
# MAX_GLIBC is the newest glibc version the device provides.
set -eu

max_glibc=${MAX_GLIBC:-2.31}

if [ "${1:-}" != --inside ]; then
    root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
    out=${1:-"$root/build-muos"}
    mkdir -p "$out"
    out=$(CDPATH= cd -- "$out" && pwd)
    docker build -t retronomicon-arm64 -f "$root/docker/arm64.Dockerfile" "$root/docker"
    exec docker run --rm --user "$(id -u):$(id -g)" -e MAX_GLIBC="$max_glibc" \
        -v "$root:/src:ro" -v "$out:/out" -w /src \
        retronomicon-arm64 sh /src/build-muos.sh --inside
fi

prefix=/usr/aarch64-linux-gnu
build=/out/build
app=/out/Retronomicon

# Link the C++ runtime statically, so the device only has to supply glibc and SDL2.
cmake -S /src -B "$build" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=/src/ToolChain/TC-arkos.cmake \
    "-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-aarch64;-L;$prefix;-E;LD_LIBRARY_PATH=$build/lib" \
    "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc" \
    -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DSDL2TTF_VENDORED=ON \
    -DBUILD_SHARED_LIBS=OFF -DSDL_SHARED=ON -DSDL_STATIC=ON
# This also runs the test suites under QEMU.
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}" \
    --target all graphics-demo graphics-verification

rm -rf "$app"
cmake --install "$build" --component graphics-device --prefix "$app"
cp /src/examples/graphics-demo/mux_launch.sh "$app/"
chmod +x "$app/mux_launch.sh"

export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software
emulate() { qemu-aarch64 -L "$prefix" -E "LD_LIBRARY_PATH=$build/lib" "$@"; }
echo "== Framebuffer checks"
emulate "$build/bin/graphics-verification"
echo "== Packaged demo"
(cd "$app" && emulate ./graphics-demo --device)

echo "== Runtime requirements"
readelf -d "$app/graphics-demo" | grep NEEDED
needs() { readelf -V "$app/graphics-demo" | grep -o "$1_[0-9][0-9.]*" | sort -uV | tail -n 1; }
glibc=$(needs GLIBC)
echo "Newest symbol: $glibc (limit GLIBC_$max_glibc)"
if [ "$(printf '%s\n' "$glibc" "GLIBC_$max_glibc" | sort -V | tail -n 1)" != "GLIBC_$max_glibc" ]; then
    echo "The demo needs a newer glibc than the device provides." >&2
    exit 1
fi
if [ -n "$(needs GLIBCXX)" ]; then
    echo "The demo unexpectedly depends on the device's libstdc++." >&2
    exit 1
fi

(cd /out && rm -f Retronomicon-muos.zip && cmake -E tar cf Retronomicon-muos.zip --format=zip Retronomicon)
echo "Package ready: Retronomicon/ and Retronomicon-muos.zip"
