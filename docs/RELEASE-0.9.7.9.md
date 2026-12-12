# Diablo GBA 0.9.7.9 — 2026-12-12

This update reduces pauses at doors, improves crowded fights and fixes
interaction, sound and display issues. It keeps the 15-color hero palettes
and the existing save format.

## Gameplay and sound

- Press **A** to descend when the **Down to Level** prompt is visible.
  A nearby staircase no longer takes priority while another interaction
  or message hides the prompt.
- Opening a chest or sarcophagus and breaking an ordinary barrel now play
  distinct sounds even when nothing drops. Explosive barrels keep their
  existing explosion sound.
- Opening or closing a door redraws the affected wall, door and occlusion
  tiles. In six Catacombs test scenes, the interval between displayed
  game frames at opening fell from **134–151 ms to 50 ms**.

## Graphics and combat

- Reduced repeated monster path searches and rendering work for actors,
  walls, spells and hostile projectiles.
- Preserved HUD palette entries during stat selection to address character
  screen flicker. Long descriptions and quest reward menus leave both
  health and mana globes unobstructed.
- Restored missing dark pixels on the Warrior, Rogue, Sorcerer and eight
  town NPCs in the tested builds. A separate asset repair step preserves
  the existing 15-color palettes.

## Performance in mGBA

These floor 13 tests placed 24 monsters near a wall with hostile arrows
and spells. Each run measured 1,800 video frames after warm-up. The two
code versions used the same prepared graphics for comparison.

| Player spell | 0.9.7.8 | 0.9.7.9 |
|---|---:|---:|
| Fire Wall | 18.18 fps | 37.86 fps |
| Chain Lightning | 25.05 fps | 44.10 fps |

These measurements describe the test scenes. Actual play varies with the
map, enemies and hardware. A separate comparison of door rendering found
no pixel differences in 1,210 frames across 11 scenes.

## Builds and compatibility

Both Standard and EZ4 compiled as 32 MiB ROMs and displayed their version
labels in mGBA. The EZ4 build keeps its cartridge routines in internal RAM
and moves an indexed asset lookup to ROM. Save drivers and layouts are
unchanged. This update makes no new claim about flash cartridge save loss.

This is a **source-only release**. Use your own supported DIABDAT.MPQ.
ROMs, game assets and diagnostic builds are excluded. We used prepared
assets for these builds. End-to-end MPQ regeneration, physical cartridge
play and link-cable tests were not repeated for this release.

[Build instructions](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/BUILDING.md) ·
[Build hashes](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/BUILD-0.9.7.9.json) ·
[Validation details](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/VALIDATION.md) ·
[한국어 안내](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/README-KO.md)
