#!/bin/sh
# HELP: Press every button, then wait 10 seconds. Saves graphics.log
# ICON: retronomicon
# GRID: Retronomicon

. /opt/muos/script/var/func.sh

if command -v SETUP_APP >/dev/null; then
    SETUP_APP "graphics-demo" ""
else
    # muOS 2502 has no SETUP_APP, so do what its own applications do.
    echo app >/tmp/act_go
    SET_VAR "system" "foreground_process" "graphics-demo"
    if [ "$(GET_VAR "device" "board/hdmi")" = 1 ] && [ "$(cat "$(GET_VAR "device" "screen/hdmi")")" = 1 ]; then
        SDL_HQ_SCALER=2 SDL_ROTATION=0 SDL_BLITTER_DISABLED=1
    else
        SDL_HQ_SCALER="$(GET_VAR "device" "sdl/scaler")"
        SDL_ROTATION="$(GET_VAR "device" "sdl/rotation")"
        SDL_BLITTER_DISABLED="$(GET_VAR "device" "sdl/blitter_disabled")"
    fi
    SDL_GAMECONTROLLERCONFIG="$(grep "muOS-Keys" /usr/lib/gamecontrollerdb.txt)"
    export SDL_HQ_SCALER SDL_ROTATION SDL_BLITTER_DISABLED SDL_GAMECONTROLLERCONFIG
fi

cd "$(dirname "$0")" || exit 1

{
    # Record the runtime first, so the log is useful even if the demo cannot start.
    echo "board: $(GET_VAR "device" "board/name")"
    cat /opt/muos/config/system/version /opt/muos/config/version.txt 2>/dev/null
    for libc in /lib/libc.so.6 /lib64/libc.so.6 /usr/lib/libc.so.6; do
        [ -e "$libc" ] && "$libc" | head -n 1 && break
    done
    ls -l /usr/lib/libSDL2-2.0.so* /usr/lib/libstdc++.so* 2>/dev/null
    env | grep '^SDL_'
    sh ./run-device.sh
    echo "exit status: $?"
} >graphics.log 2>&1
