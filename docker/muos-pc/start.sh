#!/bin/sh
# Runs inside the container. Combines the muOS image's own files (/image) with the menu
# built for x86-64 (/menu), then stands in for muOS's script/mux/frontend.sh.
apps=/opt/muos/share/application

cp -r /image/opt/muos /opt/muos
rm -rf /opt/muos/frontend/module/muxfrontend /opt/muos/frontend/lib
cp -r /menu/lib /opt/muos/frontend/lib
cp /menu/module/muxfrontend /opt/muos/frontend/module/
cp -rn /image/usr/share/fonts /usr/share/ 2>/dev/null
cp -r /apps/. "$apps/"
mkdir -p /run/muos /opt/muos/log /mnt/mmc/MUOS/application /mnt/mmc/ROMS /mnt/sdcard /mnt/boot
ln -s /opt/muos/share /run/muos/storage

export HOME=/root SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=x11
openbox --config-file /opt/muos-pc/openbox.xml >/dev/null 2>&1 &
export LD_LIBRARY_PATH=/opt/muos/frontend/lib

failures=0
echo launcher >/run/muos/action
while :; do
    action=$(cat /run/muos/action 2>/dev/null)
    action=${action:-launcher}
    echo "[menu] $action"
    next=$action
    case "$action" in
        app)
            app=$(cat /run/muos/application)
            name=$(basename "$app")
            # Pick up a rebuilt program without restarting the menu.
            [ -d "/apps/$name" ] && cp -r "/apps/$name/." "$apps/$name/"
            echo "[app] $name"
            # muOS prepares the environment the same way before it runs the launcher.
            (
                . /opt/muos/script/var/func.sh
                . /opt/muos/script/var/retro.sh
                SETUP_APP
                "$app/mux_launch.sh" "$app"
            )
            echo "[app] $name exited with $?"
            cat "$app/graphics.log" "$app/game.log" 2>/dev/null
            rm -f /run/muos/governor /run/muos/controller
            echo appmenu >/run/muos/action
            continue
            ;;
        appmenu) next=app ;;
        reboot | shutdown) exit 0 ;;
    esac

    rm -f /run/muos/safe_quit
    echo "$next" >/run/muos/action
    # Some muOS tools crash here, such as Archive Manager. Return to the menu unless it
    # keeps failing.
    if /opt/muos/frontend/module/muxfrontend; then
        failures=0
    else
        failures=$((failures + 1))
        echo "[menu] crashed ($failures in a row)"
        [ "$failures" -ge 5 ] && exit 1
        echo launcher >/run/muos/action
    fi
done
