# Sprite requirements for the platformer

This is a work order for Codex. The platformer already runs with simple placeholder pictures. Replace them with real pixel art of the same file names and sizes. No code change is needed.

## The task

Replace these eight files in `retronomicon-platformer-demo/asset/platformer/`:

| File | Exact size | Frame size | Contents |
| --- | --- | --- | --- |
| `hero.png` | 384 × 256 | 64 × 64 | 4 rows: idle, run, jump, fall |
| `enemy.png` | 128 × 32 | 32 × 32 | 4 walking frames |
| `coin.png` | 192 × 32 | 32 × 32 | 6 spinning frames |
| `checkpoint.png` | 64 × 128 | 32 × 64 | Top row: not reached. Bottom row: reached |
| `exit.png` | 64 × 64 | 64 × 64 | A roof door |
| `tiles.png` | 128 × 32 | 32 × 32 | 4 tiles |
| `sky.png` | 640 × 480 | whole image | The far background |
| `skyline.png` | 640 × 480 | whole image | Buildings in front of the sky |

`panel.png` (48 × 48, the menu frame) can stay. If you redraw it, keep the size, a 16 pixel border on every side, and a dark, plain middle, because white text is drawn on it.

Do not change `sprites.json`, the level or the code for this task. Do not run `tools/make_placeholders.py` afterwards, because it overwrites the art.

## Rules for every file

- **Original work only.** The art will be published. Do not copy, trace or closely imitate an existing game, character or asset pack.
- **Never use `asset/sprite/miho-test.png` or `asset/sprite/building2.png`**, not even as a reference image. They are not cleared for publishing.
- PNG with transparency, at the exact size in the table.
- Real pixel art at 1:1. One pixel in the file is one pixel of the drawing. Do not draw large and shrink it with smoothing.
- Sprites and tiles use only fully clear or fully solid pixels: no soft edges, glow or half-transparent shadow. `skyline.png` should follow this too.
- Frames sit in a strict grid from the top left, without gaps, borders, labels or guide lines. Leave unused frames fully clear.
- **Characters face right.** The game mirrors them to walk left, so avoid text and logos on them.
- No shadow on the ground, because characters also jump.

## Look

- **Setting:** city rooftops at dusk. The working title is Miho: Rooftop Run.
- **Screen:** 640 × 480, shown on a 3.5 inch handheld and in a desktop window. Shapes must be readable at that size.
- **Outline:** one dark colour, about `#1B1E34`, one pixel wide, around characters and objects.
- **Contrast:** backgrounds stay darker and less colourful than everything the player touches. The hero, coins and spikes must stand out at once.
- **Same light** on all files, from the upper left. One shared palette of about 32 colours for the sprites and tiles.

## Hero

**Miho, the 31st Hero** of the city Futuropia, a young adult woman who fights with her fists. Her story is in `asset/conversation/characters/miho.json`. The picture named in that file shows another character, so do not use it.

Suggested look, because none is fixed yet: light hair, a blue hero jacket, sturdy red gloves and boots, and a short red cape or scarf that trails behind. Design her from this text only, not from the old test sheet.

| Row | Clip | Frames | Time per frame | Motion |
| --- | --- | --- | --- | --- |
| 1 | Idle | 4 | 0.20 s | Calm breathing. Both feet stay in place. |
| 2 | Run | 6 | 0.08 s | One full cycle of two steps |
| 3 | Jump | 1 | held | Moving up, knees bent |
| 4 | Fall | 1 | held | Moving down, legs lower, scarf or arms up |

Rows 1 to 4 start at y = 0, 64, 128 and 192. Row 1 uses the first 4 frames, rows 3 and 4 only the first.

**Position in each 64 × 64 frame** (counted from 0, from the top left):

- The body is centred on x = 32.
- The lowest solid pixel is in pixel row 59, so the ground line is y = 60. The four rows below stay clear.
- In idle and run, at least one foot touches that line in every frame. In jump and fall the feet may be higher, but never lower.
- The game treats the hero as a box from x = 22 to 41 and y = 20 to 59. Head, body and legs should roughly fill it, up to about 48 pixels tall. Hair, scarf and swinging limbs may reach outside.
- Nothing touches the edge of the frame.
- Head size, body size and colours stay the same in all frames. Only the pose changes.

## Enemy

A small, round, grumpy rooftop creature. It must look as if you can jump on it: a smooth top, without spikes.

- 4 walking frames of 0.15 s that loop.
- Centred on x = 16, with the feet on the bottom row of the frame (row 31) in every frame.
- The game treats it as a box from x = 4 to 27 and y = 8 to 31. Fill it.

## Coin

- 6 frames of 0.10 s that loop: front, narrower, thin, edge, thin, narrower.
- About 16 × 16 pixels, centred on x = 16, y = 16 in every frame.
- Bright gold with a dark edge.

## Checkpoint

A flag or lamp on a pole, standing on the bottom row (row 63), with the pole near x = 16.

- Top row, first frame: not reached. Grey or switched off. The second frame stays clear.
- Bottom row, both frames: reached. Bright green or lit, with a small two-frame movement of 0.25 s.
- The two states must also differ in shape or brightness, not only in hue.

## Exit

A roof door with a warm, inviting light, 64 × 64, standing on the bottom row (row 63). The game finishes when the hero touches the middle, x = 16 to 47, so put the opening there.

## Tiles

One row, from left to right:

| Tile | Name | Requirements |
| --- | --- | --- |
| 1 | Roof surface | No clear pixels. A light edge along the top shows where to stand. |
| 2 | Wall below | No clear pixels. Plain brick or concrete, calmer than tile 1. |
| 3 | Thin platform | A plank or metal walkway in the top 8 pixels. The top pixel row is solid over the full width, and the rest is clear. The hero can jump up through it. |
| 4 | Spikes | Sharp, bright and clearly dangerous. They stand on the bottom row, and the space above stays clear. |

Each tile repeats next to itself, so its left and right edges must join. Tile 2 also joins above and below itself, and below tile 1.

## Backgrounds

- **`sky.png`** has no clear pixels. It stands still behind the game and may hold clouds, a low sun or early stars. Keep the top 48 pixels calm and dark, because the white counters are there.
- **`skyline.png`** is a row of distant buildings, with the sky above it clear. It moves at half speed and **repeats sideways**, so the left and right edges must join without a visible seam, also in height and window pattern. The buildings start between y = 200 and y = 340 and continue to the bottom of the image, because they show through the gaps in the roofs. Use muted blue or purple with a few dim windows.

## Check the result

Run these from the workspace folder. The first needs Python with Pillow.

```sh
python3 retronomicon-platformer-demo/tools/check_sprites.py
cmake -S . -B build-sdl -DRETRONOMICON_GRAPHICS_BACKEND=SDL -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER
cmake --build build-sdl --target platformer-demo platformer-demo-tests
./build-sdl/bin/platformer-demo
```

`check_sprites.py` must print `All sprites fit.` It checks sizes, empty frames, foot lines, soft pixels and clear parts. It cannot judge the following, so look at them in the game:

- [ ] The run cycle is smooth, and the feet do not slide or sink into the roof.
- [ ] The hero does not change size or jump sideways between clips, also when facing left.
- [ ] Neighbouring tiles show no seam.
- [ ] The skyline shows no seam while running through the level.
- [ ] Coins, spikes and enemies are easy to see against the background.
- [ ] The counters and the pause menu are easy to read.

## Hand over

- Add `retronomicon-platformer-demo/asset/platformer/CREDITS.md` with the tool or model used, the date, and a statement that no existing artwork was used as input.
- Leave the files uncommitted, so that they can be looked at first.
