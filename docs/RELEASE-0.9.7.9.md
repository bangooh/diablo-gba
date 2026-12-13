# Diablo GBA 0.9.7.9 — 2026-12-13

[**Download the revised 0.9.7.9 source ZIP**](https://github.com/bangooh/diablo-gba/archive/refs/tags/v0.9.7.9.zip) · [한국어 안내](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/README-KO.md#버전별-변경-내용)

This revision keeps the **0.9.7.9** version label, existing save format and
15-color hero palettes. If you downloaded an earlier build, back up your
save first. Use the same revised build on every system in a link party.

**Wounded Townsman · 2026-12-13**

The first conversation with the Wounded Townsman now plays his full
Butcher quest introduction. A save that has already passed this conversation
will keep its progress. Both builds use the existing save format.

**Audio R1 · 2026-12-13**

- In single player at Sound 5 (default), a sword or dagger drop, sword pickup
  or shield pickup plays at 8 kHz via direct DMA when heard alone. Overlapping
  effects, other volume levels and link play keep the 6,144 Hz path for these sounds.
- Reprocessed bow, spell and item sounds from the MPQ to reduce noise and
  distortion at higher volumes. Music and save data are unchanged.
- Across 26 paired Standard combat tests in mGBA, average FPS increased in
  21 cases and stayed the same in five. See the [test results](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/VALIDATION.md#audio-r1).

## 16 fixes retained from the previous 0.9.7.9 update

The game checks character and floor data before writing a save.
**BACKUP HERO** requires an older valid copy. Check your progress before
saving again. The floor 5 and 6 fixes apply to newly generated floors.
Previously saved floors keep their layout.

**Saves and progression**

1. **Black Death and missing heroes.** Black Death can no longer reduce maximum life below 1 HP. This prevents an autosave that made the hero disappear from the list. If the newest copy has an invalid hero or current floor, **BACKUP HERO** can load an older valid copy.
2. **Guest save failure.** If a guest fails to save while leaving, that guest keeps the same combat state as the host. Press **A** to retry or **B** to return to the menu.
3. **Co-op stairs.** A loot notice could make one system interpret the same **A** press as a request to descend while the other stayed put. Both systems now use the acting player's **Down to Level** prompt.
4. **Magic Rock on floor 5.** When Valor and Magic Rock are both active, the game reserves space for the rock stand. In 421 maps with both quests, the number missing the rock fell from **89 to 0**.

**Combat and dungeon travel**

5. **Book of Bone on floor 6.** The game checks for a walkable route from the entrance to a tile within reach of the book. In 1,200 maps, inaccessible books fell from **4 to 0**.
6. **Town Portal.** Autosaves now record the actual arrival tile in both directions. If the dungeon landing is blocked, the game checks adjacent tiles before committing the move.
7. **B during an attack.** Pressing **B** at the instant of a melee hit or bow release no longer cancels the hit or arrow.
8. **Shared experience.** Stone Curse and Telekinesis preserve earlier hits by other players. In an equal-level test worth 100 XP, the first attacker and the player who landed the killing blow went from **0 and 100 XP to 50 XP each**.
9. **Arrows against petrified enemies.** Arrows reaching a petrified target no longer roll for a miss. In the same 100-shot test, hits rose from **44 to 100**. Walls still block arrows.
10. **Acid pools.** Pools form on the last open tile before a wall or closed door. Closing a door clears the pool on its tile. If all projectile slots are full, a player's arrow can replace the pool closest to expiring.
11. **Golem and Fire Wall.** When a player leaves, the game immediately checks which spells remain active. Other players' golems and fire walls keep working without a gap.

**Interface and loot**

12. **Spellbook costs.** Blood Star and Bone Spirit now show the actual mana and life costs, including the extra mana required with Mana Shield.
13. **Armor class.** The character screen and combat now use the same minimum armor class of zero. The stat button also stays hidden when no attribute can be raised.
14. **Music volume.** Switching between volume 1 and mute immediately updates the displayed setting in both directions.
15. **Death menu.** Pressing **R** after death no longer brings back a previous save message.
16. **Solo loot.** New single-player book and scroll drops exclude Heal Other and Resurrect. In a floor 2 test, these spells appeared in **0 of 8,163** eligible drops, down from **1,489**. Existing items and co-op loot remain unchanged.

The figures above come from controlled tests. See the
[before-and-after results](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/VALIDATION.md#sixteen-fixes-in-0979)
for test conditions and sample sizes.

## Other changes in this revision

- **Loot sounds.** When a dagger and a potion drop together, you hear the
  blade and the bottle in order. The game keeps the first three different
  item kinds per update and combines identical sounds. Extra items still
  drop normally.
- **Health and mana globes.** Removed three stray gray pixels from each
  globe while keeping the highlight at the top.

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
and moves an indexed asset lookup to ROM. Before Audio R1, repeated builds of each variant
produced identical hashes. We have yet to confirm whether the reported
save loss on EZ-Flash Omega after a power cycle has the same cause as the
Black Death issue.

This is a **source-only release**. Use your own supported DIABDAT.MPQ.
ROMs, game assets and diagnostic builds are excluded. We used prepared
assets for these builds and did not repeat full extraction from a fresh MPQ.

[Build instructions](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/BUILDING.md) ·
[Build hashes](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/BUILD-0.9.7.9.json) ·
[Validation details](https://github.com/bangooh/diablo-gba/blob/v0.9.7.9/docs/VALIDATION.md)
