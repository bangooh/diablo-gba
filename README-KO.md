# Diablo GBA 0.9.8.1 source distribution — English / Korean

## English

### Introduction

This is an unofficial fan project by Bangoo: a C-based GBA-specific engine
developed with reference to Devilution and DevilutionX. It is not an official
Blizzard or Nintendo product. Special thanks to DevilutionX and team Mupung.

[![Watch the Diablo GBA video on YouTube](https://img.youtube.com/vi/I-gR6Kp92YA/hqdefault.jpg)](https://youtu.be/I-gR6Kp92YA)

[Watch Diablo GBA gameplay on YouTube](https://youtu.be/I-gR6Kp92YA)

The package includes game code, MPQ conversion tools and existing attributed
3×5, 5×5 and 7×7 font inputs. Game artwork, audio, videos, MPQs, ROMs and saves
are not included. The 7×7 font is stored in 8×8 cells. Existing font attribution
notices are preserved.

### Version history

#### 0.9.8.1

- Party notices now clear without leaving stray letters or covering part of the health globe.
- Wireless clients check their player slot after a temporary adapter error. On an in-game input timeout or slot loss, press A to save your hero and exit, or SELECT to return without saving. To try to rejoin, press SELECT again in Multiplayer while the host is still playing and your slot is free.
- Use 0.9.8.1 on every GBA. Back up your saves. Save formats are unchanged from 0.9.8.0.

See [release notes](docs/RELEASE-0.9.8.1.md) and [build instructions](docs/BUILDING.md).

#### 0.9.8.0

**Multiplayer with a Game Link Cable or GBA Wireless Adapters**

- Start a game on your own with **A** and let others join later with **START**. **SELECT** tries to reclaim a disconnected slot. **R** starts a game with three CPU companions.
- Each player sees their own attack target highlighted. The menu shows **WIRELESS** when it detects an adapter. **LINK CABLE** is the default even with no cable attached.
- Back up saves and use 0.9.8.0 on all systems. Standard checks active save data and skips unvisited floors. EZ4 retains banked SRAM. Saving on Omega DE Rev. B remains under investigation.

See [release notes](docs/RELEASE-0.9.8.0.md) and [build instructions](docs/BUILDING.md).

#### 0.9.7.11

**Standard saves and monster graphics**

- Standard uses DRED06 for 128 KiB Flash saves. It verifies the new data before writing the header and retries inconsistent reads. EZ4 keeps its banked SRAM driver. Back up your save before updating.
- Fixed white pixels on the blue Carver during death and on corpses. Restored missing dark pixels in living monster animations without changing the existing colors of visible pixels.
- Run [full asset generation](docs/BUILDING.md#complete-mpq-generation) with Zig 0.13.0 and the Arm GNU toolchain. See the [release notes](docs/RELEASE-0.9.7.11.md) for verification and hardware limits.

#### 0.9.7.10

**Shrines and fountains**

- Restored shrine and fountain animations and interaction sounds. Hell floors 13–15 can now generate cauldrons outside theme rooms.
- Extended Telekinesis to all four fountain types, goat shrines and cauldrons. Murky Pool now accounts for spell duration.
- Saves retain their format. Existing floors keep their layout. All link players must use protocol D109.
- Use [full asset generation](docs/BUILDING.md#complete-mpq-generation) for this version. The multiplayer S02 E01 save error remains under investigation.

#### 0.9.7.9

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

#### 0.9.7.8

Five brightness presets and fixed UI colors, original fast maps, and the
Standard RAM byte-write save fix. Diagnostic screens and probes are removed.
See [changes and validation results](docs/RELEASE-0.9.7.8.md).

#### 0.9.7.7

The corner minimap moves diagonally on diagonal steps, and enemies below the
hero can be targeted as far away as enemies above.
See [changes and validation limits](docs/RELEASE-0.9.7.7.md).

#### 0.9.7.6

Diagonal walking no longer wobbles, and the LEVEL/DIFFICULTY label uses the
minimap's colour and shows only while the minimap is on.
See [changes and validation limits](docs/RELEASE-0.9.7.6.md).

#### 0.9.7.5

A 64×64 corner minimap (Options > Minimap: Right, default, or Center), a
coloured ending movie, an animated epilogue and the 75% wall stipple on
floors 1–4 restored.
See [changes and validation limits](docs/RELEASE-0.9.7.5.md).

#### 0.9.7.4

Wall faces in front of thick wall mass are no longer stippled.
See [fixes and validation limits](docs/RELEASE-0.9.7.4.md).

#### 0.9.7.3

CPU rogue shots without a target and CPU party step stutter fixed.
See [fixes and validation limits](docs/RELEASE-0.9.7.3.md).

#### 0.9.7.2

Complete MPQ generation from the public tree restored; hero corruption on
monster death fixed; lighter minimap and floor-list work.
See [fixes and validation limits](docs/RELEASE-0.9.7.2.md).

#### 0.9.7.1

Monster continuous spell damage and Balrog timing corrected; lightning-resistance
row restored; new-game quest seeds varied.
See [fixes and validation limits](docs/RELEASE-0.9.7.1.md).

#### 0.9.7

Renderer/VBlank optimization, menu sounds, co-op motion interpolation and co-op
music restored. See [changes and validation](docs/RELEASE-0.9.7.md).

#### 0.9.6

Thumb/O2 simulation optimization; existing offline CPU-party support retained.
See [changes and validation](docs/RELEASE-0.9.6.md).

### Building

Follow the [build instructions](docs/BUILDING.md) using your own DIABDAT.MPQ.
The reference environment is Linux, Python 3.12, GCC/G++, ffmpeg, Arm GNU tools and Zig 0.13.0.

```sh
python -m pip install -r requirements-assets.txt
python scripts/regenerate_complete.py --mpq /private/DIABDAT.MPQ --output /private/new-diablo-build --zig /path/to/zig
```

The output must be a new directory outside the source tree. Do not add generated
assets or ROMs to the public repository. An existing generated directory is not
an input to this pipeline.

### Validation scope

Before Audio R1, Standard and EZ4 reached the main menu in mGBA. Two builds of each
variant from the same prepared assets produced byte-identical results.
The initial 0.9.7.9 floor 13 test with 24 monsters, a nearby wall and enemy
projectiles averaged 37.86 fps with Fire Wall and 44.10 fps with Chain
Lightning. The [validation summary](docs/VALIDATION.md) covers earlier
integration checks.

The developer tested the pre-R1 build on GBA hardware. The builds used prepared
assets. We did not repeat the full asset generation process from a fresh MPQ.

The project owner confirmed 0.9.7.8 on an EZ-FLASH Omega DE with Flash 128K
on 2026-12-01.

Asset-free checks:

```sh
python scripts/check_public_tree.py
python scripts/verify_reference_sources.py
python scripts/test_core.py
```

### License

This project is non-commercial
and source-available; it is not presented as MIT-licensed or OSI-approved open
source. License scope and existing notices are in LICENSE.md, NOTICE.md and
docs/THIRD_PARTY.md. The source license grants no rights to game assets.
Public repository: https://github.com/bangooh/diablo-gba

---

## Korean / 한국어

### 소개

Bangoo의 비공식 팬 프로젝트입니다. Devilution과 DevilutionX를 참고한
C 기반 GBA 전용 엔진이며 Blizzard 또는 Nintendo의 공식 제품이 아닙니다.
DevilutionX와 team Mupung에 특별히 감사드립니다.

[![디아블로 GBA 플레이 영상 썸네일](https://img.youtube.com/vi/I-gR6Kp92YA/hqdefault.jpg)](https://youtu.be/I-gR6Kp92YA)

[YouTube에서 디아블로 GBA 플레이 영상 보기](https://youtu.be/I-gR6Kp92YA)

게임 코드, MPQ 변환 도구, 출처가 표시된 기존 3×5·5×5·7×7 폰트 입력을
포함합니다. 게임 이미지·음원·영상·MPQ·ROM·세이브는 포함하지 않습니다.
7×7 폰트는 8×8 셀에 저장됩니다. 폰트의 기존 출처 고지는 유지합니다.

### 버전별 변경 내용

#### 0.9.8.1

- 파티 변경 안내가 사라진 뒤 글자 일부가 남거나 체력 구슬이 비어 보이던 문제를 수정했습니다.
- 무선 어댑터에 일시적인 오류가 발생하면 클라이언트가 기존 플레이어 슬롯을 확인합니다. 게임 중 입력 대기 시간이 초과되거나 슬롯을 잃으면 A로 캐릭터를 저장하고 종료하거나 SELECT로 저장 없이 타이틀로 돌아갈 수 있습니다. 호스트가 진행 중이고 기존 자리가 비어 있으면 멀티플레이에서 SELECT를 다시 눌러 재합류를 시도하세요.
- 모든 기기에서 0.9.8.1을 사용하고 기존 저장 파일을 백업하세요. 저장 형식은 0.9.8.0과 같습니다.

[릴리즈 노트](docs/RELEASE-0.9.8.1.md)와 [빌드 안내](docs/BUILDING.md)를 확인하세요.

#### 0.9.8.0

**링크 케이블 및 GBA 무선 어댑터 멀티플레이**

- **A**로 혼자 방을 열면 다른 플레이어가 **START**로 진행 중에 참가할 수 있습니다. **SELECT**로 연결이 끊긴 자리에 재접속하거나 **R**로 CPU 동료 세 명과 시작할 수 있습니다.
- 각 화면에는 자신의 공격 대상만 강조됩니다. 무선 어댑터를 감지하면 **WIRELESS**가 표시됩니다. 케이블을 연결하지 않은 상태에서도 기본 표시는 **LINK CABLE**입니다.
- 기존 저장 파일을 백업하고 모든 기기에서 0.9.8.0을 사용하세요. Standard는 미방문 층을 제외한 활성 저장 데이터를 검증합니다. EZ4는 기존 뱅크 SRAM 방식을 유지합니다. Omega DE Rev. B 저장 문제는 조사 중입니다.

[릴리즈 노트](docs/RELEASE-0.9.8.0.md)와 [빌드 안내](docs/BUILDING.md)를 확인하세요.

#### 0.9.7.11

**Standard 저장 및 몬스터 그래픽**

- Standard에 128 KiB 플래시용 DRED06 저장 방식을 적용했습니다. 저장 헤더를 쓰기 전에 데이터를 검증하고, 읽은 값이 일치하지 않으면 다시 읽습니다. EZ4는 기존 SRAM 방식을 유지합니다. 업데이트 전에는 저장 파일을 백업하세요.
- 파란 폴른(카버)이 죽을 때와 시체에 나타나던 흰 점을 수정했습니다. 살아 있는 몬스터의 동작에서도 기존에 보이던 색을 유지하며 빠진 어두운 도트를 복원했습니다.
- Zig 0.13.0과 Arm GNU 도구로 [에셋을 전체 생성](docs/BUILDING.md#complete-mpq-generation)하세요. 검증 범위와 실기 관련 주의 사항은 [릴리즈 노트](docs/RELEASE-0.9.7.11.md)에 정리했습니다.

#### 0.9.7.10

**성소와 우물**

- 성소와 우물의 애니메이션과 작동음을 복원했습니다. 지옥 13~15층에서는 테마 방 밖에도 가마솥이 생성될 수 있습니다.
- 염력으로 우물 4종, 염소 성소, 가마솥을 사용할 수 있습니다. Murky Pool 효과에 주문 지속시간을 반영했습니다.
- 저장 형식과 이미 저장된 층의 배치는 유지됩니다. 링크 플레이 참가자는 모두 D109 버전을 사용해야 합니다.
- [에셋 전체 생성](docs/BUILDING.md#complete-mpq-generation)이 필요합니다. 멀티플레이 저장 오류 S02 E01은 조사 중입니다.

#### 0.9.7.9

**부상자 음성 · 2026-12-13**

마을의 부상자에게 처음 말을 걸면 도살자 퀘스트 소개 음성이 끝까지 재생됩니다.
이미 대화를 마친 저장 파일은 기존 진행 상태를 유지합니다. 저장 형식은 그대로입니다.

**오디오 개선판 R1 · 2026-12-13**

- 싱글 플레이 기본 음량(Sound 5)에서 검·단검을 떨어뜨리거나 검·방패를 주울 때
  해당 효과음이 단독으로 재생되면 DMA로 8kHz 음원을 재생합니다. 효과음이
  겹치거나 음량이 다를 때와 링크 플레이에서는 기존 6,144Hz 경로를 유지합니다.
- 활·마법·아이템 효과음을 MPQ 원본에서 다시 변환해 높은 음량에서의 잡음과
  왜곡을 줄이도록 조정했습니다. 배경음악과 저장 형식은 그대로입니다.
- mGBA에서 Standard 버전으로 전투 26개 조건을 비교한 결과, 평균 FPS가
  21건에서 상승했고 5건에서 같았습니다. [측정 결과](docs/VALIDATION.md#audio-r1)

기존 저장 형식을 유지합니다. 업데이트 전에 저장 파일을 백업하고 링크 플레이 시에는
모두 같은 빌드를 사용하세요. 퀘스트 배치 수정은 새로 생성하는 층에 적용됩니다.
이미 저장된 층의 배치는 그대로 유지됩니다.

**저장과 게임 진행**

1. **블랙 데스 피격 후 캐릭터가 사라지던 문제** — 최대 체력이 1 HP 아래로 내려가 자동저장본을 불러올 수 없던 문제를 고쳤습니다. 최신 캐릭터나 현재 층 데이터가 잘못됐을 때 이전 정상 저장본이 남아 있으면 **BACKUP HERO**로 불러올 수 있습니다.
2. **게스트 저장 실패** — 게스트가 저장 후 나가기에 실패해도 해당 기기의 전투 상태가 초기화되지 않습니다. **A**로 다시 저장하거나 **B**로 메뉴에 돌아갈 수 있습니다.
3. **협동 플레이 중 계단 진입** — 전리품 안내 때문에 같은 **A** 입력을 한 기기에서만 층 이동 요청으로 처리하던 문제를 고쳤습니다. 이제 양쪽 기기 모두 버튼을 누른 플레이어의 **Down to Level** 표시를 기준으로 판단합니다.
4. **5층 마법의 돌 누락** — Valor와 Magic Rock이 함께 활성화되면 돌 받침대 자리를 미리 확보합니다. 두 퀘스트가 겹친 421개 맵에서 돌이 빠진 경우가 **89건에서 0건**으로 줄었습니다.

**전투와 던전 이동**

5. **6층 뼈의 책 접근 불가** — 입구에서 책을 읽을 수 있는 칸까지 걸어갈 수 있는지 확인한 뒤 책을 배치합니다. 1,200개 맵에서 접근할 수 없던 경우가 **4건에서 0건**으로 줄었습니다.
6. **타운 포털 자동저장** — 마을과 던전 양쪽 모두 실제 도착한 위치를 저장합니다. 던전 도착 지점이 막혀 있으면 인접 칸을 먼저 확인합니다.
7. **공격 중 B 입력** — 근접 공격이 적중하거나 화살이 발사되는 순간에 **B**를 눌러도 진행 중인 공격이 사라지지 않습니다.
8. **협동 경험치 분배** — 석화나 염동력을 써도 다른 플레이어의 타격 기록을 유지합니다. 같은 레벨의 두 명이 참여한 시험에서 처치자가 독식하던 경험치 100을 **각각 50씩** 받았습니다.
9. **석화된 적에 대한 활 명중** — 석화된 적까지 도달한 화살은 빗나가지 않습니다. 같은 조건으로 100발을 쐈을 때 명중 횟수가 **44회에서 100회**로 늘었습니다. 벽은 여전히 화살을 막습니다.
10. **산성 웅덩이** — 벽이나 닫힌 문 앞의 마지막 빈칸에 웅덩이가 생깁니다. 문을 닫으면 해당 칸의 웅덩이만 사라집니다. 투사체 슬롯이 가득 찼을 때는 가장 먼저 사라질 웅덩이 자리에 플레이어의 화살을 할당할 수 있습니다.
11. **파티원 이탈 후 골렘·파이어 월 판정** — 이탈한 플레이어의 주문을 제거한 직후 남은 주문을 다시 확인합니다. 다른 플레이어의 골렘과 파이어 월 판정이 일시적으로 빠지던 문제를 고쳤습니다.

**화면 표시와 전리품**

12. **마법책 비용** — 블러드 스타와 본 스피릿의 실제 마나·체력 소모량을 표시합니다. 마나 실드가 켜졌을 때 필요한 추가 마나도 반영합니다.
13. **캐릭터 화면 방어도** — 표시값과 전투 계산 모두 방어도의 최솟값을 0으로 통일했습니다. 더 올릴 능력치가 없으면 분배 버튼도 숨깁니다.
14. **음악 음소거** — 음량 1단계와 음소거 사이를 전환하면 양방향 모두 표시가 바로 바뀝니다.
15. **사망 메뉴** — 사망 후 **R**을 눌렀을 때 이전 저장 메시지가 다시 표시되던 문제를 고쳤습니다.
16. **싱글플레이 전리품** — 새로 떨어지는 마법책과 두루마리에서 협동 전용 주문인 힐 아더와 레저렉션을 제외했습니다. 2층 시험에서 마법책·두루마리 8,163개 중 두 주문이 나온 경우가 **1,489건에서 0건**으로 줄었습니다. 기존 소지품과 협동 전리품은 그대로 유지합니다.

[시험 조건과 수정 전후 결과](docs/VALIDATION.md#sixteen-fixes-in-0979)를 확인할 수 있습니다.
저장 복구에는 정상 저장본이 하나 이상 필요합니다. EZ-Flash Omega에서 전원을 껐다 켠 뒤
저장이 사라진다는 제보와 블랙 데스 피격 후 발생한 저장 오류의 원인이 같은지는 확인하지 못했습니다.

**0.9.7.9의 다른 변경 사항**

체력과 마나 수정구의 회색 자국을 제거하고, 대거와 물약이 함께 떨어질 때
두 효과음이 순서대로 나도록 변경했습니다.

계단 근처에서 `DOWN TO LEVEL` 안내가 보일 때만 **A**를 눌러 아래층으로
내려갈 수 있습니다. 문을 열고 닫을 때의 지연을 줄이고 마법과 투사체가
많은 밀집 전투의 성능을 개선했습니다. 상자·석관·일반 통이 비어 있어도
열거나 부술 때 각각의 효과음이 납니다.

캐릭터 화면에서 능력치를 선택할 때 UI 색상이 바뀌지 않도록 했습니다.
긴 설명이나 보상 메뉴가 체력·마나 수정구를 가리던 문제도 고쳤습니다.

검증한 Standard와 EZ4 빌드에서는 캐릭터의 15색 팔레트를 유지하면서 세 직업과
마을 NPC 8명의 누락된 검정 픽셀을 복원했습니다.
[캐릭터 그래픽 복원](docs/performance/opaque-zero-audit-0979.md)은 Zig 빌드 과정에서
자동으로 진행합니다. 자세한 내용은 [변경 기록](docs/RELEASE-0.9.7.9.md)과
[빌드 기록](docs/BUILD-0.9.7.9.json)을 참고하세요.

#### 0.9.7.8

밝기 5단계·고정 UI 색상·기존 고속 지도와 Standard 저장 수정이 포함됩니다. 진단 화면과 진단용 검사는 제거했습니다. 사용자가 EZ-FLASH Omega DE의 Flash 128K 설정에서 실기 검증을 완료했다고 확인했습니다(2026-12-01).

##### A 방식 저장 코드와 채택 이유

A 방식은 저장 오류를 조사할 때 사용한 `RAM Test A`의 이름입니다. EZ-FLASH의 하드웨어 Mode A 스위치나 새로운 세이브 파일 형식을 뜻하지 않습니다.

기존에는 플래시에 1바이트를 기록하는 코드가 ROM에서 실행됐습니다. A 방식은 짧은 쓰기 루틴을 GBA 내부 RAM으로 복사하고, 각 바이트의 쓰기 명령과 완료 확인을 RAM에서 실행합니다. 이 구간에서는 인터럽트를 잠시 차단한 뒤 이전 상태로 복원합니다. 실제 저장 데이터는 계속 카트리지의 Flash 128KB에 기록합니다.

EZ-FLASH Omega DE에서 보고된 저장 실패를 개선하기 위해, 쓰기 도중의 ROM 명령어 읽기와 인터럽트 개입을 줄이는 방법으로 채택했습니다. RAM Test A의 실기 테스트 결과를 바탕으로 Standard 빌드에 포함했습니다. 사용자는 2026-12-01에 실기 검증 완료를 확인했습니다. 이 설계 설명이 과거 모든 오류의 원인을 하나로 확정한다는 뜻은 아닙니다.

세이브 구조, 체크섬 검사, 두 저장 뱅크를 번갈아 사용하는 방식은 유지합니다. 배포본에서는 진단 화면만이 아니라 진단 전용 추가 검사도 제거했습니다. EZ4 빌드는 기존 카트리지 전용 저장 코드를 사용합니다.

#### 0.9.7.7

대각선으로 걸을 때 오른쪽 위 미니맵이 가로·세로로 번갈아 계단처럼 움직이던 문제를
고쳤습니다. 화면 아래쪽(6시 방향) 적을 위쪽 적과 같은 거리에서 타겟팅할 수
있습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.7.md)을 참고하세요.

#### 0.9.7.6

대각선으로 걸을 때 화면이 위아래로 떨리던 문제를 고쳤습니다. 왼쪽 위
LEVEL/DIFFICULTY 표시를 미니맵 선과 같은 색으로 바꾸고, 미니맵을 켰을 때만
보이게 했습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.6.md)을 참고하세요.

#### 0.9.7.5

오른쪽 위에 64×64 코너 미니맵을 추가했습니다. 옵션 > Minimap에서 Right(새 기본값)와
Center(기존 전체 화면 지도)를 고를 수 있습니다. 엔딩 영상을 장면마다 원본 색으로
칠하고, 엔딩 뒤 정지 화면을 5장 반복 애니메이션(240색)으로 바꿨습니다. 1~4층의
가림 벽을 0.9.7과 같은 75% 무늬로 되돌렸습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.5.md)을 참고하세요.

#### 0.9.7.4

두꺼운 벽 덩어리 너머에 다른 통로가 있다는 이유만으로, 플레이어가 뒤로 갈 수
없는 앞쪽 벽면까지 반투명하게 그려지던 문제를 모든 층에서 고쳤습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.4.md)을 참고하세요.

#### 0.9.7.3

CPU 파티의 로그가 대상 없이 엉뚱한 방향으로 화살을 쏘던 문제와, CPU 파티원이
걸을 때마다 잠깐씩 멈춰 서는 모습이 보이던 문제를 고쳤습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.3.md)을 참고하세요.

#### 0.9.7.2

공개 저장소만으로 MPQ 전체 생성이 가능하도록 누락된 도구와 호스트 빌드
문제를 고쳤습니다. 새로 생성한 빌드에서 몬스터가 죽을 때마다 캐릭터
그림이 깨지던 문제를 고치고, 미니맵과 바닥 목록의 프레임당 작업량을
줄였습니다. 측정 결과와 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.2.md)을
참고하세요.

#### 0.9.7.1

몬스터 번개·화염·산성 지속 피해를 원작의 1/64 HP 단위로 바로잡고, 발록 계열
특수 공격 타이밍을 복원했습니다. 캐릭터 화면에서 빠져 있던 번개 저항 줄을
되살리고, 새 게임의 퀘스트 시드가 더 다양하게 나오도록 했습니다.
수정 내용과 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.1.md)을 참고하세요.

#### 0.9.7

렌더링·VBlank 최적화, 메뉴 효과음, 협동 이동 보간과 BGM 복원을 포함합니다.
사용자 실기·링크 플레이 검증을 완료했습니다.
측정 결과와 검증 범위는 [변경 기록](docs/RELEASE-0.9.7.md)을 참고하세요.

#### 0.9.6

시뮬레이션 코드의 Thumb/O2 최적화를 적용했습니다. 혼자 클라이언트로
인식돼도 R로 CPU 파티를 시작하는 기존 수정은 유지합니다.
측정 결과와 검증 범위는 [변경 기록](docs/RELEASE-0.9.6.md)을 참고하세요.

### 빌드

[빌드 안내](docs/BUILDING.md)에 따라 본인이 보유한 DIABDAT.MPQ를 사용합니다.
Linux, Python 3.12, GCC/G++, ffmpeg, Arm GNU 도구, Zig 0.13.0이 기준 환경입니다.

```sh
python -m pip install -r requirements-assets.txt
python scripts/regenerate_complete.py --mpq /private/DIABDAT.MPQ --output /private/new-diablo-build --zig /path/to/zig
```

출력 경로는 소스 폴더 밖의 새 폴더여야 합니다. 생성된 자산과 ROM은
공개 저장소에 추가하지 마세요. 기존 generated 폴더는 이 경로의 입력이 아닙니다.

### 검증 범위

오디오 개선 전 빌드는 mGBA에서 Standard와 EZ4의 메인 메뉴와 버전 표시를 확인했습니다.
같은 에셋으로 각 버전을 두 번씩 빌드한 결과가 버전별로 바이트 단위까지 일치했습니다.
0.9.7.9 최초 빌드에서 13층 벽 근처에 몬스터 24마리를 배치하고 적이 투사체를 발사하는
조건에서 측정한 평균은 파이어 월 37.86fps, 체인 라이트닝 44.10fps였습니다.

개발자가 GBA 실기에서 오디오 개선 전 0.9.7.9의 동작을 직접 확인했습니다.
이번 빌드에는 준비된 에셋을 사용했으며, MPQ에서 전체 에셋을 다시 생성하는 과정은 생략했습니다.

이전 버전의 통합 검증 결과는 [검증 기록](docs/VALIDATION.md)을 참고하세요.
0.9.7.8은 2026-12-01에 프로젝트 개발자가 EZ-FLASH Omega DE의 Flash 128K
설정으로 실기 동작을 확인했습니다.

자산 없는 검사는 다음과 같습니다.

```sh
python scripts/check_public_tree.py
python scripts/verify_reference_sources.py
python scripts/test_core.py
```

### 라이선스

프로젝트는 비상업적 source-available 형태이며 MIT 또는 OSI 오픈소스로
표시하지 않습니다. 적용 범위와 기존 고지는 LICENSE.md, NOTICE.md,
docs/THIRD_PARTY.md에 있습니다. 소스 라이선스는 게임 자산의 권리를
부여하지 않습니다. 공개 저장소: https://github.com/bangooh/diablo-gba
