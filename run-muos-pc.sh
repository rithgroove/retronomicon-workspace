#!/usr/bin/env bash
# Build the SDL demo and the example game for this PC and open them inside muOS's own menu, in a window.
# Usage: ./run-muos-pc.sh [--build-only]
# Extra muOS application folders in build-muos-pc/apps/ are installed too.
set -euo pipefail

# One muOS release and the menu source that goes with it. Change them together.
image_url=https://github.com/MustardOS/release/releases/download/2612_SUPERNOVA_LFM/Low-Fat-Mustard_RG35XX-H_2612_SUPERNOVA-3b415fa0b.img.xz
image_sha256=9a314bfba293c23322e8153334ec0871d76b30a18b68223ee52a01e59e7b82e3
menu_url=https://github.com/MustardOS/frontend
menu_commit=bba9da629b7519802a0851dc9bd025b21bfac62e

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
out=$root/build-muos-pc
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}

for tool in docker curl git Xephyr; do
    command -v "$tool" >/dev/null || {
        echo "Missing $tool. On Debian or Ubuntu, Xephyr is in xserver-xephyr." >&2
        exit 1
    }
done
mkdir -p "$out/apps"

in_container() { # directory, command...
    local dir=$1
    shift
    docker run --rm --init --network "${network:-none}" --user "$(id -u):$(id -g)" -e HOME=/tmp \
        -v "$root:/src:ro" -v "$out:/out" -w "$dir" retronomicon-muos-pc "$@"
}

echo "== Container"
docker build -q -t retronomicon-muos-pc "$root/docker/muos-pc"

if [ ! -d "$out/image" ]; then
    echo "== muOS image (244 MB download)"
    rm -rf "$out/image.tmp"
    mkdir "$out/image.tmp"
    curl -fL --retry 3 --progress-bar -o "$out/image.tmp/img.xz" "$image_url"
    echo "$image_sha256  $out/image.tmp/img.xz" | sha256sum --check --quiet
    # Keep only the files the menu needs from the largest partition, the root filesystem.
    in_container /out/image.tmp bash -euc '
        xz -dT0 img.xz
        read -r start size < <(sfdisk -J img | jq -r \
            ".partitiontable.partitions | max_by(.size) | \"\(.start) \(.size)\"")
        dd if=img of=root.ext4 bs=1M iflag=skip_bytes,count_bytes \
            skip=$((start * 512)) count=$((size * 512)) status=none
        mkdir -p files/opt files/usr/share
        debugfs -R "rdump /opt/muos files/opt" root.ext4 >extract.log 2>&1
        debugfs -R "rdump /usr/share/fonts files/usr/share" root.ext4 >>extract.log 2>&1
        test -f files/opt/muos/script/var/func.sh'
    mv "$out/image.tmp/files" "$out/image"
    rm -rf "$out/image.tmp"
fi

if [ ! -d "$out/menu" ]; then
    echo "== muOS menu (log: build-muos-pc/menu.log)"
    rm -rf "$out/menu-src"
    git init -q "$out/menu-src"
    git -C "$out/menu-src" fetch -q --depth 1 "$menu_url" "$menu_commit"
    git -C "$out/menu-src" checkout -q FETCH_HEAD
    # Of the bundled libraries, the menu needs only these two. Their build scripts
    # download the sources and verify the checksums, so this step has network access.
    make_menu=(make DEVICE=NATIVE BUILD=release)
    if ! { network=bridge in_container /out/menu-src env SKIP_CHECKS=1 "${make_menu[@]}" \
        EXTERNAL_BUILD="external/build.sh ffmpeg mojibake" "-j$jobs" dep-module &&
        in_container /out/menu-src env SKIP_CHECKS=1 "${make_menu[@]}" \
            EXTERNAL_BUILD=true -o prebuild muxfrontend; } \
        >"$out/menu.log" 2>&1; then
        tail -n 20 "$out/menu.log" >&2
        exit 1
    fi
    test -x "$out/menu-src/bin/module/muxfrontend"
    mv "$out/menu-src/bin" "$out/menu"
    rm -rf "$out/menu-src"
fi

echo "== Retronomicon (log: build-muos-pc/demo.log)"
# Naming the target system selects the same relocatable package as the handheld build.
# CMake 4 needs the policy setting to accept the bundled SDL2.
if ! in_container /src sh -euc '
    cmake -S /src -B /out/build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
        -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
        "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc" \
        -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER \
        -DSDL2TTF_VENDORED=ON \
        -DBUILD_SHARED_LIBS=OFF -DSDL_SHARED=ON -DSDL_STATIC=ON
    cmake --build /out/build --parallel "$1" --target graphics-demo conversation-example rooftop-scoop
    cmake --install /out/build --component graphics-device --prefix /out/apps/Retronomicon
    cmake --install /out/build --component conversation-example --prefix "/out/apps/The Scoop"
    cmake --install /out/build --component rooftop-scoop --prefix "/out/apps/Rooftop Scoop"
    cp /src/examples/graphics-demo/mux_launch.sh /out/apps/Retronomicon/
    chmod +x /out/apps/Retronomicon/mux_launch.sh' sh "$jobs" >"$out/demo.log" 2>&1; then
    tail -n 20 "$out/demo.log" >&2
    exit 1
fi
[ "${1:-}" != --build-only ] || exit 0

[ -n "${DISPLAY:-}" ] || { echo "No display to open the window on." >&2; exit 1; }
name=retronomicon-muos-pc-$$
xephyr= container=
cleanup() {
    docker stop -t 2 "$name" >/dev/null 2>&1 || true
    [ -z "$xephyr" ] || kill "$xephyr" 2>/dev/null || true
}
trap cleanup EXIT
trap 'exit 130' INT TERM

# Xephyr picks a free display number and reports it once it is ready.
rm -f "$out/display"
Xephyr -displayfd 3 -screen 640x480 -nolisten tcp -ac -title "muOS on PC" \
    3>"$out/display" >"$out/xephyr.log" 2>&1 &
xephyr=$!
for _ in {1..50}; do
    [ ! -s "$out/display" ] || break
    sleep 0.1
done
display=$(cat "$out/display")
[ -n "$display" ] || { echo "Xephyr did not start. See $out/xephyr.log." >&2; exit 1; }

docker run --rm --init --name "$name" --network none --cap-drop ALL \
    -e "DISPLAY=:$display" -v "/tmp/.X11-unix/X$display:/tmp/.X11-unix/X$display" \
    -v "$out/image:/image:ro" -v "$out/menu:/menu:ro" -v "$out/apps:/apps:ro" \
    retronomicon-muos-pc sh /opt/muos-pc/start.sh >"$out/run.log" 2>&1 &
container=$!

cat <<EOF
== muOS is opening in a window. Close the window or press Ctrl+C here to stop.
   Arrows or WASD: move   L: A (select)   K: B (back)   I/J: X/Y   H/F: Start/Select
   Retronomicon, The Scoop and Rooftop Scoop are under Applications. The Scoop uses the arrows,
   Enter and Escape. After changing code, run
   ./run-muos-pc.sh --build-only and open it again. Log: build-muos-pc/run.log
EOF
wait -n "$xephyr" "$container" || true
