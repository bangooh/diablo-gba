# 0.9.7.8 animation trimming experiment (2026-12-08)

Base: b098dfb3c3cbe05e76b55c3446d42dcf1637156e. Standard flash variant.
This is an experimental build, not a new numbered release.

Single-player hero/monster idle animations with at least 6 poses, walks with
at least 16 poses, and ordinary monster deaths with at least 12 poses pair
intermediate display frames. Original asset counts/strides and clocks remain
unchanged. Both endpoint poses are retained. For an even count, the final pose
starts one original pose interval earlier. Short animations, multiplayer,
attacks, spells, hit reactions and Diablo's looping finale remain unchanged.
Hero death was already static. Town NPC animations are unchanged.

This reuses existing decoded/masked sprite caches. No asset bytes are deleted:
the ROM remains 32 MiB. It changes neither save structure nor flash routines.

## Controlled renderer measurements

mGBA 0.10.5, emulated GBA Timer0 /1024, 16,777,216 Hz CPU. Deterministic seed
0x0978, eight nearby zombies placed on walkable floor cells, fixed player and
camera. No AI or game_step calls. Walking samples replay a 48-tick pose cycle
with a small positional offset; this is not a full traversal benchmark.
Death samples repeatedly animate four corpses. All modes use the real renderer,
lighting, masking and VRAM commit path. Each mode draws 480 samples, discarding
48 warm-up samples; the remaining 432 measure draw(), excluding VBlank waits
and commit time. The frame clock advances identically by 2 per sample.

| Scene | Original mean draw | Trial mean draw | Reduction | Original / trial peak |
|---|---:|---:|---:|---:|
| Idle | 8.514 ms | 7.049 ms | 17.21% | 20.081 / 20.081 ms |
| Long walk | 19.742 ms | 12.792 ms | 35.21% | 24.170 / 23.865 ms |
| Death | 14.790 ms | 9.432 ms | 36.22% | 23.193 / 23.193 ms |

Raw Timer0 sums: original [60261, 139732, 104679], trial [49889, 90539, 66761].
Peaks: original [329,396,380], trial [329,391,380]. The trial repeated with
identical results. Mean cost improves, but worst-case frames remain almost
unchanged. These are synthetic rendering reductions, NOT measured gameplay FPS
increases or physical GBA results. Crowds, camera scrolling, AI, effects and
VBlank scheduling can change the benefit substantially.

## Validation

- Unmodified baseline rebuilt byte-for-byte: SHA-256
  a2e37d40378ae612298a232d64cce443cc36285871c45cd38dfb7013d8191f86.
- Standard trial builds with valid GBA header and ARM ELF.
- Complete scripts/test_core.py suite passes, including both frame-trim settings.
- Frame tests cover 1..64 poses: bounds, monotonic progression, endpoint
  preservation, unchanged short animations, and expected distinct pose counts.
- Emulated renderer fixtures complete all three scenarios and display the scene.
- No physical GBA smoothness/playthrough/save validation performed for this trial.

## Reproduction

Build the original parent into BASELINE and this branch into TRIAL with
`game-source/build.py --zig /path/to/zig-0.13.0 --output DIRECTORY`, using the
same private generated assets. Build mGBA 0.10.5 as a shared library and compile
`tests/animation_benchmark_runner.c` against its include/library directories.
Then run:

```sh
python scripts/benchmark_animation_trim.py --zig /path/to/zig \
  --baseline-build BASELINE --trial-build TRIAL \
  --runner /path/to/animation-benchmark-runner --output /tmp/animation-bench
```

The helper creates a separate source copy and renderer-only ROMs. Those fixture
ROMs are not playable builds and must not be distributed as the gameplay trial.
The original fixture disables the pose helper and reuses the baseline simulation
objects; the trial fixture reuses trial simulation objects. Do not pass the same
build directory for BASELINE and TRIAL.

For physical testing, compare the same save and area with the released Standard
ROM: idle near monsters, moving among zombies, and killing several monsters in
succession. Assess stutter and death/walk naturalness in addition to frame rate.
