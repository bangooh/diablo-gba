"""Check quest placement without assets. Add --seeds 1200 to use generated maps."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "game-source/src"


def section(file, first, end):
    text = (SRC / file).read_text()
    start = text.index(first)
    return text[start:text.index(end, start)]


def fixture(directory):
    src = directory / "src"
    shutil.copytree(SRC, src)
    generated = directory / "generated"
    generated.mkdir()
    (generated / "item_kinds.h").write_text("enum { ITEM_COUNT=256 };\n")
    (generated / "monster71_meta.h").write_text(
        "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW };\n"
        "static const unsigned char monster71_ai[242]={0};\n")
    # Keep the real collision mask, placement scan and door capacity checks.
    (src / "placement.inc").write_text("\n".join([
        section("theme_rooms.inc", "typedef struct {uint8_t room,", "static unsigned theme_random"),
        section("theme_rooms.inc", "static int theme_floor(", "static int theme_obj3("),
        section("dungeon.c", "const uint8_t *game_quest_generation_reach(", "static int clear_prop("),
        section("world_doors.inc", "static unsigned world_door_region(", "unsigned game_world_doors_prepared("),
        section("quests.c", "QUEST_FN int game_quest_valor_room(", "static QUEST_FN int quest_place("),
        section("late_quests.inc", "static QUEST_FN void late_spawn(", "QUEST_FN void game_late_population("),
    ]))
    return ["-I", str(src), "-DQUEST_FIXTURE", "-fsanitize=undefined", "-fno-sanitize-recover=all"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds", type=int, default=0, help="also run full generator for seeds 1..N")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        exe = directory / "quest-generation"
        cc = [os.environ.get("CC", "cc"), "-std=gnu11", "-Os", "-DGRAPHICS_ASSETS",
              str(ROOT / "tests/test_quest_generation.c"), "-o", str(exe)]
        subprocess.run(cc + fixture(directory), check=True)
        subprocess.run([str(exe)], check=True)
        if args.seeds:
            if args.seeds < 1 or not (SRC.parent / "generated/world_art.h").is_file():
                parser.error("--seeds requires a positive count and a generated game-source tree")
            units = ("dungeon", "dungeon_visual", "world", "game", "items", "quests", "monster_ai",
                     "objects", "progress", "spells", "coop", "controller", "worldgen/runtime",
                     "worldgen/l2", "worldgen/l3", "worldgen/l4")
            # Strip ARM placement attributes so the host linker can discard unused UI/audio.
            subprocess.run(cc + ["-I", str(SRC), "-D__attribute__(x)=", "-fno-strict-aliasing",
                                 "-fwrapv", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"]
                           + [str(SRC / (unit + ".c")) for unit in units], check=True)
            subprocess.run([str(exe), str(args.seeds)], check=True)


if __name__ == "__main__":
    main()
