# Warrior native-skin palette trial (0.9.7.8)

Based on the monster-attack animation trial plus general performance fixtures.
This asset-only trial preserves the existing executable objects, animation
selection/counts, save layout, Standard flash routines and brightness presets.

The native Warrior CL2s use the L1 palette's 192..207 yellow-brown ramp for skin
(and some similarly colored details). The old nearest-color conversion mapped
much of that ramp into neutral/gray-brown slots. Reserve three existing 4bpp slots
for native entries 196, 201 and 205 (bright/mid/shadow), after normal RGB555
quantization. Non-skin source indices cannot map to those slots. No global red
or warmth filter is applied; the existing +18% hero saturation is unchanged.

Slots 15,14,12 replace three dark old colors. Thus Warrior equipment shadows can
quantize differently within the same 15-color budget; equipment is not promised
pixel-identical. Gray metal colors remain neutral. Other classes retain exact
pixels and their original palettes. Whole-game brightness/lighting is unchanged.

Coverage: all three armor tiers and nine weapon families, town/dungeon idle and
walk, weapon attacks, hit, shield block, FM/QM/LM spell poses and terminal death
poses. Native source frame layouts were checked against the existing generated
art before replacement (20,528 Warrior frames). Both sparse pools are rebuilt
using existing decoder formats, retaining original nodes needed by other classes
and LM external references. Unreferenced old nodes are omitted. Alpha index0 and
all selected frame sequences remain unchanged.

## Validation

- Original palette SHA256: a935c61eeab790f4646636c7235381097394fb37bc3402d9d0fa572cf8a2e35f.
- Production C decoder verified 60,432 pooled frames.
- 40,072 non-Warrior pooled frames remain pixel-identical to the previous assets.
- Main + lightning pools: 9,754,342 -> 9,729,173 bytes (25,169 bytes smaller).
- Complete scripts/test_core.py passes; GBA header and ARM ELF pass.
- 32 MiB playable Standard ROM, unchanged static EWRAM 262088 bytes and
  IWRAM code 24564 bytes.
- ROM SHA256: 1a37059bab850cc814c38141159692ae91da030369d57c60951517009afc15d0.
- Same full-loop emulator fixture: town idle 59.73 -> 59.73 FPS, town movement
  51.80 -> 51.80, 24-monster melee 36.20 -> 36.47. No regression observed in
  these short samples; the small melee difference is not a claimed optimization.
- Native/current/trial sprite comparison and rendered town screen inspected.
- Physical GBA SP color approval remains outstanding.

## Rebuild

Use a clean generated asset directory from the preceding trial and Zig 0.13.0.
Requires the user's DIABDAT.MPQ plus Pillow, NumPy, mpyq and dclimplode. The script
writes a separate complete source/asset tree, not the original generated directory.
Source art and converted art are not included in this public repository.

```sh
python game-source/tools/restore_warrior_skin.py --mpq /path/to/DIABDAT.MPQ \
  --baseline-build /path/to/attack-trial --output /tmp/warrior-skin
python game-source/tools/verify_warrior_skin.py \
  --baseline-build /path/to/attack-trial --output /tmp/warrior-skin
python game-source/build.py --zig /path/to/zig-0.13.0 \
  --source-root /tmp/warrior-skin --reuse-objects /path/to/attack-trial \
  --output /tmp/warrior-skin-build
```

The baseline objects must match the unchanged current gameplay code and its
assets. The generated warrior-skin-report.json records source hashes, changed
asset hashes and decoded frame hashes. Existing cast-restoration manifests in
the isolated copy describe the prior palette; they must not be treated as valid
post-skin manifests or used to rerun the old packers on the trial assets.
