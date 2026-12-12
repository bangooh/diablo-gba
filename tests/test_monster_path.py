"""Regression against 8810db6 directions, expansion counts and frontier peaks."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "game-source/src"
# Golden data for run_case() with the unmodified search from 8810db6.
# Failed searches may terminate sooner when the target is sealed.
DIRECTIONS = "5fc290e353a4b53bcb41f8af93b0dbb1ce9e23f8f198d5ff1ce5678336f845ea"
SUCCESS_PROFILES = "22065ddcbbdc9ff6d3f2a0fdb3b86d7b82c9c94ca3c45ee8b4cb00b9de13d2a9"


def build_and_run():
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        source = directory / "src"
        shutil.copytree(SOURCE, source)
        generated = directory / "generated"
        generated.mkdir()
        (generated / "item_kinds.h").write_text("enum { ITEM_COUNT=256 };\n")
        (generated / "monster71_meta.h").write_text(
            "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW };\n"
            "static const unsigned char monster71_ai[242]={0};\n"
        )
        ai = (source / "monster_ai.c").read_text()
        directions = ai[ai.index("static const int8_t vx["):ai.index("static unsigned random_n(")]
        directions += ai[ai.index("static int facing("):ai.index('#include "monster_gargoyle.inc"')]
        directions += ai[ai.index("static int monster_hazard_free("):ai.index("static int monster_same_room(")]
        (source / "path_directions.inc").write_text(directions)
        path = (source / "monster_path.inc").read_text()
        # Skip door interactions and the think loop, keeping the production search.
        search = path[:path.index("static AI_ROM void monster_check_doors(")]
        search += path[path.index("static unsigned monster_path_state("):path.index("static AI_ROM int monster_path_think(")]
        (source / "path_search.inc").write_text(search)
        exe = directory / "path-test"
        subprocess.run([
            os.environ.get("CC", "cc"), "-std=c11", "-O2", "-DGRAPHICS_ASSETS",
            "-fsanitize=undefined", "-fno-sanitize-recover=all", "-I", str(source),
            str(ROOT / "tests/test_monster_path.c"), "-o", str(exe),
        ], check=True)
        return subprocess.check_output([str(exe)])


if __name__ == "__main__":
    rows = build_and_run().splitlines(keepends=True)
    directions = bytes(int(row.split()[0]) + 1 for row in rows)
    assert hashlib.sha256(directions).hexdigest() == DIRECTIONS, "First move changed"
    routed = [row for row in rows if not row.startswith(b"-1 ")]
    assert hashlib.sha256(b"".join(routed)).hexdigest() == SUCCESS_PROFILES, "Search profile changed"
    print(f"Monster path: {len(rows):,} directions, {len(routed):,} route profiles match 8810db6")
