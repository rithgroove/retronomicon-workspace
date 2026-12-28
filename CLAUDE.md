# Retronomicon graphics handoff

At workspace commit `30f803c`, phases 0–6 are complete. **Phase 7 needs one physical ArkOS run.** Phase 8 has not started. The goal is portable C++17 graphics across operating systems and CPU architectures, including ARM.

Read [AGENTS.md](AGENTS.md) for contribution conventions, [docs/status.md](docs/status.md) for build results, and the [graphics plan](wiki/Retronomicon-Graphic-refactor-plan.md) for phase tracking. On a fresh clone, run `git submodule update --init --recursive` first. The graphics paths in AGENTS.md predate the driver move.

## Resume Phase 7

No handheld or matching SDK was available during the last session. The Ubuntu AArch64 build references `GLIBC_2.43` and `GLIBCXX_3.4.32`. Its successful QEMU run establishes software rendering only.

1. Obtain the device model, firmware, display access, and matching compiler and sysroot. Follow [Stage the SDL demo for ARM64 Linux](README.md#stage-the-sdl-demo-for-arm64-linux) in a fresh build directory. The package uses the device's shared SDL2.
2. Copy the entire `build-device/device/` directory to the handheld. From its parent directory in a display session, run `sh device/run-device.sh > graphics.log 2>&1`.
3. Watch the five-second fullscreen demo. Confirm that the 800 × 450 scene preserves its aspect ratio, the logo stays centered, and the shadow appears behind it. A successful exit alone cannot confirm the image.
4. Record the model, firmware, OS, CPU, SDL version, video driver, renderer, resolution, and visual result in the status document and wiki. Keep Phase 7 partial until hardware verification passes.

## Code map and next work

- `retronomicon/` owns the ECS and `RenderSystem`. It submits sprites, glyphs, and nine-slice panels to `RenderingServer`.
- `retronomicon-graphics/` owns the queue, draw commands, shared quad parameters, and texture cache. It depends on `Retronomicon::Core`. Keep platform APIs in `drivers/graphics/`.
- SDL and OpenGL render the shared scene in `examples/graphics-demo/`. Vulkan is a scaffold and DirectX is a placeholder.
- Phase 8 covers cameras, viewports, clipping, and batching. Measure draw calls before optimizing. Preserve stable transparent draw order, texture lifetime, and single application of opacity.

## Reproduce the checks

The previous run passed 25/25 workspace tests on native Linux and AArch64 QEMU. SDL and OpenGL passed desktop framebuffer checks. ARM64 SDL passed with dummy video and software rendering at 1024 × 768.

```sh
cmake -S . -B build-native
cmake --build build-native
(cd build-native && ctest --output-on-failure)
```

On the original workstation, CMake was outside the default PATH. If still present, use `export PATH=/tmp/retro-wiki-tools/cmake/data/bin:$PATH`. Temporary SDK files under `/tmp/retro-arm-sdk` target Ubuntu. See [driver checks](README.md#compare-graphics-drivers) for the separate `graphics-demo` and `graphics-verification` targets.

## Publishing changes

Inspect each affected submodule's branch before committing. The last checkout used `remove_sdl` for the engine, `main` for SDL and OpenGL, and `master` for the wiki. When publishing, push submodule commits first, then commit their updated references on workspace `main`. Keep build directories and device logs out of Git.
