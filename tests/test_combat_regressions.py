"""Exercise controller, spell, AI, XP and projectile code without art or a ROM."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = root / "game-source/src"


def production_section(filename, start, end):
    code = (source / filename).read_text()
    pos = code.index(start)
    return code[pos:code.index(end, pos)]


with tempfile.TemporaryDirectory() as directory:
    tmp = Path(directory)
    src = tmp / "src"
    shutil.copytree(source, src)
    generated = tmp / "generated"
    generated.mkdir()
    (generated / "item_kinds.h").write_text("enum { ITEM_GOLD, ITEM_BOOK_FIRE, ITEM_BOOK_HEAL, ITEM_COUNT=256 };")
    (generated / "monster71_meta.h").write_text("""
enum { MONSTER_AI_ZOMBIE, MONSTER_AI_ACID, MONSTER_AI_ACIDUNIQ, MONSTER_AI_BAT,
       MONSTER_AI_COUNSLR, MONSTER_AI_FALLEN, MONSTER_AI_FAT, MONSTER_AI_GARG,
       MONSTER_AI_GOATBOW, MONSTER_AI_GOATMC, MONSTER_AI_MAGMA, MONSTER_AI_MEGA,
       MONSTER_AI_RHINO, MONSTER_AI_SCAV, MONSTER_AI_SKELBOW, MONSTER_AI_SNAKE,
       MONSTER_AI_SNEAK, MONSTER_AI_STORM, MONSTER_AI_SUCC };
static const uint8_t monster71_ai[242]={0},monster71_native[242]={0},monster71_path[242]={0},
    monster71_special_frames[242]={0},monster71_special_impact[242]={0};
""")
    (generated / "combat_assets.h").write_text("")
    (generated / "monster_death.h").write_text("""
static const uint8_t monster_death_frames[242]={1},monster_death_ticks[242]={1},monster_death_base[242]={0};
""")
    (tmp / "combat_fixture.h").write_text(
        production_section("game.c", "int game_walkable(", "\n}\n") + "\n}\n" +
        production_section("objects.c", "static int door_hero_at(", "/* State0 closed") +
        production_section("item_effects.inc", "static const uint8_t attack_frames", "/* Jarulf")
    )
    exe = tmp / "combat"
    subprocess.run([
        os.environ.get("CC", "cc"), "-std=gnu11", "-O2", "-DGRAPHICS_ASSETS",
        "-Wno-attributes", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
        "-fsanitize=undefined", "-fno-sanitize-recover=all", "-I", str(tmp), "-I", str(src),
        str(root / "tests/test_combat_regressions.c"),
        *(str(src / name) for name in ("controller.c", "spells.c", "monster_ai.c", "progress.c")),
        "-o", str(exe)
    ], check=True)
    subprocess.run([str(exe)], check=True)
