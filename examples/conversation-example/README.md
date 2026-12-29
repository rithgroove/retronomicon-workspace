# conversation-example

A short visual novel built on `GameEngine`: a splash screen, a menu and two stories.
"The Scoop" has two endings. "Interview" plays `asset/conversation/conversation.json`.

`game.cpp` and the stories are shared by every driver. Only `main.cpp` picks SDL or OpenGL.
The tests play the whole game with fake devices, so they run in every build.

## Play

From the workspace root:

```sh
cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER
cmake --build build-sdl
./build-sdl/bin/conversation-example
```

For OpenGL, use `OPENGL` with `OPENAL`. Add `--fullscreen` to fill the screen.

Use `--story scoop` or `--story interview` as the first option to skip the splash and menu.
Escape or gamepad B still returns to the menu. Add `--once` to render one frame and exit.
For example, to check the Interview scene without a display in an SDL build with audio disabled, run

```sh
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build-sdl/bin/conversation-example --story interview --once
```

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Select | Up, Down | D-pad |
| Continue or choose | Enter, Space | A |
| Back to the menu | Escape | B |

## Install a folder that runs on its own

```sh
cmake -S . -B build-game -DCMAKE_BUILD_TYPE=Release \
  -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER \
  -DBUILD_SHARED_LIBS=OFF -DSDL_SHARED=ON -DSDL_STATIC=ON -DSDL2TTF_VENDORED=ON
cmake --build build-game --target conversation-example
cmake --install build-game --component conversation-example --prefix "$PWD/build-game/game"
./build-game/game/conversation-example
```

The other PC needs a glibc and C++ runtime at least as new as the build machine's.

## Install on a muOS handheld

`./build-muos.sh` in the workspace root creates `build-muos/The Scoop/`. Copy that folder to
`MUOS/application/` on the SD card, then open Applications and start The Scoop. Leave with
Exit in its menu. `game.log` in the same folder records the firmware, screen, sound driver and
gamepad. Quote the folder name in a shell, because it contains a space.

The menu icon is `muos/glyph/the_scoop.png`. muOS draws only its shape, in the theme's colour.

## Write a story

Edit `story/the_scoop.json`. See the
[conversation guide](https://github.com/rithgroove/retronomicon-workspace/wiki/Conversation-Guide)
for the format. The game prints a message for a missing file or a line too long for its box.
