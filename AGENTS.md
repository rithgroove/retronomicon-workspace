# Repository Guidelines

## Long-Term Goal for Game Development

Keep this workspace focused on engine development and integration testing. A separate, lightweight game starter is planned for later. Its `AGENTS.md` and `CLAUDE.md` should guide Codex and Claude from a game description to a working C++17 project with `CMakeLists.txt`, `src/`, `asset/`, and `libraries/`.

The agent should identify the requested features and target platform, then fetch, configure, and link only the required libraries and their dependencies. For example, a platformer with dialogue, SDL graphics, and SDL_mixer audio needs the engine, shared graphics and input, the SDL driver, audio, platformer, and conversation modules. It can skip card battle, other drivers, and demo games.

When changing modules here, prepare them for that workflow:

- Keep repository locations, compatible revisions, CMake targets, backend options, and dependencies explicit and machine-readable.
- Retain useful dependencies between libraries. Make them discoverable so an agent can resolve them automatically.
- Document public APIs with working examples and test supported module and backend combinations.

Use [retronomicon-libraries.json](retronomicon-libraries.json) for repository pins, dependencies and public CMake targets. Keep [the aliases](cmake/RetronomiconTargets.cmake) in sync. After staging submodule updates, run `python3 tools/library_manifest.py --update` and review the manifest diff.

For a game-specific checkout, preview the library IDs with `python3 tools/fetch_libraries.py input --dry-run`. Replace `input` with the requested IDs and use `--configure build-game` instead of `--dry-run` to fetch and configure them. See the workspace wiki pages [Game Development Guide](https://github.com/rithgroove/retronomicon-workspace/wiki/Game-Development-Guide), [Selecting Libraries](https://github.com/rithgroove/retronomicon-workspace/wiki/Selecting-Libraries) and [Library API](https://github.com/rithgroove/retronomicon-workspace/wiki/Library-API).

## Project Structure & Module Organization

This repository is a C++17 CMake workspace for Retronomicon modules. The base engine lives in `retronomicon/`. Graphics backends live under `drivers/graphics/{sdl,opengl,vulkan,directx}/`. Audio players and their dependencies live in `retronomicon-audio/`. Gameplay modules live in `retronomicon-conversation/`, `retronomicon-card-battle/`, and `retronomicon-platformer/`. Active examples live under `examples/`; legacy experiments live under `sandbox/`. Public headers live under each module's `include/` tree, with implementations under `src/`. Shared runtime data is in `asset/`. Treat `external/` folders as vendored dependency code unless intentionally updating third-party libraries.

## Build, Test, and Development Commands

- `git submodule update --init --recursive`: initializes workspace and backend dependencies.
- `cmake -S . -B build && cmake --build build`: builds the backend-neutral core and runs core tests.
- `cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL`: configures with the SDL backend.
- `cmake -S . -B build-opengl -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL`: configures with the OpenGL backend.
- `cmake -S . -B build-vulkan -DRETRONOMICON_GRAPHICS_BACKEND=VULKAN`: configures with the Vulkan backend.
- `cmake -S . -B build-sdl-audio -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER`: configures SDL graphics with SDL_mixer.
- `cmake -S . -B build-openal -DRETRONOMICON_GRAPHICS_BACKEND=OPENGL -DRETRONOMICON_AUDIO_BACKEND=OPENAL`: configures OpenGL graphics with OpenAL.
- `cmake --build build --target conversation-console`: builds the backend-neutral conversation data example.
- `./build/bin/conversation-console`: runs the default `asset/conversation/conversation.json` traversal.

Use `RETRONOMICON_BUILD_CARD_BATTLE=ON` or `RETRONOMICON_BUILD_SANDBOX=ON` only when intentionally building legacy modules/examples. `RETRONOMICON_BUILD_CONVERSATION` now builds the backend-neutral conversation data module and defaults on.

## Coding Style & Naming Conventions

Use C++17 and match the surrounding style. Source and header filenames use lowercase snake case, for example `conversation_loader.cpp` and `battle_state_machine.h`. Types use PascalCase, functions and variables use lower camelCase, and namespaces follow the owning module, such as `retronomicon::conversation`, `retronomicon::sdl`, or `retronomicon::opengl`. Prefer 4-space indentation in C++ files. Keep module APIs in `include/` and implementation details in `src/`.

## Testing Guidelines

SDL_mixer and OpenAL can also build without graphics. Both provide `retronomicon-audio-tests` for headless playback checks. The base engine uses Catch2 tests in `retronomicon/tests/`, and conversation tests live in `retronomicon-conversation/tests/`. Test files follow `test_*.cpp`; add focused cases with `TEST_CASE("behavior", "[tag]")`. The `engine_tests` and `retronomicon-conversation-tests` targets run during normal CMake builds. For backend changes, verify at least the touched backend target, for example `cmake --build build-vulkan --target retronomicon-vulkan`.

## Commit & Pull Request Guidelines

Recent commit history uses short, imperative, lowercase messages such as `update readme`, `fix a bit`, and `add retronomicon-card-battle`. Keep commits narrow and describe the changed module when useful. Pull requests should include a concise summary, verification steps or command output, linked issues if applicable, and screenshots or recordings for visible gameplay, UI, or asset changes.

## Assets & Configuration

Keep asset paths stable because examples load paths under `asset/` directly. The conversation reference project is `~/Desktop/project-yuzu`; use its `asset/conversation/conversation.json`, `asset/conversation/characters.json`, and `sandbox-opengl/main_conv.cpp` as references. The active workspace example is `examples/conversation-console`, backed by `retronomicon/conversation/...`. See `docs/status.md` for historical graphical conversation sources. Do not commit generated `build/`, `build-*`, or `build-aarch64/` outputs.

## Current Handoff

Read `docs/status.md` before making broad backend changes. It records the current build matrix, archived source locations, and the next recommended work.
