# Diablo GBA 0.9.7.9 source distribution — English / Korean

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

#### 0.9.7.9

This revision keeps existing saves. If the newest character or current floor
is invalid, **BACKUP HERO** can open the previous valid copy. Check your
progress before saving again. All link players should use the same build.

The update also fixes missing Magic Rock and unreachable Book of Bone
placements on newly generated floors, Town Portal arrival saves, co-op
retries and combat timing. Both globes lose a stray gray streak. When a
dagger and a potion drop together, their sounds now play in order.

At dungeon stairs, **A** takes you down only when `DOWN TO LEVEL` appears.
Doors open and close with less delay, and crowded fights with spells and
projectiles run more smoothly. Chests, sarcophagi and ordinary barrels now
play their own sounds even when empty.

The character screen keeps its UI colors stable during stat selection.
Long descriptions and reward menus no longer cover the health and mana globes.

The tested Standard and EZ4 builds restore missing black pixels on all three heroes
and eight town NPCs while keeping the 15-color hero palettes.
The [sprite repair](docs/performance/opaque-zero-audit-0979.md) runs
separately from MPQ generation. See the [release notes](docs/RELEASE-0.9.7.9.md)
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
The reference environment is Linux, Python 3.12, GCC/G++, ffmpeg and Zig 0.13.0.

```sh
python -m pip install -r requirements-assets.txt
python scripts/regenerate_complete.py --mpq /private/DIABDAT.MPQ --output /private/new-diablo-build --zig /path/to/zig
```

The output must be a new directory outside the source tree. Do not add generated
assets or ROMs to the public repository. An existing generated directory is not
an input to this pipeline.

### Validation scope

Standard and EZ4 reached the main menu in mGBA. Two builds of each
variant from the same prepared assets produced byte-identical results.
The initial 0.9.7.9 floor 13 test with 24 monsters, a nearby wall and enemy
projectiles averaged 37.86 fps with Fire Wall and 44.10 fps with Chain
Lightning. The [validation summary](docs/VALIDATION.md) covers earlier
integration checks. Full generation from a fresh MPQ and physical GBA,
flash cartridge and link-cable tests remain unverified for 0.9.7.9.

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

#### 0.9.7.9

기존 저장 형식을 유지합니다. 최신 캐릭터나 현재 층 데이터가 잘못됐을 때
이전 정상 저장본이 남아 있으면 **BACKUP HERO**로 불러올 수 있습니다.
진행 상황을 확인한 뒤 다시 저장하세요. 링크 플레이는 모두 같은 빌드를 사용하세요.

새로 생성하는 5층에서 마법의 돌이 누락되거나 6층에서 뼈의 책에 접근할 수 없던
문제를 수정했습니다. 타운 포털 자동저장 좌표, 협동 저장 재시도와 전투 판정을
바로잡았습니다. 체력과 마나 수정구의 회색 자국을 제거하고, 대거와 물약이
함께 떨어질 때 두 효과음이 순서대로 나도록 변경했습니다.

계단 근처에서 `DOWN TO LEVEL` 안내가 보일 때만 **A**를 눌러 아래층으로
내려갈 수 있습니다. 문을 열고 닫을 때의 지연을 줄이고 마법과 투사체가
많은 밀집 전투의 성능을 개선했습니다. 상자·석관·일반 통이 비어 있어도
열거나 부술 때 각각의 효과음이 납니다.

캐릭터 화면에서 능력치를 선택할 때 UI 색상이 바뀌지 않도록 했습니다.
긴 설명이나 보상 메뉴가 체력·마나 수정구를 가리던 문제도 고쳤습니다.

검증한 Standard와 EZ4 빌드에서는 캐릭터의 15색 팔레트를 유지하면서 세 직업과
마을 NPC 8명의 누락된 검정 픽셀을 복원했습니다.
[캐릭터 그래픽 복원](docs/performance/opaque-zero-audit-0979.md)은 MPQ 변환과
별도로 진행합니다. 자세한 내용은 [변경 기록](docs/RELEASE-0.9.7.9.md)과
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
Linux, Python 3.12, GCC/G++, ffmpeg, Zig 0.13.0이 기준 환경입니다.

```sh
python -m pip install -r requirements-assets.txt
python scripts/regenerate_complete.py --mpq /private/DIABDAT.MPQ --output /private/new-diablo-build --zig /path/to/zig
```

출력 경로는 소스 폴더 밖의 새 폴더여야 합니다. 생성된 자산과 ROM은
공개 저장소에 추가하지 마세요. 기존 generated 폴더는 이 경로의 입력이 아닙니다.

### 검증 범위

mGBA에서 Standard와 EZ4의 메인 메뉴와 버전 표시를 확인했습니다.
같은 에셋으로 각 버전을 두 번씩 빌드한 결과가 버전별로 바이트 단위까지 일치했습니다.
0.9.7.9 최초 빌드에서 13층 벽 근처에 몬스터 24마리를 배치하고 적이 투사체를 발사하는
조건에서 측정한 평균은 파이어 월 37.86fps, 체인 라이트닝 44.10fps였습니다.
0.9.7.9에서 MPQ만으로 처음부터 전체 빌드하는 과정과
GBA 실기·플래시 카트리지·링크 케이블 동작은 아직 검증하지 않았습니다.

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
