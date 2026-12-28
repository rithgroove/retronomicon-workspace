#!/bin/sh
# HELP: A short story about a reporter, with two endings
# ICON: the_scoop
# GRID: The Scoop

. /opt/muos/script/var/func.sh

if command -v SETUP_APP >/dev/null; then
    SETUP_APP "conversation-example" ""
else
    # muOS 2502 has no SETUP_APP, so do what its own applications do.
    echo app >/tmp/act_go
    SET_VAR "system" "foreground_process" "conversation-example"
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

# The menu's music would play over the game's.
if command -v STOP_BGM >/dev/null; then STOP_BGM; else killall -q playbgm.sh mpg123 2>/dev/null; fi

{
    echo "board: $(GET_VAR "device" "board/name")"
    cat /opt/muos/config/system/version /opt/muos/config/version.txt 2>/dev/null
    env | grep '^SDL_'
    ./conversation-example --fullscreen
    echo "exit status: $?"
} >game.log 2>&1
