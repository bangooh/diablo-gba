# Warrior CL2 coverage trial for R3

Base revision `9573044` uses a 15-color Warrior palette. CL2 specifies a
transparent run independently of its painted color indices. A literal zero
or a repeated zero paints black. Mapping all three to a transparent nibble
left holes in the shield and removed ground shadows.

The repair samples CL2 twice on the original 64×64 grid. The second pass
keeps painted zeros visible and supplies only the coverage mask. The
`keep` mode preserves every previously painted pixel, using the nearest
nonzero slot for missing black (slot 13, RGB555 components 1, 0, 0).
The palette itself stays byte-identical. This includes the original solid
black ground shadows. There is no separate outline or gap-filling filter.

## Reproduction

Start with R3's private generated assets, the matching game archive, the
dependencies in requirements-assets.txt, a host C compiler and Zig 0.13.0.
Use new directories outside the checkout. The second pass repacks related
Warrior poses and remaps external references without increasing patch depth.

```sh
python3 scripts/test_core.py
python3 game-source/build.py --zig "$ZIG" --output "$WORK/base"
python3 game-source/tools/restore_warrior_skin.py --palette-mode keep \
    --mpq "$MPQ" --baseline-build "$WORK/base" --output "$WORK/coverage"
python3 game-source/tools/compact_warrior_pool.py --source "$WORK/coverage" \
    --baseline-build "$WORK/base" --output "$WORK/packed"
python3 game-source/build.py --zig "$ZIG" --source-root "$WORK/packed" --output "$WORK/rom"
```

## Results

The production decoder matched the source opacity masks across all 20,528
Warrior frames in 255 clips, with 1,640,492 restored pixels counted across
frames. This includes 187,845 literal and 1,452,647 repeated zeros. Repacking
saved 284,319 bytes and preserved all 60,432 pooled frames relative to the
restored input. All 40,072 non-Warrior pooled frames matched R3.

The 32 MiB build leaves 6,468 bytes of ROM space. Its SHA-256 is
`7109feba789571c286df55562305be0ad4acac7c4fa2f9ae56d577fc4b26a89a`.

In mGBA 0.10.5, seven fixed-step scenes (2,100 frames) showed only the
restored palette color in the RGB differences. Separate timing tests used
120 warm-up and 1,800 measured video frames per scene and build. The
maximum refresh interval was unchanged in every scene tested.

| Seed | Scene | R3 FPS | Trial FPS |
|---|---|---:|---:|
| 0x0978 | Town idle | 59.73 | 59.73 |
| 0x0978 | Town walking | 52.16 | 52.13 |
| 0x0978 | Melee crowd | 41.74 | 41.98 |
| 0x0978 | Crowd and Fire Wall | 38.29 | 38.23 |
| 0x0978 | Wall crowd | 50.74 | 50.47 |
| 0x0978 | Wall barrage and Fire Wall | 37.79 | 37.79 |
| 0x0978 | Wall barrage and Chain Lightning | 44.73 | 44.10 |
| 0x0979 | Wall barrage and Fire Wall | 39.09 | 39.12 |
| 0x0979 | Wall barrage and Chain Lightning | 47.52 | 47.45 |

These measurements cover single-player emulation only. Physical GBA and
link play remain untested.
