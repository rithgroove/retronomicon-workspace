# retronomicon-workspace

Retronomicon workspace repository for the core engine, optional gameplay
modules, and selectable graphics/audio backends.

For a concise handoff of what currently builds, what is scaffolded, and what
should happen next, see `docs/status.md`.

## Layout

- `retronomicon/`: backend-neutral engine core, public interfaces, and tests.
- `retronomicon/core/` contains the independent math and asset library.
- `retronomicon-graphics/` checks out [retronomicon-graphic](https://github.com/rithgroove/retronomicon-graphic) for shared drawing commands, the rendering server and texture caching.
- `retronomicon-input/` provides [standalone action mapping, key names and input state](retronomicon-input/README.md) through `Retronomicon::Input`.
- `drivers/graphics/sdl/`: SDL window, renderer, texture, font asset, and raw input backend.
- `drivers/graphics/opengl/`: OpenGL/GLFW window, renderer, texture, font asset, and raw input backend.
- `drivers/graphics/vulkan/`: [Vulkan sprite renderer](drivers/graphics/vulkan/README.md) with SDL window and surface creation.
- `drivers/graphics/directx/`: [Direct3D 11 driver](drivers/graphics/directx/README.md) for Windows with window, renderer, texture, font asset, and raw input backend.
- [`retronomicon-scripting/`](retronomicon-scripting/README.md) provides optional Lua or Python gameplay scripts and a headless example.
- `retronomicon-audio/`: audio backend targets for SDL_mixer, OpenAL, and XAudio2 scaffold.
- `retronomicon-conversation/`: backend-neutral visual-novel conversation data and traversal module.
- `retronomicon-platformer/`: platformer module: collision, movement, level files and the scene that plays a level.
- `retronomicon-platformer-demo/`: small platformer on SDL or OpenGL ([how to play](retronomicon-platformer-demo/README.md)).
- `retronomicon-card-battle/`: card battle module.
- `examples/graphics-demo/` draws the same layered scene with SDL, OpenGL, Vulkan or DirectX.
- `examples/conversation-console/`: backend-neutral conversation data example.
- `examples/conversation-example/`: short visual novel with two endings, on SDL or OpenGL ([how to play](examples/conversation-example/README.md)).
- `examples/rooftop-scoop/`: one game from both gameplay modules, a story followed by the platformer level ([how to play](examples/rooftop-scoop/README.md)).
- `sandbox/`: legacy sample app; opt in while it is migrated to backend-neutral APIs.
- `asset/`: shared runtime assets for examples.

## Library manifest and CMake targets

[retronomicon-libraries.json](retronomicon-libraries.json) catalogs the libraries
available to games. Use `libraries` to look up a feature and follow its
`dependencies` by ID. Each `repository` is a checkout path and a key into
`repositories`, which stores its Git URL, version and pinned revision. For example,
`core` and `engine` use the same checkout. Core builds from its `core/` subdirectory.
A repository value of `.` refers to sources in this workspace, such as the scripting module.

| Feature | Public link targets |
| --- | --- |
| Foundation | `Retronomicon::Core`, `Retronomicon::Graphics`, `Retronomicon::Input` |
| Engine | `Retronomicon::Engine` |
| Gameplay | `Retronomicon::Conversation`, `Retronomicon::Platformer` |
| Graphics drivers | `Retronomicon::SDL`, `Retronomicon::OpenGL`, `Retronomicon::Vulkan`, `Retronomicon::DirectX` |
| Scripting | `Retronomicon::Lua` or `Retronomicon::Python` via `Retronomicon::Scripting` |
| Audio players | `Retronomicon::SDLMixer`, `Retronomicon::OpenAL` |
| Scaffolds and placeholders | `Retronomicon::XAudio2` |
| Legacy and example libraries | `Retronomicon::CardBattle`, `Retronomicon::PlatformerDemo` |

Use the manifest's `target` in `target_link_libraries`. The workspace includes
[RetronomiconTargets.cmake](cmake/RetronomiconTargets.cmake) after adding the
modules. A separate project can include that file after adding the corresponding
concrete targets. Core, Graphics and Input also supply their aliases directly.
The existing `buildTarget` names still work with `cmake --build ... --target`
except for interface-only libraries, which have no build step.

For a game with a graphics driver and optional sound, link the selected
backends through the workspace aliases. Each alias exists only when its
selector is set to a backend other than `NONE`.

```cmake
target_link_libraries(my_game PRIVATE Retronomicon::Engine Retronomicon::GraphicsBackend)
if(TARGET Retronomicon::Audio)
    target_link_libraries(my_game PRIVATE Retronomicon::Audio)
endif()
```

### Fetch a selection

From a non-recursive Git checkout, use Python 3.9+ to preview the dependency
graph, then fetch and configure the selected libraries. For example, a
platformer with dialogue, SDL graphics and SDL_mixer needs these four IDs.

```sh
python3 tools/fetch_libraries.py platformer conversation sdl sdl-mixer --dry-run
python3 tools/fetch_libraries.py platformer conversation sdl sdl-mixer --configure build-game
cmake --build build-game
(cd build-game && ctest --output-on-failure)
```

Omit `--configure` to fetch only. Add `--shallow` to request depth-one clones.
The tool checks the selected pins against Git and updates only the listed
submodules. It leaves existing unrelated checkouts in place. Use a separate
build directory per selection. The defaults below still apply to a full build.

The catalog lists direct dependencies and any extra `workspaceDependencies`.
A driver can supply a target in `providesTargets`, so the resolver skips
the corresponding `fallbackSubmodules` path. It initializes `submodules`
and `nestedSubmodules` explicitly. See the workspace wiki for
[selection recipes](https://github.com/rithgroove/retronomicon-workspace/wiki/Selecting-Libraries)
and [public APIs](https://github.com/rithgroove/retronomicon-workspace/wiki/Library-API).

CMake 3.19+ checks the active aliases against the catalog at configure time.
Use Python 3.9+ to check URLs, staged revisions and dependencies with
`python3 tools/library_manifest.py`. After staging a submodule update, run
`python3 tools/library_manifest.py --update` and review the JSON diff.
The update changes repository metadata only.

Version `0.0.1` of a library is the tag `v0.0.1` in its repository. Both commands
contact GitHub and fail if a tag is missing or is not the pinned commit. To move
to a new version, push its tag, stage the submodule, set `version` in the
manifest, then run the update.

## Build

Initialize submodules first:

```sh
git submodule update --init --recursive
```

After updating an existing checkout, run the same submodule command to
initialize the graphics, input and audio submodules. Use fresh build directories because
old CMake caches can still point to paths inside graphics drivers. Build the engine from the
workspace root so it can resolve the shared graphics library.

Default build without a window or audio device:

```sh
cmake -S . -B build
cmake --build build
```

Run the conversation data example:

```sh
cmake --build build --target conversation-console
./build/bin/conversation-console
```

Select a graphics backend:

```sh
cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL
cmake -S . -B build-opengl -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL
cmake -S . -B build-vulkan -DRETRONOMICON_GRAPHICS_BACKEND=VULKAN
cmake -S . -B build-directx -DRETRONOMICON_GRAPHICS_BACKEND=DIRECTX  # Windows only
```

Select an audio backend:

```sh
cmake -S . -B build-sdl-audio \
  -DRETRONOMICON_GRAPHICS_BACKEND=SDL \
  -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER

cmake -S . -B build-openal \
  -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL \
  -DRETRONOMICON_AUDIO_BACKEND=OPENAL
```

Both audio backends work with either graphics driver or with graphics set to
`NONE`. Link the selected audio target separately. The audio module provides
SDL2 when the graphics driver does not already build it. OpenAL Soft requires
a C++20 compiler. SDL_mixer requires CMake 3.16 or newer. With audio set to `NONE`, CMake skips both audio libraries.
`XAUDIO2` is still a target scaffold.

Supported values are:

- `RETRONOMICON_GRAPHICS_BACKEND`: `NONE`, `SDL`, `OPENGL`, `VULKAN`, `DIRECTX`
- `RETRONOMICON_SCRIPTING_BACKEND`: `NONE` (default), `LUA`, `PYTHON` (CMake 3.18+, [setup and example](retronomicon-scripting/README.md))
- `RETRONOMICON_AUDIO_BACKEND`: `NONE`, `SDL_MIXER`, `OPENAL`, `XAUDIO2`

## Build core and graphics independently

The C++17 target `Retronomicon::Core` provides math and asset loading.
`Retronomicon::Graphics` links it publicly. These builds omit the ECS,
game loop, and platform drivers. Core needs the bundled stb headers.
The graphics tests also use the bundled Catch2 checkout. Outside the workspace,
set `-DRETRONOMICON_CORE_SOURCE_DIR=/path/to/retronomicon-core` when configuring
graphics. Use the repository root containing `core/` and `external/`.

```sh
cmake -S retronomicon/core -B build-foundation
cmake --build build-foundation --target retronomicon-core
cmake -S retronomicon-graphics -B build-graphics
cmake --build build-graphics
(cd build-graphics && ctest --output-on-failure)
```

Pass `-DBUILD_TESTING=OFF` to the standalone graphics configuration to skip
Catch2. Existing includes such as `retronomicon/asset/image_asset.h` and
`retronomicon/math/vec2.h` still work.

## Cross-compile for AArch64 Linux

Install CMake and a Linux AArch64 C++17 cross-toolchain. The defaults are
`aarch64-linux-gnu-gcc` and `aarch64-linux-gnu-g++`. With a distribution
cross-toolchain, run `./build-arkos.sh`. For an ArkOS release, use a compiler
and sysroot matching the device's runtime. Use a fresh build directory when
switching compilers, sysroots, or emulators.

```sh
ARKOS_BUILD_DIR=build-arkos-sdk ./build-arkos.sh \
  -DCMAKE_C_COMPILER=/path/to/sdk/bin/aarch64-linux-gnu-gcc \
  -DCMAKE_CXX_COMPILER=/path/to/sdk/bin/aarch64-linux-gnu-g++ \
  -DCMAKE_SYSROOT=/path/to/target-root
```

The sysroot is the root of the target filesystem. The script forwards CMake
options, honors `CMAKE_BUILD_PARALLEL_LEVEL`, and stages assets in `bin/asset`.
Without an emulator, the build compiles all three test executables and skips
host discovery and execution. Copy the contents of `build-aarch64/bin/`
(or the selected build's `bin/`) to the device and run from that directory.

```sh
./engine_tests
./retronomicon-graphics-tests
./retronomicon-input-tests
./retronomicon-conversation-tests
./conversation-console
```

For an emulated check on Linux with QEMU user mode and a Debian-style
AArch64 runtime, use the following commands. Adjust the `-L` directory to
the prefix containing the target's `lib/ld-linux-aarch64.so.1`.

```sh
ARKOS_BUILD_DIR=build-qemu ./build-arkos.sh \
  '-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-aarch64;-L;/usr/aarch64-linux-gnu'
(cd build-qemu && ctest --output-on-failure)
```

See [the portability baseline](docs/status.md#phase-0-portability-baseline)
for the verified configurations and device limitations.

## Package the SDL demo for muOS

This needs only Docker on an x86-64 machine. It cross-builds against glibc 2.31,
runs the test suites, `graphics-verification`, and the packaged demo under QEMU,
then checks that the package does not need a newer glibc.

```sh
./build-muos.sh
```

The first run downloads the toolchain. Set `MAX_GLIBC` to check against a different
device limit. To test on a handheld running muOS 2601.0 or newer:

1. Copy the `build-muos/Retronomicon/` folder to `MUOS/application/` on the SD card.
2. Start **Retronomicon** from Applications. The logo should be centered and undistorted,
   with its shadow behind it. Take a photo.
3. Press each button once: D-pad, A, B, X, Y, L1, R1, L2, R2, Select, Start and Menu.
   Nothing changes on the screen. The demo closes 10 seconds after the last press.
4. Copy `graphics.log` back from the same folder. It records the board, muOS version,
   libc, SDL version, video driver, renderer, output size, gamepad mapping and each button
   press, even if the demo fails.

The example game in `build-muos/The Scoop/` installs the same way and writes `game.log`
([details](examples/conversation-example/README.md#install-on-a-muos-handheld)).
So does the combined game in `build-muos/Rooftop Scoop/`.

## Preview the demo in the muOS menu on a PC

This opens muOS's own menu in a 640 × 480 window with the demo and the example game installed. It needs an
x86-64 Linux desktop with Docker, curl, git and Xephyr (`xserver-xephyr` on Debian or Ubuntu).

```sh
./run-muos-pc.sh
```

The first run downloads a 244 MB muOS image and builds the menu, which takes several
minutes. Open Applications, then Retronomicon. Move with the arrow keys, select with L
and go back with K. After changing code, run `./run-muos-pc.sh --build-only` and open the
program again. Other muOS application folders can go in `build-muos-pc/apps/`, but their
programs must be built for x86-64.

This checks the package layout, the launcher and the picture at 640 × 480. It cannot check
the handheld's graphics driver, buttons, sound or speed. Some of muOS's own tools, such as
Archive Manager, crash here because the rest of the system is missing. Press K to return.

## Stage the SDL demo for ARM64 Linux

Use a compiler and sysroot matched to the device. Set `SDK` to the toolchain
directory and `SYSROOT` to the target filesystem. The following configuration
links the engine statically and uses the device's shared SDL2 for video.
Keep both SDL library targets enabled for the bundled dependencies.

```sh
cmake -S . -B build-device \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/ToolChain/TC-arkos.cmake" \
  -DCMAKE_C_COMPILER="$SDK/bin/aarch64-linux-gnu-gcc" \
  -DCMAKE_CXX_COMPILER="$SDK/bin/aarch64-linux-gnu-g++" \
  -DCMAKE_SYSROOT="$SYSROOT" \
  -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DSDL2TTF_VENDORED=ON \
  -DBUILD_SHARED_LIBS=OFF -DSDL_SHARED=ON -DSDL_STATIC=ON
cmake --build build-device --target graphics-demo
cmake --install build-device --component graphics-device --prefix "$PWD/build-device/device"
```

Copy the entire `device/` directory to the handheld. From a session with
display access, run `sh device/run-device.sh > graphics.log 2>&1`. The launcher
records system and SDL details, displays the 800 × 450 scene fullscreen, logs each
gamepad button press, and exits after 10 seconds without one. Check that the logo is centered, its
proportions are preserved, and the shadow appears behind it. Save the log,
device model, firmware version, and visual result together. If the loader fails,
compare `readelf -V build-device/device/graphics-demo` with the device runtime.

For an emulated smoke test, use the build's SDL library and a QEMU prefix
containing the target loader. This runs without a physical display.

```sh
(cd build-device/device && SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
  qemu-aarch64 -L "$QEMU_PREFIX" -E LD_LIBRARY_PATH=../lib ./graphics-demo --device)
```

## Compare graphics drivers

Use a machine with a display and the development headers for your window
system. These commands use the bundled FreeType library with SDL.

```sh
cmake -S . -B build-demo-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DSDL2TTF_VENDORED=ON
cmake --build build-demo-sdl --target graphics-demo
./build-demo-sdl/bin/graphics-demo --once

cmake -S . -B build-demo-gl -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL
cmake --build build-demo-gl --target graphics-demo
./build-demo-gl/bin/graphics-demo --once
```

On X11-only Linux systems, add `-DGLFW_BUILD_WAYLAND=OFF` to the OpenGL
configuration. Omit `--once` to keep the window open. Look for the centered
logo above a translucent shadow. Both drivers use the same command queue.
The demo uses two ECS sprites and the transparent `asset/image/retronomicon_logo_v2.png`.
The shadow is submitted second and drawn first because it has a lower layer.

To check the rendered pixels, run the verification target in each configured
build directory. It requires a display and runs separately from headless CTest.

```sh
cmake --build build-demo-sdl --target graphics-verification
./build-demo-sdl/bin/graphics-verification build-demo-sdl/frame.ppm
cmake --build build-demo-gl --target graphics-verification
./build-demo-gl/bin/graphics-verification build-demo-gl/frame.ppm
```

Each run exits with a nonzero status if label opacity, cropped texture sampling,
off-center rotation, or combined tint and opacity falls outside tolerance.
The target also resizes its window, then checks letterboxing, nested clips,
two cameras, overlapping transparency in one batch, and panel seams.
It needs 100% display scaling.
Omit the PPM path to skip saving the frame. Each driver compares its 50% label
to its own opaque label because font rasterization differs between drivers.

### Draw at a fixed resolution

Call `RenderingServer::setLogicalSize(width, height)` to keep one coordinate system
at any window size. The scene is scaled, centered, and cut off at the bars.
Engine code reaches the server through `RenderManager::getRenderingServer()`.
Pass raw mouse positions to `outputToDrawing()` to get scene coordinates.

### Add cameras, UI, and clips

Attach these components to entities. Each one uses the entity's `TransformComponent`.

- `CameraComponent` centers its view on the entity. Call `setZoom()` to scale and
  `setViewport()` with fractions of the drawing area for split screen. Every enabled
  camera draws the world once. `setOrder()` decides which view is on top.
- `ScreenSpaceComponent` marks an entity and its children as UI. They ignore cameras
  and draw over the world.
- `ClipComponent` limits an entity and its children to a rectangle. Nested clips intersect.

A scene without a camera draws as before. `graphics-demo --views` shows two cameras.
For drawing outside the ECS, use `beginView()`, `pushClip()`, and `popClip()` on
`RenderingServer`.

### Measure drawing cost

Draw a fixed scene of small sprites with vsync off and print the frame statistics
and median frame time. The default count is 2,000. Add `--interleaved` to change
texture on every sprite, which prevents batching. Configure with `-DCMAKE_BUILD_TYPE=RelWithDebInfo` and
run one benchmark at a time.

```sh
./build-demo-sdl/bin/graphics-demo --sprites 2000
./build-demo-gl/bin/graphics-demo --sprites 2000 --interleaved
```

### Queue a component draw

Custom `Renderable` components implement `void submit(RenderingServer& server) const`
in place of `render(shared_ptr<IRenderer>)`. Call the protected `submitQuad` helper
with the texture, source, destination, rotation, and optional tint.
`RenderSystem` visits parents before children and skips invisible subtrees.
Use `hide()` to suppress one component. Set `setLayer()` and `setZIndex()` for
explicit ordering. Equal keys preserve submission order. The engine owns
the frame boundaries and presents once after collecting all draws.

## Optional Modules

Legacy modules and examples are off by default, except the backend-neutral
conversation library and console example:

```sh
cmake -S . -B build \
  -DRETRONOMICON_GRAPHICS_BACKEND=SDL \
  -DRETRONOMICON_BUILD_CARD_BATTLE=ON \
  -DRETRONOMICON_BUILD_SANDBOX=ON
```

The current `sandbox/` code still uses older SDL-specific headers and needs API
migration before it can serve as a backend-neutral example.

See [retired sources](docs/status.md#retired-sources) for the last revisions
with the graphical conversation scene and input code. The active public API is
`retronomicon/conversation/...`, with tests in `retronomicon-conversation/tests/`.

## Conversation Reference

`~/Desktop/project-yuzu` is the reference project for the conversation engine.
The useful pieces are:

- `asset/conversation/conversation.json`: node/background schema.
- `asset/conversation/characters.json`: character database entry point.
- `sandbox-opengl/main_conv.cpp`: minimal console traversal reference.
- `retronomicon-conversation/`: active conversation loader, validation, and traversal state.
- `examples/graphics-demo/` draws the same layered scene with SDL, OpenGL, Vulkan or DirectX.
- `examples/conversation-console/`: active workspace console traversal target using the module API.
- `sandbox/main.cpp` in this workspace: older graphical flow that loads
  characters, registers `ConversationCharacterModuleLoader`, loads conversation
  JSON as a text asset, and registers the scene.

The next code step is to add a graphical `conversation-example` target that
adapts `ConversationDocument` and `ConversationState` to the selected
graphics/audio backends.

## Verification

The core engine uses Catch2 tests in `retronomicon/tests/`. The conversation
module has Catch2 tests in `retronomicon-conversation/tests/`. Graphics tests live in
`retronomicon-graphics/tests/`. Input tests live in `retronomicon-input/tests/`.
These suites run after linking in native builds.

```sh
cmake --build build --target engine_tests
cmake --build build --target retronomicon-graphics-tests
cmake --build build --target retronomicon-input-tests
cmake --build build --target retronomicon-conversation-tests
```

Backend smoke checks used for the current workspace state:

```sh
cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL
cmake --build build-sdl --target retronomicon-sdl

cmake -S . -B build-opengl -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL
cmake --build build-opengl --target retronomicon-opengl

cmake -S . -B build-vulkan -DRETRONOMICON_GRAPHICS_BACKEND=VULKAN
cmake --build build-vulkan --target retronomicon-vulkan graphics-demo vulkan-verification
# Requires a display and Vulkan loader
./build-vulkan/bin/vulkan-verification
./build-vulkan/bin/graphics-demo --once

# DirectX, cross-built in Docker and run under Wine
./build-windows.sh
```

## Credits

- Font: Manaspace by Cody Boisclair.
- Sprite: Building2 from City Mega Pack by GrafxKid.
- Sprite: Miho by rithgroove and ceteee21.
- Sound: Funny Swish by Freesound Community.
- Sound: Background Music by DesiFreeMusic.
- UI: 9 Slice menu asset by Kenney.
- Background: Free Visual Novel Background by Potato Master.
