"""Run Black Death HP, loot, armor and spendable-point checks without game assets."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = root / "game-source/src"
items = (source / "items.c").read_text()


def section(start, end):
    first = items.index(start)
    return items[first:items.index(end, first)]


with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    src = work / "src"
    shutil.copytree(source, src)
    generated = work / "generated"
    generated.mkdir()
    (generated / "item_kinds.h").write_text(
        "enum { ITEM_BOOK_FIRE, ITEM_BOOK_HEAL, ITEM_STAFF, ITEM_COUNT };\n"
    )
    (generated / "monster71_meta.h").write_text(
        "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW, MONSTER_AI_GARG };\n"
        "static const unsigned char monster71_ai[242]={0};\n"
    )
    (src / "loot_and_armor.inc").write_text(
        section("uint32_t item_seed(", "unsigned item_gold(")
        + section("Item item_create_level(", "Item item_create(")
        + section("unsigned game_armor_for(", "/* N,U,S,D,B,M,H,T,A:")
    )
    effects = (source / "item_effects.inc").read_text()
    first = effects.index("static void receive_physical(")
    (src / "physical_hit.inc").write_text(effects[first:effects.index("int game_infravision(", first)])
    exe = work / "item-check"
    subprocess.run([
        os.environ.get("CC", "cc"), "-std=c11", "-O2", "-DGRAPHICS_ASSETS",
        "-Wno-attributes", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
        "-I", str(src), str(root / "tests/test_item_consistency.c"),
        str(src / "spells.c"), str(src / "progress.c"), "-o", str(exe),
    ], check=True)
    subprocess.run([str(exe)], check=True)
