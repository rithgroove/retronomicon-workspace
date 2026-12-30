# Retronomicon Workspace Status

This workspace is organized around a backend-neutral core plus optional
graphics, audio, and gameplay modules.

## Current Build Matrix

| Area | Target | Status |
| --- | --- | --- |
| Math and assets | `Retronomicon::Core` | Builds independently from `retronomicon/core/`. |
| Engine | `retronomicon` | Builds and runs Catch2 tests. |
| Conversation data | `retronomicon-conversation` | Builds, validates JSON, and has traversal tests. |
| Platformer | `retronomicon-platformer` | Rules, tilemap, camera and playable scene build and have tests. |
| Platformer demo | `platformer-demo` | Miho: Rooftop Run plays from title to end screen on SDL and OpenGL. A test searches the level for a way through. The title menu has a controls screen for changing keys and buttons. |
| Combined game | `rooftop-scoop` | Story and platformer level in one program, on SDL and OpenGL. Its muOS package ran on the RG35XX SP (muOS 2502.0) on 29 December 2026: `mali` video, `opengles2` renderer, 640 × 480, ALSA sound, story and level loaded, exit status 0. The user finished the level, and it ran without stutter with sounds at the right moments. |
| Conversation console | `conversation-console` | Builds and runs without graphics/audio backends. |
| Shared input | `Retronomicon::Input` | Standalone C++17 action mapping, weighted axes and frame state. SDL and GLFW implement RawInput. |
| Shared graphics | `retronomicon-graphics` | Stable draw ordering, frame submission, and a per-context texture cache. |
| Graphics demo | `graphics-demo` | Explicit target for SDL and OpenGL. Pass `--once` to render a single frame. |
| SDL graphics | `retronomicon-sdl` | Builds as a graphics/input/font backend. |
| OpenGL graphics | `retronomicon-opengl` | Builds as a graphics/input/font backend. |
| Lua scripting | `retronomicon-scripting-lua` | Select `RETRONOMICON_SCRIPTING_BACKEND=LUA` for [entity scripts and the console example](../retronomicon-scripting/README.md). |
| Python scripting | `retronomicon-scripting-python` | Select `RETRONOMICON_SCRIPTING_BACKEND=PYTHON` with CPython 3.9+ development files. See the [setup guide](../retronomicon-scripting/README.md). |
| Vulkan graphics | `retronomicon-vulkan` | Renders batched sprites in an SDL window. Run `vulkan-verification` and `graphics-demo --views` on a display. |
| DirectX graphics | `retronomicon-directx` | Direct3D 11 window, renderer, fonts and input for Windows. Tested with [MinGW and Wine](#directx-driver) only. |
| SDL_mixer audio | `retronomicon-audio-sdl-mixer` | Builds with SDL, OpenGL or no graphics driver. |
| OpenAL audio | `retronomicon-audio-openal` | Builds with SDL, OpenGL or no graphics driver. |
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

## Phase 7 ARM64 demo

The [device package](../README.md#stage-the-sdl-demo-for-arm64-linux) contains
the SDL demo, logo, and launcher. The executable uses the target's shared
`libSDL2-2.0.so.0`. The tested Ubuntu AArch64 build references GLIBC_2.43 and
GLIBCXX_3.4.32. Use a device-matched toolchain before deployment.

| Environment | Display | Result |
| --- | --- | --- |
| Linux x86-64, SDL 2.24.2 | X11, OpenGL renderer, 800 × 450 | Demo and framebuffer checks passed |
| Ubuntu AArch64 runtime under QEMU, SDL 2.24.2 | Dummy video, software renderer, 1024 × 768 | Staged five-second run completed. Separate framebuffer checks passed |
| Physical ArkOS handheld | Pending | Record the model, firmware, runtime, driver, output size and visible result |

SDL now rounds normalized alpha to the nearest byte. With the original
framebuffer tolerances, the ARM64 software renderer produced label peaks
of 255 and 140 and zero crop, rotation, or combined-alpha mismatches.
All 25 workspace tests passed on native Linux and under AArch64 QEMU.

## Phase 8 graphics extensions

**8.1 Frame statistics.** `RenderingServer::statistics()` reports the last completed
frame. The measurements draw 2,000 sprites from two textures at 800 × 450 with vsync
off, using RelWithDebInfo builds on Linux x86-64 (Core Ultra 7 255H, Intel graphics,
Mesa 26.2.4, X11). Times are the range of at least three runs, each the median of
300 frames. "Before" is step 8.1 and "after" is step 8.8.

| Driver | Order | Batches | Before | After |
| --- | --- | --- | --- | --- |
| OpenGL | Sorted by layer | 2 | 1.85–2.10 ms | 0.68–0.78 ms |
| OpenGL | Interleaved | 2,000 | 2.01–2.33 ms | 2.03–2.17 ms |
| SDL 2.24.2 (OpenGL renderer) | Sorted by layer | 2 | 0.51–0.58 ms | 0.64–0.70 ms |
| SDL 2.24.2 (OpenGL renderer) | Interleaved | 2,000 | 1.33–1.43 ms | 1.54–1.80 ms |

Frame time is wall time on the CPU, including queueing and presentation. It does not
isolate GPU time. Reproduce it with the [benchmark commands](../README.md#measure-drawing-cost).
SDL pays slightly more for the views and clips in the shared queue. It already batches
copies internally and now matches OpenGL, so its driver still draws one quad at a time.

**8.2 Output size.** Both drivers follow the window's drawable size. `graphics-verification`
resizes its window from 320 × 224 to 480 × 160 and found zero mismatched pixels on
each driver. High-DPI output has not been tested on a scaled display.

**8.3 Logical resolution.** `RenderingServer::setLogicalSize()` scales and centers a
fixed drawing area. The demo uses it in place of `SDL_RenderSetLogicalSize`.
`graphics-verification` draws past every edge of a wider and a taller output and
found zero mismatched pixels with the OpenGL driver and with SDL's OpenGL,
OpenGL ES 2, and software renderers. The bars keep the clear color.

**8.4 Clipping.** `pushClip()` and `popClip()` nest in `RenderingServer`, and
`ClipComponent` limits an entity and its children.

**8.5 and 8.6 Cameras.** `CameraComponent` follows its entity, zooms, and can use part of
the drawing area. `ScreenSpaceComponent` marks UI. `graphics-demo --views` shows two
cameras with fixed UI.

**8.7 and 8.8 Batching.** Consecutive commands with the same texture, sampling mode, and
clip reach the driver as one batch. OpenGL draws each batch with one call.

| Check | Linux x86-64 | AArch64 under QEMU |
| --- | --- | --- |
| Workspace tests | 36/36 passed | All three suites passed |
| Standalone graphics tests | 14/14 passed | Not run separately |
| `graphics-verification`, OpenGL driver | Passed | Not run |
| `graphics-verification`, SDL OpenGL and OpenGL ES 2 renderers | Passed | Not run |
| `graphics-verification`, SDL software renderer | Passed | Passed |
| Staged `--device` demo, dummy video | Passed | Passed |

`graphics-verification` now also covers nested clips, two cameras with UI, overlapping
transparency inside one batch, and panel seams at 12 fractional zoom levels. All had
zero mismatched pixels.

The [Vulkan driver](../drivers/graphics/vulkan/README.md) now runs the graphics demo.
Its separate `vulkan-verification` target checks frame pixels, clipping, cropping,
flipping, rotation, opacity, resizing and restart. The Linux run passed with
synchronization validation enabled. Font rendering and a raw input adapter are
still open, so the full `graphics-verification` suite remains SDL and OpenGL only.

## DirectX driver

The [Direct3D 11 driver](../drivers/graphics/directx/README.md) replaces the placeholder.
`./build-windows.sh` cross-builds the workspace with MinGW-w64 GCC 14 and runs it under
Wine 10 with Mesa's software OpenGL on a virtual display.

| Check, 30 December 2026 | Result |
| --- | --- |
| All nine test suites, including eight driver tests | Passed |
| `graphics-verification` on DirectX | No mismatched pixels |
| `graphics-demo --views` and `rooftop-scoop`, captured from the virtual screen | Drawn correctly |
| `conversation-example --once` and `rooftop-scoop --once` | Exit status 0 |
| `graphics-verification` on SDL and OpenGL after the shared changes | No mismatched pixels |

Still open: a run on real Windows with a GPU, a build with Visual Studio, a physical gamepad,
scaled displays and recovery from a lost device. `platformer-demo` does not support this
driver yet. There is no sound on it, because XAudio2 is a scaffold and the other audio
players have not been tried on Windows.

## Phase 9 runtime safety

The [roadmap](../wiki/Runtime-and-ARM64-roadmap.md) lists the phases after 8.

- `GameEngine::changeScene()` waits for the current update to finish, shuts down the
  active scene, then starts the next one. Requesting the active scene restarts it.
- Scenes and their systems no longer keep the engine alive.
- An action is active while any of its keys is pressed.
- `RawInput::isQuitRequested()` reports a window close request, and `GameEngine::run()` stops.
- `SDLAudioPlayer` frees the previous track. A track that fails to load leaves the current one playing.

| Check on Linux x86-64 | Result |
| --- | --- |
| Headless and OpenGL + OpenAL tests | 44/44 passed |
| SDL + SDL_mixer tests, including three audio tests | 47/47 passed |
| Headless and SDL audio tests with address and undefined-behavior sanitizers | Clean |
| `graphics-verification` on SDL and OpenGL, including a close request | Passed |

## Automated checks and text layout

[GitHub Actions](../.github/workflows/tests.yml) runs the headless suites on every push to
this repository, natively and with address, leak and undefined-behavior sanitizers. A push
to a submodule alone does not start it. Drivers and pixel checks are not covered yet.

`asset::layoutText()` in the core library breaks text into lines and places the glyphs
without a renderer. `TextLabelComponent::setMaxWidth()` wraps a label at a width.

| Check on Linux x86-64, 28 December 2026 | Result |
| --- | --- |
| Headless, sanitizer, and OpenGL + OpenAL tests | 53/53 passed |
| SDL + SDL_mixer tests | 56/56 passed |
| `graphics-verification` on SDL and OpenGL | No mismatched pixels |

## Independent audio and cleanup

On 28 December 2026, fresh Linux x86-64 builds with GCC 13.3 and CMake 3.28.3
passed the following CTest runs. Each cell gives tests passed / tests run.
All nine builds also ran the five-node conversation example.

| Graphics | No audio | SDL_mixer | OpenAL |
| --- | --- | --- | --- |
| None | 53/53 | 56/56 | 57/57 |
| SDL | 53/53 | 56/56 | 57/57 |
| OpenGL | 53/53 | 56/56 | 57/57 |

- Each build used a separate directory. SDL used `SDL2TTF_VENDORED=ON` and
  OpenGL used `GLFW_BUILD_WAYLAND=OFF`. Compile commands confirmed that
  audio-disabled builds skipped both libraries and SDL_mixer used one SDL2
  source tree per build.
- All six graphical builds ran `graphics-demo --once` and `graphics-verification`
  on X11 with zero mismatched pixels. SDL software rendering also passed.
- An additional program opened a window and exercised Ogg music, a sound
  effect and shutdown in all four graphics and audio pairings. The Vulkan
  scaffold built with SDL_mixer and its three audio tests passed.
- Both audio-only configurations passed again with address, leak and
  undefined-behavior checks enabled (56 SDL_mixer tests and 57 OpenAL tests).
  SDL used dummy audio. OpenAL Soft used its null driver and an in-memory
  loopback device. The loopback test measured non-silent samples across
  two passes of a short Ogg clip. No physical speakers were tested.
- The [muOS package](#phase-7-muos-package) was rebuilt using the existing
  Debian 11 image with audio disabled. ARM64 audio and physical handheld
  playback were not tested.

## Conversation game

Launch either story with `conversation-example --story scoop` or `--story interview`.
Add `--once` to render the opening frame and exit. Both stories ran on SDL software
rendering and OpenGL on X11. Native SDL tests also check these launches when the dummy
video driver and rendering are enabled and audio is disabled.

`examples/conversation-example/` is a playable visual novel ([how to play](../examples/conversation-example/README.md)).
Its scene, `DialogueScene`, is part of `retronomicon-conversation`. The splash and menu scenes
now use drawing units and keep their images between visits.

| Check, 28 December 2026 | Result |
| --- | --- |
| Tests: headless, SDL + SDL_mixer, OpenGL + OpenAL | 78/78, 89/89 and 82/82 passed |
| SDL tests with address, leak and undefined-behavior sanitizers | 86/86 passed, ignoring leaks from SDL's D-Bus setup |
| ARM64 suites under QEMU, including the game's tests | Passed |
| Installed SDL and OpenGL games, in a container without the source tree | Played from splash to exit with real key events on X11 |
| Separate CMake project that adds this workspace as a subdirectory | Built and ran, headless only |

Sound was sent to a null device, so nobody has listened to it yet. The game has not run on
ARM64 graphics, on the handheld or with a physical gamepad.

## Menus, portraits and SDL text

- `MenuListComponent` tracks a selection, skips disabled items, wraps at the ends and reports
  the chosen index. `MenuSystem` drives it. `MenuScene` shows only the items passed to `addItem()`.
- `CharacterLoader` reads the character files. `conversation-console` prints each portrait's area.
- SDL text placed letters of different heights on different lines, because each glyph's offset
  was applied twice. Glyphs are now trimmed, as in the OpenGL driver. Existing SDL text moves
  slightly. `graphics-verification` now checks the baseline on both drivers.

| Check, 28 December 2026 | Result |
| --- | --- |
| Tests: headless, SDL + SDL_mixer, OpenGL + OpenAL | 67/67, 78/78 and 71/71 passed |
| SDL tests with address, leak and undefined-behavior sanitizers | 75/75 passed, ignoring leaks from SDL's D-Bus setup |
| ARM64 suites, framebuffer checks and package under QEMU | Passed |
| `graphics-verification` on SDL and OpenGL | No mismatched pixels, one baseline |
| `MenuScene` and Jenna's five portraits, rendered offscreen with SDL | Correct selection color, crops and text |

## Gamepad and input handling

- `Key::PadA` to `Key::PadMenu` read the D-pad, face, shoulder, trigger, Select, Start and
  Menu buttons of any connected gamepad. Analog sticks are not supported.
- A key can trigger several actions. `InputMap::unbindActions()` clears a key before rebinding.
- A key, mouse button or SDL gamepad button pressed and released between two frames counts
  as pressed for one frame. GLFW reports only the current gamepad state, so a gamepad tap
  that short is still missed with OpenGL.
- A window close request stops the engine even without an input map.

| Check, 28 December 2026 | Result |
| --- | --- |
| SDL + SDL_mixer tests, including eight for SDL input | 66/66 passed |
| OpenGL + OpenAL tests | 59/59 passed |
| SDL tests with address, leak and undefined-behavior sanitizers | 63/63 passed, ignoring leaks from SDL's D-Bus setup |
| SDL input tests on ARM64 under QEMU | 8/8 passed |
| Real key and mouse events in a GLFW window on X11 | Taps, holds and releases correct |
| `graphics-verification` on SDL and OpenGL | No mismatched pixels |

The SDL tests simulate gamepads, including muOS's button mapping for the RG35XX SP. No
physical gamepad has been tested. The workspace target `input-adapter-tests` feeds SDL events
and simulated GLFW device states through the production adapters and shared menu bindings.
It checks press, release and switching devices without repeating an action.

## Phase 7 muOS package

`./build-muos.sh` cross-builds in a pinned Debian 11 container and stages an application
folder for muOS ([instructions](../README.md#package-the-sdl-demo-for-muos)).

| Check under QEMU | Result |
| --- | --- |
| Core engine, graphics and conversation suites after cleanup (28 December 2026) | 53/53 passed |
| `graphics-verification`, SDL software renderer | Passed |
| Packaged `--device` demo, dummy video | Passed at 1024 × 768 |
| Button check in the `--device` demo, x86-64 package | A simulated gamepad with the RG35XX SP mapping logged 14 presses and reported Menu, which was left out, as not pressed |
| Runtime requirements | `GLIBC_2.27`, SDL2, and no `libstdc++` |

On 28 December 2026 the package was also checked against files from the official
[muOS 2612 SUPERNOVA image](https://github.com/MustardOS/release/releases/tag/2612_SUPERNOVA_LFM)
for the RG35XX-H, after verifying the image's checksum.

| Question | Result |
| --- | --- |
| Is its glibc new enough? | Yes. The image has 2.44. |
| Does the ARM64 package run with its libraries? | Yes, under QEMU, with the image's glibc and SDL 2.32.10. Video was offscreen or dummy. |
| Does it work with muOS's default SDL? | **Unknown.** This is a customized 2.28.5 whose only video driver is `mali`. The demo loads with no missing symbols, but emulation has no display for it. |
| Does muOS list and start the package? | Yes, in the muOS menu on a PC with an x86-64 build of the demo ([`run-muos-pc.sh`](../README.md#preview-the-demo-in-the-muos-menu-on-a-pc)). The 800 × 450 scene was centered and undistorted at 640 × 480. |

If the handheld shows a black screen, check the default SDL and its `mali` driver first.
The target handheld is an Anbernic RG35XX SP, a flip model with a D-pad and no analog
sticks. Its own 2612 image has the same glibc and SDL2 libraries and the same 640 × 480
screen. The package also ran with that image's libraries under QEMU.

### The Scoop for muOS

`./build-muos.sh` also packages the conversation game as `build-muos/The Scoop/`.

| Check, 28 December 2026 | Result |
| --- | --- |
| ARM64 package with the RG35XX SP 2612 image's glibc and SDL 2.32.10, under QEMU | Both endings reached and Exit returned 0, using a simulated gamepad with the handheld's button mapping |
| Runtime requirements | `GLIBC_2.27`, SDL2, and no `libstdc++` |
| muOS menu on a PC, x86-64 build | Listed with its icon, started, played by keyboard and returned to the menu |

Video and sound used dummy devices under QEMU.

**On the physical handheld, 29 December 2026:** The Scoop was installed over Wi-Fi on an Anbernic
RG35XX SP running muOS 2502.0 PIXIE (glibc 2.38, SDL 2.28.5 with its `mali` driver). The user played
it to more than one ending and reported that it runs well, with graphics and sound working.
`game.log` has not been read yet, so the renderer and output size are not recorded.

This muOS version has no `SETUP_APP`, so both launchers now set up SDL themselves when it is missing.

**Still open for phase 7:** the logo demo is installed on the handheld, but its `graphics.log` and a
photo have not been checked yet.

## Important Boundaries

- The core engine owns scene traversal and orchestration. The [retronomicon-graphic](https://github.com/rithgroove/retronomicon-graphic) submodule at `retronomicon-graphics/` exposes `Retronomicon::Graphics` and depends on `Retronomicon::Core`.
- `RenderSystem` queues sprite, label, and nine-slice draws. The engine and demo share this path. Custom renderables implement `submit(RenderingServer&) const`.
- Phase 5 passed 23 tests on Linux x86-64 and AArch64 QEMU. Both desktop drivers rendered the updated logo.
- The engine submodule expects the workspace graphics library. When configuring the engine separately, set `RETRONOMICON_GRAPHICS_SOURCE_DIR` if the library is outside its default sibling directory.
- The engine also expects `retronomicon-input/` beside it. Set `RETRONOMICON_INPUT_SOURCE_DIR` for another location. ECS input actions stay in the engine.
- Graphics backends own windows, rendering, textures, font assets, and raw input.
- `retronomicon-audio` owns both players, asset implementations and pinned dependencies. SDL_mixer reuses the SDL2 target when graphics provides it.
- Conversation data is backend-neutral under `retronomicon/conversation/...`.
- The conversation library and tests are defined in `retronomicon-conversation/src/CMakeLists.txt`.

## Known Constraints

- OpenAL streams mono or stereo Ogg Vorbis music. Call `IAudioPlayer::update()` each frame to refill the queue and advance fades. Long stalls can interrupt playback until the next update.

## Recommended Next Work

1. Verify keyboard and gamepad switching with a physical controller on SDL and GLFW.
2. Add a concrete XAudio2 implementation in `retronomicon-audio`.
3. Replace legacy sandbox code with backend-neutral examples.
4. Add adapter tests for audio cue dispatch.

## Retired sources

The cleanup removed 22 engine files and 11 conversation files from the old
source directories. The live conversation target and test registration moved
intact to `retronomicon-conversation/src/CMakeLists.txt`. No retired source was
in the pre-cleanup compile databases. Searches also covered the sandbox,
card battle and platformer. They still reference legacy headers, which remain
in place. Their optional builds were outside this check.

These are the last **submodule** revisions containing the implementations.
The second column lists paths relative to the directory in the first column.

| Revision and directory | Files | Reference behavior |
| --- | --- | --- |
| [Engine 0015a92](https://github.com/rithgroove/retronomicon-core/tree/0015a92caf98a19704cdd19bcc95a39be5033d29/src) · `src/` | `core/game/character.cpp`, `lib/core/character.cpp`, `lib/asset/character_database.cpp` | Character metadata and module registration |
| Engine 0015a92 · `src/lib/asset/` | `asset_manager.cpp`, `font_asset.cpp` | Named SDL asset caches, text measurement and rendering |
| Engine 0015a92 · `src/lib/core/` | `transform_component.cpp` | Legacy transforms and render positions |
| Engine 0015a92 · `src/lib/physics/` | `physics_system.cpp` | Walk children and update physics components |
| Engine 0015a92 · `src/lib/scene/menu/` | `menu_scene.cpp`, `menu_item_component.cpp`, `menu_interaction_system.cpp` | Selection, wraparound, highlights, sounds, scene changes and exit |
| Engine 0015a92 · `src/lib/scripting/` | `lua_script_engine.cpp`, `python_script_engine.cpp`, `script_component.cpp`, `script_system.cpp` | Interpreter setup, bindings and event dispatch |
| [Conversation 28cb4f4](https://github.com/rithgroove/retronomicon-conversation/tree/28cb4f46a221175b6f20590c2893e7f62739fe92/src/lib/conversation) · `src/lib/conversation/` | `asset/conversation_character_module_loader.cpp`, `conversation_scene.cpp`, `conversation_system.cpp` | Portrait atlas, backgrounds, scene setup and textbox updates |
| Conversation 28cb4f4 · `src/lib/conversation/` | `input/conversation_input_component.cpp`, `vn_textbox_component.cpp` | Reveal text progressively, then use confirm to finish a line or advance |
| Conversation 28cb4f4 · `src/lib/conversation/` | `conversation_loader.cpp`, `data/{action,choice,conversation_node,speaker}.cpp` | Former scene-bound JSON loader and speaker model |

For example, run `git -C retronomicon show 0015a92:src/lib/physics/physics_system.cpp`
from the workspace to read the old traversal without changing the checkout.
