# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Retronomicon is a C++17 game engine workspace. The goal is portable graphics across operating systems and CPU architectures, including ARM. Read [AGENTS.md](AGENTS.md) for naming, test, and commit conventions, but note that its graphics paths are outdated: backends now live in `drivers/graphics/{sdl,opengl,vulkan,directx}/`. [docs/status.md](docs/status.md) records build results and known constraints.

## Build and test

On the original workstation CMake is outside the default PATH. If still present, use `export PATH=/tmp/retro-wiki-tools/cmake/data/bin:$PATH`.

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

The other suites are `retronomicon-graphics-tests` and `retronomicon-conversation-tests`.

Select backends with `-DRETRONOMICON_GRAPHICS_BACKEND=NONE|SDL|OPENGL|VULKAN|DIRECTX` and `-DRETRONOMICON_AUDIO_BACKEND=NONE|SDL_MIXER|OPENAL|XAUDIO2`. `SDL_MIXER` requires the SDL backend and `OPENAL` requires OpenGL.

`graphics-demo` and `graphics-verification` exist only for SDL and OpenGL. They need a display and are excluded from the default build and CTest, so build them by name. After changing drawing code or a driver, run both on each driver ([commands](README.md#compare-graphics-drivers)). `graphics-verification` checks framebuffer pixels.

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
- **Render**: `RenderManager` opens the frame, `RenderSystem` walks the entity tree and calls `Renderable::submit(RenderingServer&)`, then `RenderingServer::endFrame()` sorts the queue and calls `IRenderer::renderQuad` for each command. Components never call the renderer directly.
- **Draw rules**: The sort is by layer, then Z-index, and is stable, so ties keep submission order. Tint alpha is the only opacity and is applied once. Commands hold the texture reference until drawn. Hiding an entity hides its subtree, while hiding a component hides only that component.
- **Drivers**: SDL and OpenGL are working. Vulkan is a scaffold and DirectX is a placeholder.
- **Conversation**: `retronomicon/conversation/` headers are the active, backend-neutral API (`ConversationLoader` → `ConversationDocument` → `ConversationState`).

### Code that looks live but is not

- `retronomicon/src/lib/`, `retronomicon/src/core/`, and `retronomicon/src/audio/` are not compiled. The live equivalents are in the sibling directories, such as `src/component/` and `src/scene/`.
- `retronomicon-conversation/src/lib/conversation/` keeps old graphical scene files for reference only.
- `sandbox/` and `retronomicon-card-battle/` are legacy and off by default. The sandbox still uses old SDL headers.
- Many headers in `retronomicon/include/retronomicon/{asset,math}/` only forward to `retronomicon/core/include/`. Edit the core versions.

## Submodules and publishing

The engine, each driver, audio, the gameplay modules, and the wiki are submodules. `retronomicon-graphics/`, `examples/`, and `docs/` belong to the workspace repository.

Inspect each affected submodule's branch before committing, since some check out detached. The last checkout used `remove_sdl` for the engine, `main` for SDL and OpenGL, and `master` for the wiki. Push submodule commits first, then commit their updated references on workspace `main`. Avoid `git_push.sh`: it runs `git add -A`, commits, and pushes across several repositories. Keep build directories and device logs out of Git.

## Current work: graphics refactor

The [graphics plan](wiki/Retronomicon-Graphic-refactor-plan.md) tracks phases. At workspace commit `30f803c`, phases 0–6 are complete, **Phase 7 needs one physical ArkOS run**, and Phase 8 steps 8.1 and 8.2 were finished afterwards.

**Phase 7.** No handheld or matching SDK was available during the last session. The Ubuntu AArch64 build references `GLIBC_2.43` and `GLIBCXX_3.4.32`, and its successful QEMU run establishes software rendering only. Temporary SDK files under `/tmp/retro-arm-sdk` target Ubuntu.

1. Obtain the device model, firmware, display access, and matching compiler and sysroot. Follow [Stage the SDL demo for ARM64 Linux](README.md#stage-the-sdl-demo-for-arm64-linux) in a fresh build directory. The package uses the device's shared SDL2.
2. Copy the entire `build-device/device/` directory to the handheld. From its parent directory in a display session, run `sh device/run-device.sh > graphics.log 2>&1`.
3. Watch the five-second fullscreen demo. Confirm that the 800 × 450 scene preserves its aspect ratio, the logo stays centered, and the shadow appears behind it. A successful exit alone cannot confirm the image.
4. Record the model, firmware, OS, CPU, SDL version, video driver, renderer, resolution, and visual result in the status document and wiki. Keep Phase 7 partial until hardware verification passes.

**Phase 8** is split into steps 8.1–8.8 in the plan's [phase 8 breakdown](wiki/Retronomicon-Graphic-refactor-plan.md#phase-8-breakdown). Take one step at a time and update its status there. Steps 8.1 (frame statistics) and 8.2 (output resizing) are done; 8.3 or 8.5 is next. Weigh batching (8.7–8.8) against the 8.1 baseline in the status document. Preserve the draw rules above.
