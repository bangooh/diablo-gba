# Diablo GBA 0.9.7.11

[Download the source ZIP](https://github.com/bangooh/diablo-gba/archive/refs/tags/v0.9.7.11.zip) · [한국어 안내](https://github.com/bangooh/diablo-gba/blob/v0.9.7.11/README-KO.md#버전별-변경-내용)

Back up your save before updating. Use the same version on all systems for link play (D109).

## Saves

- Standard uses DRED06 for 128 KiB Flash. The driver checks both save banks, writes changed sectors, verifies the data and commits the header sector last. It retries inconsistent reads while preserving the previous valid bank.
- The save format is unchanged. EZ4 keeps its separate banked SRAM driver.

## Monster graphics

- Fixed dark pixels that turned white when the blue Carver died and on its corpse.
- Restored dark pixels across living monster animations. The converter distinguishes transparent gaps from opaque pixels drawn with color index zero. It picks a dark color from the existing palettes, so shading can vary by monster and selection state.
- SPR4 packs pairs of tile rows to fit the repaired animations in a 32 MiB ROM.

## Shrines and fountains

This release includes the 0.9.7.10 changes since the last published version.

- Restored animations and activation sounds. Newly generated Hell floors 13–15 can contain cauldrons outside theme rooms. Previously saved floors keep their layout.
- Telekinesis works on all four fountain types, goat shrines and cauldrons. Murky Pool now accounts for spell duration.

## Build and verification

Follow the [build instructions](https://github.com/bangooh/diablo-gba/blob/v0.9.7.11/docs/BUILDING.md) with your own DIABDAT.MPQ, Zig 0.13.0 and the Arm GNU toolchain. This source release excludes ROMs, game assets and saves.

- Both variants were compiled on Linux using prepared assets and a fresh conversion of living monster animations. Full extraction from scratch was not repeated. Both passed ROM header, sound table and Wounded Townsman voice data checks.
- Each linked ROM matched the reference across 10,152 frames in 118 shared clips for 242 monster IDs. The comparison counted 792,528 restored pixel occurrences across 10,143 frames. All other pixels were unchanged.
- In mGBA, Standard saved and reloaded a new Warrior, Rogue and Sorcerer without an existing save file. Six successive saves through town and dungeon level 1 each loaded in a fresh emulator process.

Physical EZ-FLASH Omega DE Rev. B, EZ4 and link-cable behavior still need verification on this build. The multiplayer S02 E01 report remains open.
