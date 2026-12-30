#!/bin/sh
# Cross-build for 64-bit Windows in Docker with the DirectX driver, and test it with Wine.
# Usage: ./build-windows.sh [output directory]
# Wine and software OpenGL stand in for Windows, so this cannot prove a real GPU driver.
set -eu

if [ "${1:-}" != --inside ]; then
    root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
    out=${1:-"$root/build-windows"}
    mkdir -p "$out"
    out=$(CDPATH= cd -- "$out" && pwd)
    docker build -t retronomicon-windows - < "$root/docker/windows.Dockerfile"
    exec docker run --rm --init --user "$(id -u):$(id -g)" \
        -e CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-}" \
        -v "$root:/src:ro" -v "$out:/out" -w /src \
        retronomicon-windows sh /src/build-windows.sh --inside
fi

build=/out/build
# Wine only accepts a home folder that belongs to this user.
mkdir -p /tmp/home/.wine
mkdir -m 1777 /tmp/.X11-unix
export HOME=/tmp/home WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=" LIBGL_ALWAYS_SOFTWARE=1
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}
unset CMAKE_BUILD_PARALLEL_LEVEL

Xvfb :99 -screen 0 1280x1024x24 -nolisten tcp &
export DISPLAY=:99
# Keep one server running, so that each test does not start its own.
wineserver -p
wineboot -i

# Link the compiler's runtime statically, so the programs need only Windows itself.
cmake -S /src -B "$build" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=/src/ToolChain/TC-mingw.cmake \
    -DCMAKE_CROSSCOMPILING_EMULATOR=wine \
    -DCMAKE_EXE_LINKER_FLAGS=-static \
    -DRETRONOMICON_GRAPHICS_BACKEND=DIRECTX
cmake --build "$build" --parallel "$jobs" --target all graphics-demo graphics-verification

cd /src
echo "== DirectX driver tests"
# On its own, because other windows would take the keyboard focus.
wine "$build/bin/retronomicon-directx-tests.exe"

# The rest is independent. Building runs the suites only after linking them, so run them again.
echo "== Test suites, framebuffer checks, demo and games"
names=
check() {
    name=$1
    shift
    names="$names $name"
    (timeout 120 wine "$@" > "/out/$name.log" 2>&1; echo $? > "/out/$name.status") &
}
rm -f /out/*.status
for suite in "$build"/bin/*tests.exe; do
    suite=$(basename "$suite" .exe)
    [ "$suite" = retronomicon-directx-tests ] || check "$suite" "$build/bin/$suite.exe"
done
check graphics-verification "$build/bin/graphics-verification.exe"
check graphics-demo "$build/bin/graphics-demo.exe" --once
check benchmark "$build/bin/graphics-demo.exe" --sprites 2000
check conversation-example "$build/bin/conversation-example.exe" --once
check rooftop-scoop "$build/bin/rooftop-scoop.exe" --once
failed=
for name in $names; do
    while [ ! -s "/out/$name.status" ]; do sleep 0.2; done
    status=$(cat "/out/$name.status")
    rm "/out/$name.status"
    echo "-- $name (exit status $status)"
    cat "/out/$name.log"
    [ "$status" = 0 ] || failed="$failed $name"
done
wineserver -k || true
if [ -n "$failed" ]; then
    echo "Failed:$failed" >&2
    exit 1
fi
echo "Windows programs ready in build/bin/. Run them from a folder that contains asset/."
