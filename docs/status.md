# Retronomicon Workspace Status

This workspace is organized around a backend-neutral core plus optional
graphics, audio, and gameplay modules.

## Current Build Matrix

| Area | Target | Status |
| --- | --- | --- |
| Math and assets | `Retronomicon::Core` | Builds independently from `retronomicon/core/`. |
| Engine | `retronomicon` | Builds and runs Catch2 tests. |
| Conversation data | `retronomicon-conversation` | Builds, validates JSON, and has traversal tests. |
| Conversation console | `conversation-console` | Builds and runs without graphics/audio backends. |
| Shared graphics | `retronomicon-graphics` | Stable draw ordering, frame submission, and a per-context texture cache. |
| Graphics demo | `graphics-demo` | Explicit target for SDL and OpenGL. Pass `--once` to render a single frame. |
| SDL graphics | `retronomicon-sdl` | Builds as a graphics/input/font backend. |
| OpenGL graphics | `retronomicon-opengl` | Builds as a graphics/input/font backend. |
| Vulkan graphics | `retronomicon-vulkan` | Builds as a scaffold using SDL for window/surface creation. |
| DirectX graphics | `retronomicon-directx` | Builds as a placeholder target. |
| SDL_mixer audio | `retronomicon-audio-sdl-mixer` | Builds when `RETRONOMICON_GRAPHICS_BACKEND=SDL`. |
| OpenAL audio | `retronomicon-audio-openal` | Builds when `RETRONOMICON_GRAPHICS_BACKEND=OPENGL`. |
| XAudio2 audio | `retronomicon-audio-xaudio2` | Scaffold only. |

## Phase 0 portability baseline

Verified on x86-64 Linux with CMake 3.31.10, GCC 15.2, and QEMU user mode
10.2.1. Graphics and audio selectors were both `NONE`. The earlier layout
was tested separately from workspace commit `6dbf1c5` with the Phase 0
toolchain and test registration changes applied.

| Check | Before driver move | Current layout |
| --- | --- | --- |
| Native Linux | 16/16 passed | 19/19 passed |
| Linux AArch64 without emulator | Cross-build passed | Cross-build passed, zero host tests registered |
| Linux AArch64 under QEMU | 16/16 passed by direct execution | 19/19 passed through CTest |

The three added cases cover queued drawing and texture caching. All three
current suites ran automatically after linking on native Linux and with
the configured emulator. The staged AArch64 console printed the same
five nodes as the native build.

The cross-build used Ubuntu's ARM64 runtime. Verify ABI compatibility with
the intended ArkOS sysroot and run the graphics demo on hardware before
claiming device support. See [cross-build instructions](../README.md#cross-compile-for-aarch64-linux).

## Phase 2 dependency checks

The [standalone builds](../README.md#build-core-and-graphics-independently)
compile the foundation and shared graphics without the ECS or runtime.
The graphics test link includes the graphics, core, math, and Catch2 archives.
All four standalone graphics tests passed. The full workspace passed 20 tests
on native Linux and under AArch64 QEMU, including a new test that exercises
compiled math and image loader code through the graphics target.

## Phase 6 driver verification

The [graphics verification commands](../README.md#compare-graphics-drivers) passed
on Linux x86-64 with SDL and OpenGL. Both drivers rendered the logo demo and
passed the separate 320 × 224 framebuffer check.

- The red channel peaked at 255 for opaque text and 140 for half-opacity text
  over a background red value of 25. Maximum channel error was 1 of 255.
- A magnified crop and its 90° rotation around anchor (0.25, 0.75) passed
  without sampling the surrounding magenta texels. The combined 50% tint
  alpha and 50% opacity check also passed.
- All 25 workspace tests passed natively and under AArch64 QEMU. All six
  standalone graphics tests passed. Physical ARM64 graphics verification remains open.

## Important Boundaries

- The core engine owns scene traversal and orchestration. The shared graphics library exposes `Retronomicon::Graphics` and depends on `Retronomicon::Core`.
- `RenderSystem` queues sprite, label, and nine-slice draws. The engine and demo share this path. Custom renderables implement `submit(RenderingServer&) const`.
- Phase 5 passed 23 tests on Linux x86-64 and AArch64 QEMU. Both desktop drivers rendered the updated logo.
- The engine submodule expects the workspace graphics library. When configuring the engine separately, set `RETRONOMICON_GRAPHICS_SOURCE_DIR` if the library is outside its default sibling directory.
- Graphics backends own windows, rendering, textures, font assets, and raw input.
- Audio is selected through `retronomicon-audio`, not through graphics aggregate targets.
- Conversation data is backend-neutral under `retronomicon/conversation/...`.
- Old graphical conversation files under `retronomicon-conversation/src/lib/conversation/` are reference-only.

## Known Constraints

- SDL_mixer still depends on SDL2/SDL2_mixer vendored in `drivers/graphics/sdl/`.
- OpenAL still depends on OpenAL vendored in `drivers/graphics/opengl/`.
- Audio can be selected independently in CMake, but dependency vendoring still couples `SDL_MIXER` to SDL and `OPENAL` to OpenGL.
- The graphical conversation example has not been rebuilt on top of the current backend interfaces.

## Recommended Next Work

1. Add a graphical `conversation-example` that consumes `ConversationDocument` and `ConversationState`.
2. Move SDL_mixer/OpenAL source and dependency discovery fully into `retronomicon-audio`.
3. Add a concrete XAudio2 implementation in `retronomicon-audio`.
4. Replace legacy sandbox code with backend-neutral examples.
5. Add adapter tests for input mapping and audio cue dispatch.
