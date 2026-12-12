# 디아블로 GBA 검정 픽셀 누락 검사

R3 기준으로 원본 MPQ와 생성된 그림의 투명 영역을 대조했다. 원본에서 명시적으로 그리는 색상 0과 그리지 않는 구간이 변환 과정에서 합쳐졌다.

| 대상 | 결과 |
|---|---|
| 로그·소서러 | 40,840프레임 중 40,833프레임, 누적 2,627,945픽셀 누락 |
| 마을 NPC | 9명 중 8명에서 실제 생성 데이터의 누락 확인. 상처 입은 주민은 이 검사에서 누락 없음 |
| 석관·상자1·통 | 20프레임 모두 원본과 대응해 누락 확인 |
| 몬스터 | 대응시킨 84클립, 7,584프레임 중 7,581프레임에서 누락 확인. 81클립은 모든 프레임 대응 |
| Flare·Firerun·골렘 | 최종 크기로 축소된 마법 이미지에도 누락 확인 |
| Inferno | 원본 검정 3픽셀은 축소 후 선택되지 않음. 검사한 최종 이미지에 누락 없음 |
| 타운·L1·L3·L4 타일 | 원본에 불투명한 색상 0이 존재하며 투명도 손실 가능. 최종 합성 결과와 가림 정보 추가 검증 필요 |
| L2 타일 | 검사한 사각형·RLE 타일에서 불투명한 색상 0 없음. 다른 형태까지 안전하다고 단정할 수 없음 |

몬스터 대응은 현재 생성된 프레임의 전체 투명 마스크가 원본을 같은 위치와 비율로 축소한 마스크와 일치하는 경우만 집계했다. 아직 대응하지 못한 몬스터·효과 합성·UI·삼각형 타일은 포함하지 않았다. 전체 에셋 무결성 보증은 아니다.

## 수정 범위와 제한

세 직업의 총 61,368프레임을 검사해 누락이 있는 61,361프레임에서 4,268,437개의 검정 픽셀을 복원했다. 15색 팔레트를 유지하고 각 직업에서 검정과 가장 가까운 기존 불투명 색을 사용했다. NPC 8명도 누락된 검정 6,237픽셀을 복원했다. 검은 바닥 그림자도 원본의 불투명 픽셀에 포함된다.

공유 프레임 60,432개의 무손실 디코딩을 검증했다. 로그·소서러의 40,840프레임도 별도 원본 해석기로 투명도 일치와 기존 불투명 색 유지 여부를 확인했다.

몬스터·마법·사물·배경의 수정은 아직 반영하지 않았다. 이 보고서의 실제 확인 결과와 잠재적 영향 범위를 구분해 읽어야 한다. 실기와 링크 플레이는 검사하지 않았다.

## 최종 롬 검증

32MB Standard 롬, SHA-256: `a1e2bf2ca145f689e1c40383ab2705ec908bb2b822616287a0666c9c01697308`

헤더와 ARM ELF 검사 통과. mGBA에서 타이틀 부팅 확인. EWRAM 정적 사용량 262,080바이트와 IWRAM 코드 24,544바이트는 R3와 동일하다. NPC 재검사는 모든 프레임의 불투명 영역 일치 및 재적용 시 추가 변경 0을 확인했다. 핵심 테스트 모음 통과.

동일 시드 0x0978, 각 장면 1,800 에뮬레이터 프레임에서 화면 갱신 횟수로 계산한 FPS다. 실기 측정은 아니다.

| 장면 ID | R3 FPS | 수정판 FPS | 변화 | 최대 갱신 간격 |
|---|---:|---:|---:|---:|
| 1 | 59.73 | 59.73 | +0.00% | 1 → 1 |
| 2 | 52.16 | 52.03 | -0.25% | 3 → 3 |
| 7 | 41.74 | 41.98 | +0.56% | 3 → 3 |
| 10 | 38.29 | 38.26 | -0.09% | 3 → 3 |
| 14 | 50.74 | 50.50 | -0.46% | 2 → 2 |
| 15 | 37.79 | 37.86 | +0.18% | 3 → 3 |
| 16 | 44.73 | 44.17 | -1.26% | 3 → 3 |

모든 장면에서 스택 가드 변화 0. 몬스터·마법·사물·배경의 투명도 수정은 이 롬에 포함하지 않았다.

오브젝트 재사용 없는 전체 재컴파일에서도 같은 SHA-256 롬이 생성됨을 확인했다.

## Rebuild the three classes and town NPCs

The repair is a separate step for the Standard R3 build at `9573044`.
It requires the matching private R3 source tree with `src/`, `generated/`
and `link.ld`, plus the original game archive. Set `R3` to this tree,
`MPQ` to the archive, `WORK` to a new directory outside the checkout
and `ZIG` to the Zig 0.13.0 executable. The reference run used a native C
compiler and the versions in `requirements-assets.txt` on x86-64 Linux.

Run from the repository root. The first hash checks the input build.
The second checks the complete repaired ROM.

```sh
python3 game-source/build.py --zig "$ZIG" --source-root "$R3" --output "$WORK/base" \
    --expected-sha256 4311c4305517a1f952d879cd795bde6c8e40330fed7bf55ff342ce12d5ff7b7a
python3 game-source/tools/restore_actor_coverage.py --root "$R3" --mpq "$MPQ" \
    --baseline-build "$WORK/base" --output "$WORK/repaired"
python3 game-source/build.py --zig "$ZIG" --source-root "$WORK/repaired" \
    --output "$WORK/build" \
    --expected-sha256 a1e2bf2ca145f689e1c40383ab2705ec908bb2b822616287a0666c9c01697308
```

The tool keeps the palette and existing painted colors. It repacks the
main and lightning frame pools in a fixed sequence, checking every pooled
frame with the production decoder after each pass. It also checks NPC
coverage against CEL data and verifies the decompressed bytes of the
15 independent LZ10 streams that were repacked to save 15,473 bytes.
The [Warrior-only trial](warrior-coverage-0979.md) has a different ROM hash.
