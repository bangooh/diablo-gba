# Validation scope

## 0.9.7.9 release checks

### Wounded Townsman

The [build record](BUILD-0.9.7.9.json) covers Standard and EZ4 with Wound01.
These Linux builds used prepared graphics and regenerated audio. Each build
verified 229 effect entries and the linked 61,910-byte voice payload. The
last compression pass saved 76,154 bytes and matched all 60,432 decoded frames.

In mGBA 0.10.5, a new hero was placed near the NPC via test coordinates.
An A press advanced the Butcher quest from 1 to 2. Voice 55 decoded all
123,819 samples over 1,204 frames. Both games displayed GAME SAVED and
restored position (26, 33) and stage 2 from a 128 KiB save in a new process.
Standard used stock mGBA. Stock mGBA failed the EZ4 save probe, so the EZ4
test used a cartridge model with two separate 64 KiB pages. Physical EZ4
power cycling and SD writeback remain untested.

On Linux x86-64, the median of ten passes through the host decoder via
Python ctypes was 2.981 → 2.987 µs/frame for 55,896 SPR1 frame references.
The 261 frames that gained one reference step measured 3.156 → 4.326 µs
each (100 repetitions per pass). These figures include host call overhead.
GBA frame rates for this packing change have not been measured.

### Audio R1

Both earlier Audio R1 builds matched all 1,413 linked asset
references and ran at 59.73 fps in town in mGBA. The host tests checked
2,100 FIFO refill cases. The following comparisons use Standard in mGBA
on floor 13 near a wall with 24 enemies and incoming projectiles. We
warmed up for 120 frames and measured 1,800 frames per run.

| Scenario | Fire Wall, before → R1 (fps) | Chain Lightning, before → R1 (fps) |
| --- | ---: | ---: |
| Sound 5 | 37.76 → 37.76 | 44.60 → 44.63 |
| Sound 5, scripted bow, spells and simultaneous drops | 36.14 → 36.73 | 41.18 → 42.14 |
| Sound 10, no extra cues | 34.61 → 36.73 | 39.49 → 42.04 |

These are six of 26 comparisons. Average FPS increased in 21 and matched
in five at the reported precision. These figures cover emulator averages,
not individual frame times or physical cartridge performance.

### Before Audio R1

The developer tested 0.9.7.9 on GBA hardware. The measurements below
come from the host tests and mGBA runs described in each section.

We used Zig 0.13.0 with prepared assets for both 32 MiB builds.
Standard and EZ4 reached the main menu in mGBA 0.10.5 with the correct
version labels. Each variant was built twice from the same inputs, with
identical hashes on repeat. Both passed header, ELF and static memory checks.
All 1,410 linked asset references matched their input bytes in each ROM.
The release builds exclude benchmark controls.

### Sixteen fixes in 0.9.7.9

