# Diablo GBA — source distribution (0.9.8.1)

## Introduction

A C-based GBA-specific engine developed with reference to Devilution and
DevilutionX. Unofficial fan project by Bangoo; not affiliated with Blizzard
Entertainment or Nintendo. Special thanks to DevilutionX and team Mupung.

[![Watch the Diablo GBA video on YouTube](https://img.youtube.com/vi/I-gR6Kp92YA/hqdefault.jpg)](https://youtu.be/I-gR6Kp92YA)

[Watch Diablo GBA gameplay on YouTube](https://youtu.be/I-gR6Kp92YA)

This source-available package includes the runtime, MPQ asset-generation
scripts, and approved custom font inputs with their existing attribution.
Game artwork, sound, music, videos, ROMs and save fixtures are not included.
Repository: https://github.com/bangooh/diablo-gba

## Version history

### 0.9.8.1

- Party notices now clear without leaving stray letters or covering part of the health globe.
- Wireless clients check their player slot after a temporary adapter error. On an in-game input timeout or slot loss, press A to save your hero and exit, or SELECT to return without saving. To try to rejoin, press SELECT again in Multiplayer while the host is still playing and your slot is free.
- Use 0.9.8.1 on every GBA. Back up your saves. Save formats are unchanged from 0.9.8.0.

See [release notes](docs/RELEASE-0.9.8.1.md) and [build instructions](docs/BUILDING.md).

### 0.9.8.0

**Multiplayer with a Game Link Cable or GBA Wireless Adapters**

- Start a game on your own with **A** and let others join later with **START**. **SELECT** tries to reclaim a disconnected slot. **R** starts a game with three CPU companions.
- Each player sees their own attack target highlighted. The menu shows **WIRELESS** when it detects an adapter. **LINK CABLE** is the default even with no cable attached.
- Back up saves and use 0.9.8.0 on all systems. Standard checks active save data and skips unvisited floors. EZ4 retains banked SRAM. Saving on Omega DE Rev. B remains under investigation.

See [release notes](docs/RELEASE-0.9.8.0.md) and [build instructions](docs/BUILDING.md).

### 0.9.7.11

**Standard saves and monster graphics**

- Standard uses DRED06 for 128 KiB Flash saves. It verifies the new data before writing the header and retries inconsistent reads. EZ4 keeps its banked SRAM driver. Back up your save before updating.
- Fixed white pixels on the blue Carver during death and on corpses. Restored missing dark pixels in living monster animations without changing the existing colors of visible pixels.
- Run [full asset generation](docs/BUILDING.md#complete-mpq-generation) with Zig 0.13.0 and the Arm GNU toolchain. See the [release notes](docs/RELEASE-0.9.7.11.md) for verification and hardware limits.

### 0.9.7.10

**Shrines and fountains**

- Restored shrine and fountain animations and interaction sounds. Hell floors 13–15 can now generate cauldrons outside theme rooms.
- Extended Telekinesis to all four fountain types, goat shrines and cauldrons. Murky Pool now accounts for spell duration.
- Saves retain their format. Existing floors keep their layout. All link players must use protocol D109.
- Use [full asset generation](docs/BUILDING.md#complete-mpq-generation) for this version. The multiplayer S02 E01 save error remains under investigation.

### 0.9.7.9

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
  21 cases and stayed the same in five. See the [test results](docs/VALIDATION.md#audio-r1).

The save format is unchanged. Back up your save before updating and use the
same build on every system in a link party. The quest placement fixes apply
to newly generated floors. Existing saved floors keep their layout.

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

[See the test conditions and results](docs/VALIDATION.md#sixteen-fixes-in-0979).
Recovery needs a surviving valid copy. We do not know whether the reported
save loss on EZ-Flash Omega after a power cycle shares the same cause as
the Black Death issue.

**Other changes in 0.9.7.9**

Removed three stray gray pixels from each globe. When a dagger and a potion drop
together, their sounds now play in order.

At dungeon stairs, **A** takes you down only when `DOWN TO LEVEL` appears.
Doors open and close with less delay, and crowded fights with spells and
projectiles run more smoothly. Chests, sarcophagi and ordinary barrels now
play their own sounds even when empty.

The character screen keeps its UI colors stable during stat selection.
Long descriptions and reward menus no longer cover the health and mana globes.

The tested Standard and EZ4 builds restore missing black pixels on all three heroes
and eight town NPCs while keeping the 15-color hero palettes.
The [sprite repair](docs/performance/opaque-zero-audit-0979.md) runs
automatically when building with Zig. See the [release notes](docs/RELEASE-0.9.7.9.md)
and [build record](docs/BUILD-0.9.7.9.json).

### 0.9.7.8

Five brightness presets and fixed UI colors, original fast maps, and the
Standard RAM byte-write save fix. Diagnostic screens and probes are removed.
See [changes, RAM Test A explanation and validation results](docs/RELEASE-0.9.7.8.md).

### 0.9.7.7

Move the corner minimap diagonally on diagonal steps, and target enemies as
far below the hero as above.
See [changes and validation limits](docs/RELEASE-0.9.7.7.md).

### 0.9.7.6

Stop diagonal walking from wobbling, and show the LEVEL/DIFFICULTY label in the
minimap's colour only while the minimap is on.
See [changes and validation limits](docs/RELEASE-0.9.7.6.md).

### 0.9.7.5

Add a 64×64 corner minimap (Options > Minimap: Right, the new default, or
Center), colour the ending movie, animate the epilogue and restore the 75%
wall stipple on floors 1–4.
See [changes and validation limits](docs/RELEASE-0.9.7.5.md).

### 0.9.7.4

Stop stippling wall faces in front of thick wall mass, where the player cannot
walk behind them, on every dungeon level.
See [fixes and validation limits](docs/RELEASE-0.9.7.4.md).

### 0.9.7.3

Fix the CPU rogue firing without a target and the brief idle pose CPU party
members showed between steps.
See [fixes and validation limits](docs/RELEASE-0.9.7.3.md).

### 0.9.7.2

Restore complete MPQ generation from the public tree, fix hero sprite
corruption when monsters die in freshly generated builds, and reduce minimap
and floor-list work per frame.
See [fixes and validation limits](docs/RELEASE-0.9.7.2.md).

### 0.9.7.1

Fix monster continuous spell damage and Balrog attack timing, restore the missing
lightning-resistance row, and improve new-game quest seed variation.
See [fixes and validation limits](docs/RELEASE-0.9.7.1.md).

### 0.9.7

Renderer and VBlank scheduling improvements, menu sounds, smoother co-op motion,
and restored co-op music with a separate item-effect cache.
See [changes, measurements and validation limits](docs/RELEASE-0.9.7.md).

### 0.9.6

ROM-resident simulation modules now use Thumb/O2. Matched mGBA tests show
higher rendering FPS in the measured scenes; physical GBA performance and
link-cable behavior still need testing. Offline CPU parties remain available
even when the serial port identifies the console as a client.
See [changes and validation](docs/RELEASE-0.9.6.md).

## Build and check

See [build instructions](docs/BUILDING.md) and the
[asset-generation guide](docs/REGENERATION.md). The complete generation entry point
is `scripts/regenerate_complete.py`; a legally obtained `DIABDAT.MPQ` is required.
The historical `game-source/build-recipe.py --graphics` is not the supported
clean-generation entry point.

Asset-free checks require Python 3.12+ and a native C compiler:

```sh
python scripts/check_public_tree.py
python scripts/verify_reference_sources.py
python scripts/test_core.py
```

## License and provenance

The root [Sustainable Use License](LICENSE.md) governs this project's code
contributions; upstream-derived material retains its upstream terms and notices.
See [NOTICE](NOTICE.md) and [third-party scope](docs/THIRD_PARTY.md).
No game-asset rights are granted.
This non-commercial license is not an OSI-approved open-source license.
The checks are not legal clearance or proof of independent authorship for every line.

## Verified scope

Before Audio R1, Standard and EZ4 reached the main menu in mGBA. Two builds of each
variant from the same prepared assets produced byte-identical results.
The initial 0.9.7.9 floor 13 test with 24 monsters, a nearby wall and enemy
projectiles averaged 37.86 fps with Fire Wall and 44.10 fps with Chain
Lightning. The [validation summary](docs/VALIDATION.md) covers earlier
integration checks.

The developer tested the pre-R1 build on GBA hardware. The builds used prepared
assets. We did not repeat the full asset generation process from a fresh MPQ.

Windows users: see the [WSL setup and MPQ checksum guidance](docs/BUILDING.md#windows-setup-wsl2).
