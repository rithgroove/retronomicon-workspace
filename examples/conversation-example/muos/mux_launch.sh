#!/bin/sh
# HELP: A short story about a reporter, with two endings
# ICON: the_scoop
# GRID: The Scoop

. /opt/muos/script/var/func.sh

SETUP_APP "conversation-example" ""

# muOS mounts the application here from whichever SD card holds it.
cd "/run/muos/storage/application/The Scoop" || exit 1

# The menu's music would play over the game's.
killall -q playbgm.sh mpg123 2>/dev/null

{
    echo "board: $(GET_VAR "device" "board/name")"
    cat /opt/muos/config/system/version /opt/muos/config/version.txt 2>/dev/null
    env | grep '^SDL_'
    ./conversation-example --fullscreen
    echo "exit status: $?"
} >game.log 2>&1
