# Diablo GBA 0.9.7.9 — 2026-12-12

[**Download the revised 0.9.7.9 source ZIP**](https://github.com/bangooh/diablo-gba/archive/70d4f198036c616e6d4698a71ccd6fbc52727fa6.zip) · [한국어 안내](https://github.com/bangooh/diablo-gba/blob/70d4f198036c616e6d4698a71ccd6fbc52727fa6/README-KO.md)

This revision keeps the **0.9.7.9** version label, existing save format and
15-color hero palettes. If you downloaded an earlier build, back up your
save first. Use the same revised build on every system in a link party.

## Changes in this revision

- **Saves.** Black Death can no longer drain maximum life below 1 HP.
  The game validates character and floor data before writing. If the
  newest copy has a valid checksum but an invalid hero or current floor,
  **BACKUP HERO** lets you load an older valid copy. Check your progress
  before saving again. This requires a surviving valid copy.
- **Loot sounds.** When a dagger and a potion drop together, you hear the
  blade and the bottle in order. The game keeps the first three different
  item kinds per update and combines identical sounds. Extra items still
  drop normally.
- **Dungeons.** Newly generated floors reserve space for both Valor and
  Magic Rock on floor 5 and put the Book of Bone within reach on floor 6.
  Town Portal travel now saves the actual arrival position. Previously
  saved floors keep their existing layout.
- **Co-op.** Guests can retry a failed save without resetting combat.
  Loot notices, travel inputs, shared experience and active spells stay
  consistent when players leave.
- **Combat.** Pressing B at impact no longer cancels a melee hit or arrow.
  Arrows correctly hit petrified targets. Acid pools stop on the last
  open tile before a wall or closed door.
- **Display and items.** Removed the stray gray streak from both globes.
  Corrected music mute feedback, the death menu shortcut, armor and spell
  cost displays. New solo book and scroll drops exclude co-op-only spells.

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

## Performance in mGBA on the initial 0.9.7.9 build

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
and moves an indexed asset lookup to ROM. Repeated builds of each variant
produced identical hashes. The reported flash cartridge save loss after a
power cycle remains unverified.

This is a **source-only release**. Use your own supported DIABDAT.MPQ.
ROMs, game assets and diagnostic builds are excluded. We used prepared
assets for these builds. End-to-end MPQ regeneration, physical cartridge
play and link-cable tests were not repeated for this release.

[Build instructions](https://github.com/bangooh/diablo-gba/blob/70d4f198036c616e6d4698a71ccd6fbc52727fa6/docs/BUILDING.md) ·
[Build hashes](https://github.com/bangooh/diablo-gba/blob/70d4f198036c616e6d4698a71ccd6fbc52727fa6/docs/BUILD-0.9.7.9.json) ·
[Validation details](https://github.com/bangooh/diablo-gba/blob/70d4f198036c616e6d4698a71ccd6fbc52727fa6/docs/VALIDATION.md)
