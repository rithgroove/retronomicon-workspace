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

## Write a story

Edit `story/the_scoop.json`. See the
[conversation guide](https://github.com/rithgroove/retronomicon-workspace/wiki/Conversation-Guide)
for the format. The game prints a message for a missing file or a line too long for its box.