The numbers here match the [English](../README.md) and [Korean](../README-KO.md)
change lists. Both builds carry the same version label. The initial source was
[8e54019](https://github.com/bangooh/diablo-gba/commit/8e54019ed069405ec74f80a3fb5992195b297072).
The [revised build record](BUILD-0.9.7.9.json) identifies the new Standard and
EZ4 ROMs by SHA-256. The counts below describe controlled tests. They do not
estimate the frequency of these issues in normal play.

#### Saves and progression

| # | Test | Initial behavior | Revised result |
|---|---|---|---|
| 1 | Level 2 Sorcerer with Mana Shield, 31 unblocked Black Death hits | Maximum life fell to 1/64 HP internally. An autosave could leave the hero missing on reload. | Maximum life stopped at 1 HP. Manual save, autosave and reload succeeded. |
| 2 | Simulate a failed save while a guest tries to leave | Only the guest reset combat state. The two peers' checksums diverged. | The checksums stayed equal. The guest could retry with A or return to the menu with B. |
| 3 | Replay the same A press near the stairs with a loot notice for one player | One peer requested another floor while the other did not. | Both peers agreed on the acting player's prompt and travel request, including at 99, 100, 65,535 and 65,536 ticks. |
| 4 | Floor 5 with both Valor and Magic Rock active | 89 of 421 maps lacked the rock stand. | 0 of 421 lacked it after reserving space for the quest objects. |

The Standard mGBA test loaded a valid earlier save and also tested two copies
where the newer one had a valid checksum but an invalid hero. **BACKUP HERO**
opened the older valid copy. The 128 KiB image stayed identical until the next
save. That save preserved the older 64 KiB bank. The EZ4 page model covered
16 interrupted writes and two pages pointing to the same memory. Recovery
requires a valid copy. We have not established the cause of the EZ-Flash
Omega report of lost progress after powering off.

#### Combat and dungeon travel

| # | Test | Initial behavior | Revised result |
|---|---|---|---|
| 5 | Reach an interaction tile beside the Book of Bone on floor 6 | 4 of 1,200 maps failed, at seeds 9, 653, 900 and 1081. | 0 of 1,200 failed. The book and entrance were reachable. |
| 6 | Save and reload immediately after using a Town Portal in either direction | The saved position could differ from the actual landing. | Position and movement state matched the landing. A blocked arrival with no safe neighbor left the origin and portal intact. |
| 7 | Press B on impact and one tick to either side, testing melee and bow attacks | On the impact tick, the hit or arrow disappeared. | Each attack produced one hit or arrow. The rejected spell did not fire later or spend mana. |
| 8 | Two equal-level players, 100 XP. Player 1 hit first, then player 2 used Stone Curse or Telekinesis and killed the target. | Player 1 received 0 XP and player 2 received 100. | Each received 50 XP with either spell. A new monster in the same slot inherited no credit. |
| 9 | Fire 100 arrows at a petrified enemy with the same random sequence | 44 hits, 56 misses. | 100 hits, 0 misses. A separate wall obstruction still blocked the arrow. |
| 10 | Acid hitting walls or doors, closing a door and filling the eight projectile slots | Pools could occupy an impassable tile and leave no free slot for a bow shot. | Pools stayed on open ground. A closing door cleared only its own tile. With no free slot, a bow shot could reclaim the shortest-lived pool. |
| 11 | Remove player 2, 3 or 4 while the host has a Golem and Fire Wall | Removing player 2 temporarily hid the golem from collision checks. Removing player 3 interrupted Fire Wall detection. | Both effects remained detectable immediately after each departure. The departing player's effects were removed. |

The two floor tests used campaign seeds 1–1,200. Only 421 of those had both
quests on floor 5. These placement fixes apply when generating a new floor.
An existing saved floor keeps its objects and progress.

#### Interface and loot

| # | Test | Initial behavior | Revised result |
|---|---|---|---|
| 12 | Level 1 Blood Star and Bone Spirit without a class discount | The spellbook showed only the base mana cost. | Blood Star showed 25 MP and 5 HP. Bone Spirit showed 24 MP and 6 HP. With Mana Shield each showed and spent 30 MP. |
| 13 | Equip The Celestial Star on a starting Warrior | The screen showed −4 armor while combat used 0. | Both used 0. Separate checks covered the stat button at each class cap. |
| 14 | Switch between music volume 1 and Off in both directions | The label could keep the old setting. | The label updated immediately in both directions in mGBA. |
| 15 | Press R on the death menu | R could reopen a stale save message. | The death menu stayed open. The shortcut still worked while alive. |
| 16 | Single player, floor 2, level 3 monster. Scan two million item seeds and count only the 8,163 eligible book and scroll drops. | 1,489 of 8,163 rolled Heal Other or Resurrect. | 0 of 8,163 rolled either spell. A separate test compared 16,384 paired solo and co-op rolls. |

The host tests run game code on a development computer. The co-op tests
simulate peers, and the Standard mGBA run used a four-member CPU party.
Both ROM variants use the same save layout as the initial release.

The [core test runner](../scripts/test_core.py) includes regression cases for
[saves](../tests/test_flash.c), [co-op](../tests/test_coop_consistency.c),
[portals](../tests/test_portal_save.py), [combat](../tests/test_combat_regressions.c),
[menus and spells](../tests/test_ui_consistency.c) and [items](../tests/test_item_consistency.c).
To repeat the full dungeon sweep with generated assets available, run
`python3 tests/test_quest_generation.py --seeds 1200`.

#### Other checks in this revision

- **Globes.** The renderer test checks both lower-right arcs at all 29 fill heights.
- **Drop audio.** An mGBA test opened a medium chest on a controlled
  first-floor map. The dagger and mana potion used to produce only the
  potion cue. The revised mixer played 28 then 27. A separate injected
  three-item event started the sword, potion and gold sounds on video
  frames 0, 54 and 116. Inventory and monster drops retained the normal
  dagger sound. Host tests cover both orders, repeated sounds, the
  three-kind limit, pickup priority and co-op scheduling.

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
