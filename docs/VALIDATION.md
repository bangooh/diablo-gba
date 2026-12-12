# Validation scope

## 0.9.7.9 release checks

We used Zig 0.13.0 with prepared assets for both [32 MiB builds](BUILD-0.9.7.9.json).
Standard and EZ4 reached the main menu in mGBA 0.10.5 with the correct
version labels. Each variant was built twice from the same inputs, with
identical hashes on repeat. Both passed header, ELF and static memory checks.
All 1,410 linked asset references matched their input bytes in each ROM.
The release builds exclude benchmark controls.

### Checks for the revised 0.9.7.9 build

- **Drop audio.** An mGBA test opened a medium chest on a controlled
  first-floor map. The dagger and mana potion used to produce only the
  potion cue. The revised mixer played 28 then 27. A separate injected
  three-item event started the sword, potion and gold sounds on video
  frames 0, 54 and 116. Inventory and monster drops retained the normal
  dagger sound. Host tests cover both orders, repeated sounds, the
  three-kind limit, pickup priority and co-op scheduling.
- **Saves.** In mGBA, Standard loaded a valid save from the initial build
  and recovered an older copy when the latest character had invalid
  maximum life. The 128 KiB image stayed unchanged until the next save.
  After that save, the previous valid 64 KiB bank was still intact.
  A host test of the life drain handled 31 Black Death hits at level 2.
  The EZ4 page model also tested 16 interrupted writes and page aliasing.
- **Travel and quests.** Host tests check saved portal positions, blocked
  destinations, retry and stair arrivals. In seeds 1–1,200, all 421 floor 5
  maps with both quests placed Magic Rock, and all 1,200 floor 6 maps had
  reachable books and entrances. Existing saved floors are preserved.
- **Combat and display.** Host checks cover attack timing, shared experience,
  petrified targets and acid pools. The globe renderer tests both colors at
  all 29 fill heights. In mGBA, Standard also ran a four-member CPU party.
  These controlled tests do not establish real link timing.

### Measurements from the initial 0.9.7.9 build

The following performance measurements predate the stability and item
audio changes. We did not rerun these benchmarks for this revision.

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
