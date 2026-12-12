# Validation scope

## 0.9.7.9 release checks

We used Zig 0.13.0 with prepared assets for both [32 MiB builds](BUILD-0.9.7.9.json).
Standard and EZ4 reached the main menu in mGBA 0.10.5 with the correct
version labels. Building Standard again from the EZ4 staging copy reproduced
the original Standard ROM byte for byte. Both builds passed header, ELF and
static memory checks. Neither ROM contains the benchmark controls.

- **Combat.** The Standard test harness placed 24 monsters near a wall on
  floor 13, using seed `0x0978`. After 120 warm-up frames, we counted game
  screen updates over 1,800 video frames per scene. The 0.9.7.8 code and the
  new code ran with the same prepared graphics. Fire Wall averaged 18.18
  and 37.86 fps respectively. Chain Lightning averaged 25.05 and 44.10 fps.
  The earlier [R3 measurements](performance/magic-walls-0979-r3.md) cover
  more layouts and precede the final HUD, audio and door changes.
- **Doors.** On floors 5–8 a level 8 Warrior opened a door in six scenes with
  other actors removed. Redrawing 24 tiles instead of 132 reduced the display
  interval from 8–9 video frames to 3. Crossing an already open door still
  took at most 2–3 video frames between updates. Separate fixed-step replays
  compared the two redraw methods for Cathedral, Catacombs and Caves doors.
  Across 11 scenes and 44 state changes, all 1,210 screens and depth checks
  matched. The packing check also covers both door orientations in each area.
- **HUD.** In town, on floor 5 and in a crowded fight, four and five lines
  of text previously obscured 84 and 106 mana pixels. Both counts fell to
  zero. The reward and deletion menus preserved both globes. Host checks
  also cover HUD palette writes during stat selection and the matching
  travel prompt required for the A button.
- **Sound.** All five container types started their sound when empty and
  when dropping items. All five loot cases also started the item channel.
  Host tests cover co-op ordering, muted effects, failed placement and traps.

We did not repeat full extraction from a fresh MPQ for this version.
Physical cartridge timing, speaker output, save persistence on flash carts
and real link-cable play remain unverified for 0.9.7.9.

## Asset-free checks

The repository checks public file content, pinned reference hashes, required font
inputs and 34 lobby departure, rejoin and launch regression cases.
Save tests exercise all three distributed flash implementations with interruption
budgets for initial and replacement commits, corrupt-newest-bank fallback, range
checks and maximum-size archives. They model faults between operations, not
physical partial-sector erases or EZ4 hardware timing. Floor-validation tests
compile production layout declarations with synthetic item-count boundaries;
codec tests cover round trips, truncated network packets and output guards.
Run the three
commands in [README.md](../README.md); CI runs them on pushes and pull requests.

## Integration coverage

Previous integration checks covered Diablo 1.0 MPQ generation, Standard/EZ4 ROM
compilation and Standard-ROM tests in mGBA 0.10.3: fresh character creation,
town/dungeon entry, 128KB save and reload, and floor 5/16 loads.
These integration tests were not rerun during repository cleanup.

The [build guide](BUILDING.md) lists the MPQ inputs used in earlier tests. Compilation and emulator
checks do not establish hardware or every quest/difficulty combination's
compatibility. Windows/macOS host generation has not been tested.

The save-hardening changes add `-fno-strict-aliasing` and validate archived
coordinates and indices before single-player or cooperative floor application.
They preserve the archive layout/version. Fresh Standard/EZ4 ROM recompilation
and static memory budgets were verified for [0.9.6](RELEASE-0.9.6.md), using
existing generated assets. Hardware save/load behavior remains unverified;
host tests do not establish those results. Rebuild all objects after the compiler
flag change.
