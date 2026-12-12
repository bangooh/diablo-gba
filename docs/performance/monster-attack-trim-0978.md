# Monster attack pose trimming trial — 0.9.7.8

Baseline: previous idle/walk/death trial, commit 04ba023630859cf683c56543b4378ceebe3ecfd3.
Only single-player ordinary monster attacks with >=16 poses are additionally
trimmed. Current assets have 16, 18 or 20 poses in that range. Player attacks,
spell effects, special monster actions, short attacks and multiplayer are unchanged.

Pair intermediate display poses separately before/after the actual attack impact.
The boundary is computed with the same duration and monster_defs[kind].impact
used by combat. Preserve first, impact/release and final poses; never show impact
early or carry wind-up across it. Clocks, damage and projectile logic are untouched;
all simulation objects are reused byte-for-byte from the previous trial.
The adapter resides in ROM to keep within IWRAM limits.

## Measured renderer cost (ms)

| Scene | Before mean | After mean | Reduction | Before / after peak |
|---|---:|---:|---:|---:|
| Black Knight (16) | 15.007 | 10.424 | 30.54% | 23.254 / 19.165 |
| Red Storm (18) | 15.494 | 11.196 | 27.74% | 24.292 / 17.456 |
| Advocate (20) | 15.687 | 11.149 | 28.93% | 24.658 / 19.348 |

Raw sums before: [106217, 109663, 111031]; after: [73779, 79246, 78911].
Raw peaks before: [381, 398, 404]; after: [314, 286, 317].

mGBA 0.10.5, GBA Timer0 /1024 at 16,777,216 Hz. Same fixed-seed dungeon,
eight nearby monsters per scenario, fixed camera, staggered attack phases,
20 Hz attack clocks sampled with a two-video-frame display clock step.
480 draws per scenario, first 48 excluded, 432 measured. draw() timing excludes
commit/VBlank wait. No AI, actual damage or projectile spawning is run in this
fixture: it isolates attack animation rendering. This is NOT a physical GBA
or full-game FPS benchmark. Real combat gains depend on other workload.

## Validation and artifact

- Playable Standard ROM: 32 MiB, valid header and ARM ELF.
- SHA-256: 36f56ec0a9584b49a46b9c8c7c99050ddbafe2debb6e80c9aa6adc685b4f4f4f
- Static EWRAM 262088 bytes; IWRAM code 24564 bytes; linker fits.
- Full scripts/test_core.py passes.
- Pose tests cover all counts 1..64 and every impact position, both enabled and
  disabled: monotonic selection, bounds, endpoints, no early/late boundary,
  unchanged short animations.
- All three emulator fixtures finish; rendered scene visually inspected.
- Physical GBA smoothness and long gameplay testing remain outstanding.

Reproduce using scripts/benchmark_animation_trim.py --monster-attacks, with
--baseline-build pointing at the previous animation trial and --trial-build at
this build. Other required arguments: --zig, --runner, --output. The runner is
compiled from tests/animation_benchmark_runner.c against mGBA 0.10.5. The fixture
is tests/benchmarks/monster_attack_benchmark.inc. Generated benchmark ROMs are
not playable distribution builds. Save layout and Standard flash code unchanged.
