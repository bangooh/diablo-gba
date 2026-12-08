# Warrior native skin and hair trial (0.9.7.8)

This asset-only experiment trades armor midtones for skin and hair fidelity. It
extends the previous three-skin-color trial, retaining the same 4bpp format,
15 visible palette slots, sprite dimensions, animation timing, and renderer.
It is based on the monster attack animation trial, not a new release.

## Palette choice

The native Warrior WLN head pixels were inspected in front and rear views.
The hair includes native indices 206/207, 174, and 223; these are dark brown
and dark reddish shades. Treating the entire head as bright skin is incorrect.

| Slots | Colors / purpose |
| --- | --- |
| 3, 4, 8, 12, 14, 15 | Native 196, 200, 202, 204, 206, 207: six skin-ramp shades, including dark hair |
| 9, 13 | Native 174 and 223: dark hair/outline shades |
| 1, 2, 6, 7 | Four metal grayscale levels, retaining highlights and silhouettes |
| 5, 10, 11 | Existing red/brown material colors |
| 0 | Transparency |

Native indices 192..207 map only to the six skin-ramp slots. Other source
colors map to the other nine slots. This is source-index classification, not
spatial skin segmentation: accessories sharing the native ramp also change.
Only the Warrior's first 32 palette bytes are replaced. Rogue and Sorcerer
palettes and decoded frame pixels are preserved.

RGB colors are rounded to GBA's five-bit channels. Runtime brightness and
hero saturation settings remain unchanged. The comparison image shows asset
colors before those runtime transforms; it is not a promise of exact PC RGB
colors on a physical GBA display.

## Reproduction

Run from the game-source directory with the native MPQ and generated assets
from the preceding release available:

```sh
python tools/restore_warrior_skin.py --root . --mpq /path/DIABDAT.MPQ \
  --baseline-build /path/attack-trial --output /path/skin-hair/source \
  --palette-mode skin-hair
python tools/verify_warrior_skin.py --root . \
  --baseline-build /path/attack-trial --output /path/skin-hair/source
python build.py --zig /path/zig-0.13.0 --source-root /path/skin-hair/source \
  --output /path/skin-hair/build --reuse-objects /path/attack-trial
```

Omitting `--palette-mode` preserves the previous three-skin-color recipe.
Generated graphics and the native archive are not included in the public repo.

## Visual comparison

The four sampled poses are WLN directions 0 and 4, WMN direction 3, and WHN
direction 3. At the same 64px nearest-neighbor sampling, RGB channel RMSE
against the native palette changed as follows (lower is closer):

| Source-index group | Previous skin trial | This trial |
| --- | ---: | ---: |
| 192..205, skin ramp | 11.70 | 7.64 |
| 206/207/174/223, dark shades also used by hair | 16.96 | 4.22 |
| 240..254, gray ramp | 9.75 | 11.78 |

These are palette-distance measurements over the sampled sprites, not a
perceptual score or a segmented measurement of hair alone. The expected cost
is coarser armor shading, especially in medium and heavy armor.

## Validation

- 20,528 native Warrior frames verified against the previous source layout.
- 60,432 pooled frames decoded through the production C decoder.
- 40,072 non-Warrior frames and all non-Warrior palette bytes unchanged.
- No reference depth repairs or flattened chains needed.
- Shared frame pools: 9,754,342 -> 9,647,478 bytes (106,864 bytes saved).
- Playable ROM: 33,554,432 bytes; GBA header and ARM ELF checks passed.
- Static EWRAM: 262,088 bytes; IWRAM code: 24,564 bytes, unchanged.
- ROM SHA256: `7ec97a35a6e3a7e619ac6a3879f3a696ab54bbef05baaeea379a3a42f2533454`.

Using the existing mGBA 0.10.5 fixture, 120 warmup + 1,800 measured video
frames per scene, committed frame rates were:

| Scene | Previous skin trial | This trial |
| --- | ---: | ---: |
| Town idle | 59.73 | 59.73 |
| Town walking | 51.80 | 51.80 |
| 24-monster crowd | 36.47 | 36.40 |

These checks show no meaningful performance change in the sampled scenes.
They do not validate physical cartridge behavior or long-session saves.
The playable ROM excludes the benchmark fixture and diagnostic UI.
