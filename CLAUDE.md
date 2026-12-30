# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Retronomicon is a C++17 game engine workspace. The goal is portable graphics across operating systems and CPU architectures, including ARM. Read [AGENTS.md](AGENTS.md) for naming, test, and commit conventions. [docs/status.md](docs/status.md) records build results and known constraints.

Consult [retronomicon-libraries.json](retronomicon-libraries.json) for library dependencies, repository revisions and CMake targets. See the [manifest guide](README.md#library-manifest-and-cmake-targets) before changing pins or aliases.

For a game-specific checkout, preview the library IDs with `python3 tools/fetch_libraries.py input --dry-run`. Replace `input` with the requested IDs and use `--configure build-game` instead of `--dry-run` to fetch and configure them. See the workspace wiki pages [Game Development Guide](https://github.com/rithgroove/retronomicon-workspace/wiki/Game-Development-Guide), [Selecting Libraries](https://github.com/rithgroove/retronomicon-workspace/wiki/Selecting-Libraries) and [Library API](https://github.com/rithgroove/retronomicon-workspace/wiki/Library-API).

## Build and test

Requires CMake 3.15 or newer and a C++17 compiler. On Debian or Ubuntu, the SDL and OpenGL drivers also need the window system headers: `libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxinerama-dev libgl-dev`. Without them SDL still builds, but fails at startup with "No available video device". Add `-DGLFW_BUILD_WAYLAND=OFF` for OpenGL if the Wayland headers are missing.

The first workstation kept CMake, X11 headers, and the ARM64 toolchain in `/tmp/retro-*`. Do not expect them on another machine.

```sh
git submodule update --init --recursive   # fresh clone
cmake -S . -B build-native                # headless: no graphics or audio backend
cmake --build build-native                # also runs every test suite after linking
(cd build-native && ctest --output-on-failure)
```

A failing test fails the build, because each suite runs as a post-build step. Use a fresh build directory when changing backend, compiler, or sysroot. Caches from before the driver move point to old paths.

Run a single test by its Catch2 name or tag. CTest names are the `TEST_CASE` descriptions, not file or target names.

```sh
cmake --build build-native --target engine_tests
./build-native/bin/engine_tests "GameEngine tick*"
./build-native/bin/engine_tests "[render]"
(cd build-native && ctest -R 'Atlas crops' --output-on-failure)
```

The other suites are `retronomicon-graphics-tests`, `retronomicon-conversation-tests` and `retronomicon-platformer-tests`. Builds with `SDL_MIXER` or `OPENAL` add `retronomicon-audio-tests`, and the SDL driver adds `retronomicon-sdl-tests`. `conversation-example-tests` plays the whole example game with fake devices in every build, and `platformer-demo-tests` searches the level for a way to finish it and replays that through the whole game.

Select backends with `-DRETRONOMICON_GRAPHICS_BACKEND=NONE|SDL|OPENGL|VULKAN|DIRECTX` and `-DRETRONOMICON_AUDIO_BACKEND=NONE|SDL_MIXER|OPENAL|XAUDIO2`. Audio and graphics selections are independent. SDL_mixer requires CMake 3.16 or newer. OpenAL Soft requires a C++20 compiler.

`graphics-demo` and `graphics-verification` exist for SDL, OpenGL and DirectX, and the demo also for Vulkan. They need a display and are excluded from the default build and CTest, so build them by name. After changing drawing code or a driver, run both on each driver ([commands](README.md#compare-graphics-drivers)). `graphics-verification` checks framebuffer pixels.

There is no configured linter or formatter.

## Architecture

Dependencies point one way:

```text
Retronomicon::Core (retronomicon/core/: math, asset loading)
  ← Retronomicon::Graphics (retronomicon-graphics/: queue, draw commands, texture cache)
    ← retronomicon (retronomicon/: ECS, scenes, input, game loop)
      ← drivers/graphics/*, retronomicon-audio
```

Keep platform APIs out of everything above the last line. The core and graphics libraries also [build standalone](README.md#build-core-and-graphics-independently), which checks that boundary.

- **Injection**: `GameEngine` creates no window, renderer, input, or audio device. Application code builds the driver objects and injects them. `examples/graphics-demo/main.cpp` shows the driver setup, and `retronomicon/tests/test_game_engine.cpp` shows the engine with fakes.
- **Update**: `GameEngine::tick(dt)` handles input, updates, then renders. A `Scene` is itself the root `Entity`, and it updates by running its `System` list.
- **Render**: `RenderManager` opens the frame and `RenderSystem::submitScene` walks the entity tree once per `CameraComponent`, then once for `ScreenSpaceComponent` UI, calling `Renderable::submit(RenderingServer&)`. `RenderingServer` applies the camera and clips on submit. Its `endFrame()` sorts the queue and hands each batch to `IRenderer::renderBatch`. Components never call the renderer directly.
- **Draw rules**: The sort is by view, layer, then Z-index, and is stable, so ties keep submission order. Batching only joins neighbours and must never reorder. Tint alpha is the only opacity and is applied once. Commands hold the texture reference until drawn. Hiding an entity hides its subtree, while hiding a component hides only that component.
- **Coordinates**: Drivers receive viewports and clips in output pixels from the top left and convert as needed. `IRenderer::getWidth()` is output pixels, while `RenderingServer::getWidth()` is drawing units, which differ once a logical size is set.
- **Drivers**: SDL and OpenGL are working. Vulkan draws sprites but has no fonts or input. DirectX (Direct3D 11, Windows only) has all of them, but has only run under Wine. `./build-windows.sh` cross-builds and tests it in Docker.
- **Conversation**: `retronomicon/conversation/` headers are the active, backend-neutral API (`ConversationLoader` → `ConversationDocument` → `ConversationState`). `DialogueScene` in the same module is the visual novel scene, and `examples/conversation-example/` is the game built on it.
- **Platformer**: `retronomicon-platformer/` holds the rules (`PlatformerWorld`, fixed 1/60 s steps, with `PlayerController` for movement and `PlayerAttack` for the punches) and `PlatformerScene`, which draws them. `retronomicon-platformer-demo/` is the game built on it. Its `asset/sprite/` images are not cleared for publishing, so never use or package them. `examples/rooftop-scoop/` joins the story and this level in one game, and `examples/common/run_game.h` holds the startup code of the graphical examples. [sprite-requirement.md](sprite-requirement.md) describes the art to replace the placeholders. The [plan](wiki/Platformer-Plan.md) has the design and the steps still open.

### Legacy code

- The source history table in [docs/status.md](docs/status.md#retired-sources) identifies the last revisions with the graphical conversation, menu, physics and scripting implementations. Legacy `include/retronomicon/lib/` headers still have consumers in optional modules.
- `sandbox/` and `retronomicon-card-battle/` are legacy and off by default. The sandbox still uses old SDL headers.
- Many headers in `retronomicon/include/retronomicon/{asset,math}/` only forward to `retronomicon/core/include/`. Edit the core versions.

## Submodules and publishing

The engine, shared graphics, input, each driver, audio, gameplay modules and wiki are submodules. The `retronomicon-graphics/` path tracks the `retronomicon-graphic` repository. The workspace owns `examples/` and `docs/`.

Inspect each affected submodule's branch before committing, since some check out detached. The last checkout used `remove_sdl` for the engine, `main` for SDL and OpenGL, and `master` for the wiki. Push submodule commits first, then commit their updated references on workspace `main`. Avoid `git_push.sh`: it runs `git add -A`, commits, and pushes across several repositories. Keep build directories and device logs out of Git.

## Current work: Phase 7 hardware check

The [graphics plan](wiki/Retronomicon-Graphic-refactor-plan.md) tracks phases. Phases 0–6 and 8 are complete on SDL and OpenGL, and the plan's [phase 8 breakdown](wiki/Retronomicon-Graphic-refactor-plan.md#phase-8-breakdown) explains how the parts fit together. High-DPI output is untested. **Phase 7 still needs one run on physical ARM64 hardware.**

- The ArkOS handheld is dead (power chip), so do not plan around it or suggest reflashing it.
- The user has an Anbernic RG35XX SP running muOS (MustardOS), which can stand in. It is a flip handheld with a 640 × 480 screen, a D-pad and no analog sticks. It runs muOS 2502.0 PIXIE (glibc 2.38), which lacks `SETUP_APP`. The user played The Scoop on it on 29 December 2026 with working graphics and sound. The logs belong in `/mnt/mmc/MUOS/application/` on the device. `game.log` was read on 29 December 2026: SDL 2.28.5, `mali` video, `opengles2` renderer, 640 × 480, exit status 0. There was no `graphics.log`, so the graphics demo has not been run there yet. Record any result as muOS on that model, not as ArkOS.
- The ARM64 build passed all tests, `graphics-verification`, and the staged `--device` demo under QEMU with SDL's software renderer. It was built with Ubuntu's GCC 15 toolchain and needs `GLIBC_2.43`, so it will probably not start on handheld firmware.

### Docker cross-build (done)

`./build-muos.sh` does steps 1, 2, and 4 below and creates `build-muos/Retronomicon/`, `build-muos/The Scoop/` and `build-muos/Rooftop Scoop/`, muOS application folders for the demo and the example games. Results are in [docs/status.md](docs/status.md#phase-7-muos-package). Step 3 is still open.

The aim is to test everything except the real device on any x86-64 PC with Docker.

1. Add an image based on Debian 11 (glibc 2.31) with CMake, `crossbuild-essential-arm64`, and `qemu-user`. Cross-compile inside the x86-64 container and run the results with `qemu-aarch64 -L /usr/aarch64-linux-gnu`. This avoids registering binfmt handlers on the host. glibc 2.31 is a cautious guess until the muOS version is known.
2. Add one script that builds the package from [Stage the SDL demo for ARM64 Linux](README.md#stage-the-sdl-demo-for-arm64-linux), then runs the test suites, `graphics-verification`, and `graphics-demo --device` under QEMU. Use `SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software`, and put the build's `lib/` in the target's `LD_LIBRARY_PATH`. Setting `CMAKE_CROSSCOMPILING_EMULATOR` runs the test suites during the build.
3. Try common handheld output sizes such as 640 × 480 and 720 × 720. The dummy driver reports 1024 × 768, so this needs a new option in the demo or verifier.
4. Fail if `readelf -V` shows that the packaged demo needs a newer `GLIBC` or `GLIBCXX` than the target provides.

This cannot prove the handheld's GPU driver, screen, buttons, or speed.

### Finish on the device

1. Build against a toolchain or sysroot no newer than the device's libraries. The package uses the device's own shared SDL2.
2. Copy the entire `device/` directory to the handheld. From its parent directory in a session with display access, run `sh device/run-device.sh > graphics.log 2>&1`. For muOS, follow [the package instructions](README.md#package-the-sdl-demo-for-muos) instead.
3. Watch the fullscreen demo, then press each button once. It closes after 10 seconds without a press, and `graphics.log` lists the presses and any buttons not seen. The 800 × 450 scene must keep its aspect ratio, with the logo centered and the shadow behind it. A successful exit alone cannot confirm the image, so ask for a photo.
4. Record the model, firmware, OS, CPU, SDL version, video driver, renderer, resolution, and visual result in the status document and wiki. Keep Phase 7 partial until this passes.
