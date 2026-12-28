# Handoff: independent audio and dead code

**Completed on the `codex/audio` review branches, 28 December 2026.**
See [verification results](status.md#independent-audio-and-cleanup) and
[retired sources](status.md#retired-sources). The original brief follows.
Its baseline was workspace `5b06651`, including phase 9, CI and text layout.

Read [CLAUDE.md](../CLAUDE.md) for build commands and architecture, and the
[roadmap](https://github.com/rithgroove/retronomicon-workspace/wiki/Runtime-and-ARM64-roadmap)
for phases. The user agreed to move phase 14 ahead of the game, so that step 11.5 adds
the OpenAL decoder to the audio library and not to a graphics driver.

## Who changes what

| Codex | Claude |
| --- | --- |
| `retronomicon-audio/` | `.github/` |
| Audio files and audio dependencies in `drivers/graphics/{sdl,opengl}/` | `retronomicon/core/` |
| Unused directories listed in task 2 | `text_label_component.*`, `retronomicon/tests/` |

- Work in a separate clone, not in the user's checkout.
- Use a branch named `codex/audio` in each repository you change. Do not push to `main`
  or `remove_sdl` directly. The user or Claude merges after review.
- Submodules check out detached. Create each branch from the pinned commit. The engine's
  development branch is `remove_sdl`.
- Push submodule branches before the workspace branch that points to them.
- Do not run `git_push.sh`. It adds, commits and pushes everything in several repositories.

## Task 1: Move audio out of the graphics drivers (phase 14)

`retronomicon-audio/CMakeLists.txt` compiles its sources from `${RETRO_SDL_DIR}` and
`${RETRO_OPENGL_DIR}`. SDL_mixer therefore needs the SDL graphics driver, and OpenAL
needs the OpenGL one. Graphics-only builds also configure SDL_mixer and OpenAL for nothing.

Move into `retronomicon-audio`:

- From SDL: `sdl_audio_player`, `sdl_music_asset`, `sdl_sound_effect_asset`, and the `external/SDL2_mixer` submodule with its codec options.
- From OpenGL: `openal_audio_player`, `openal_music_asset`, `openal_sound_effect_asset`, and the `external/openal` submodule.

Keep header paths such as `retronomicon/audio/sdl_audio_player.h`, class names and
namespaces, so callers do not change.

Things to watch:

- `src/audio/CMakeLists.txt` in both drivers looks unused, because neither `src/CMakeLists.txt` adds it. Confirm, then remove it.
- SDL_mixer needs an SDL2 target. Reuse the one from the SDL graphics driver when it exists. Building SDL twice in one tree fails with duplicate targets.
- `opengl/src/asset/CMakeLists.txt` lists the OpenAL include directory for the font asset. The font asset should not need it.
- `retronomicon-audio/tests/` covers replay, track change, failed load and repeated shutdown for SDL. They use SDL's dummy audio driver, so no sound card is needed.
- `build-muos.sh`, `build-arkos.sh`, `README.md` and `docs/status.md` mention the current coupling.

Done when:

- [x] Each audio library builds with SDL graphics, OpenGL graphics, and no graphics driver.
- [x] `RETRONOMICON_AUDIO_BACKEND=NONE` compiles neither SDL_mixer nor OpenAL.
- [x] No audio source or dependency remains under `drivers/graphics/`.
- [x] All suites pass headless, with SDL + SDL_mixer (56 tests) and with OpenGL + OpenAL (57 tests including four new cases).
- [x] `graphics-verification` reports no mismatches on SDL and OpenGL. It needs a display and must be built by name.

### Then make OpenAL music audible (step 11.5)

`OpenALMusicAsset::load()` reads the file but never calls `alBufferData()`, so music is
silent. Decode Ogg Vorbis with `stb_vorbis.c`, already in `retronomicon/external/stb/`.
Commit this separately from the move.

- [x] An Ogg track plays, loops and can be replaced.
- [x] The SDL music tests have OpenAL equivalents that run without a sound card.
- [x] Remove the "OpenAL music is silent" entry from `docs/status.md`.

## Task 2: Delete unused code

About 2,100 lines in 33 files. No source file in these directories is compiled:

- `retronomicon/src/lib/`
- `retronomicon/src/core/`
- `retronomicon/src/audio/`
- `retronomicon-conversation/src/lib/conversation/`

**Keep the conversation module's build file.** `retronomicon-conversation/src/CMakeLists.txt`
adds `lib/conversation/`, whose `CMakeLists.txt` defines the live library from
`src/conversation/`. Move that definition before deleting the directory.

Before deleting each one, search for includes and CMake references, including in
`sandbox/`, `retronomicon-card-battle/` and `retronomicon-platformer/`. Look for behavior
with no live equivalent, such as the physics, scripting and conversation input code.
Git history keeps it all, so list those files with the last commit that contains them in
`docs/status.md`. The phase 12 and 15 games may want them as reference.

- [x] A fresh configure, build and test run passes on all three backend combinations.
- [x] `CLAUDE.md`, `AGENTS.md`, both module READMEs, and the wiki no longer describe the deleted directories as present.
- [x] This is a separate commit from the audio move.

## Report back

Add results to `docs/status.md` with the date, configurations and test counts. State
anything you skipped or could not run. Do not mark a check as passed unless you ran it.
