# Rooftop Scoop

One game from two modules: a story told with `retronomicon-conversation`, followed by the level of the platformer demo. Reporter Jenna finds a secret, and whatever she does with it, Miho has to cross the roofs.

| Part | Source |
| --- | --- |
| Logo | `SplashScene` of the engine |
| Title, controls and level | [`retronomicon-platformer-demo`](../../retronomicon-platformer-demo/README.md), through `addTitle()`, `addControls()` and `addRooftops()` |
| Story | `story/rooftop_scoop.json`, based on [The Scoop](../conversation-example/README.md) with new endings that lead to the roofs |

`game.cpp` only connects the scenes: logo, title, story, level, title.

## Play

```sh
cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER
cmake --build build-sdl --target rooftop-scoop
./build-sdl/bin/rooftop-scoop
```

| Action | Keyboard | Handheld |
| --- | --- | --- |
| Next line, choose | Enter | A |
| Skip the story | Escape | B |
| Run | Left and Right | D-pad |
| Jump, hold to jump higher. Again in the air for a double jump | Space or Z | A |
| Dash, on the ground or once in the air. Jump out of it to go further | Left Shift or V | B or R1 |
| Slide down a wall | Hold toward it | Hold toward it |
| Wall jump. Hold dash for a longer one | Jump at a wall | Jump at a wall |
| Punch | X | Y |
| Rocket punch | C | X |
| Drop through a thin platform | Down | D-pad down |
| Pause, restart or leave the level | Escape | Start |

### Change the controls

"Controls" in the title menu lists the keys and buttons of jump, dash, punch and rocket punch. Choose a move, then press its new key or button. Escape or Start gives up.

- A new key replaces the old ones of that move on the same device, keyboard or gamepad.
- If another move would lose its only key, the two moves swap.
- Directions, pause and the menu buttons cannot be changed.
- "Reset" brings back the keys in the table above.

The choice is saved in `controls.json` next to the program.

### Level only

"Rooftops only" in the menu starts the level without the story.

## Install on a muOS handheld

`./build-muos.sh` creates `build-muos/Rooftop Scoop/`, and the same as `RooftopScoop.muxapp`. Copy the folder to `MUOS/application/` on the SD card and start it from Applications. Each start writes `game.log` in that folder.
