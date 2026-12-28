#!/bin/sh
# HELP: Shows the Retronomicon logo for five seconds and saves graphics.log
# ICON: retronomicon
# GRID: Retronomicon

. /opt/muos/script/var/func.sh

APP_BIN="graphics-demo"
SETUP_APP "$APP_BIN" ""

# muOS mounts the application here from whichever SD card holds it.
cd /run/muos/storage/application/Retronomicon || exit 1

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
