"""Exercise menu cache keys, R and spell costs on the host without MPQ art."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "game-source/src"


def section(text, start, stop):
    begin = text.index(start)
    return text[begin:text.index(stop, begin)]


def run():
    spells = (SRC / "spells.c").read_text()
    quick = (SRC / "quick_canvas.inc").read_text()
    info = (SRC / "infopanel.inc").read_text()
    menu = (SRC / "menu.inc").read_text()
    panels = (SRC / "ui_panels.inc").read_text()
    # Keep the actual expressions and input dispatch, omitting hardware writes.
    death_key = section(panels, "unsigned key=0xd0000000u", "if(death_red_ready")
    live_key = section(panels, "uint32_t key=menu_mode|", "if(inventory_art_active")
    shortcut = section(menu, "if(menu_mode==1&&(pressed&KEY_R)", "if(menu_mode==6){")
    music = section(menu, "if(menu_choice==0 && (pressed&", "if(menu_choice==1 && (pressed&")
    chunks = [
        f"static unsigned death_key(void){{{death_key}return key;}}",
        f"static unsigned live_key(void){{{live_key}return key;}}",
        f"static void shortcut(unsigned pressed){{{shortcut}}}",
        f"static void music(unsigned pressed){{{music}}}",
        section(menu, "static UI_FN void menu_input_sound(", "static UI_FN __attribute__"),
        section(spells, "const SpellDef spell_defs[", "uint8_t spell_pending["),
        section(spells, "static unsigned owner_id(", "static unsigned random_n("),
        section(spells, "int game_spell_supported(", "int game_spell_available("),
        section(spells, "unsigned game_spell_cost(", "unsigned game_spell_requirement("),
        section(spells, "static unsigned spell_life_cost(", "static int apply("),
        section(spells, "static int resource_valid(", "static int source_valid("),
        section(spells, "static __attribute__((section(\".text.ui\"),noinline)) int request_failure(", "static int request_source("),
        section(spells, "static int release_effect(", "int game_spell_control("),
        section(info, "static UI_FN unsigned info_uint(", "static UI_FN void info_value("),
        section(quick, "static UI_FN char *quick_number(", "static UI_FN __attribute__((target("),
    ]
    with tempfile.TemporaryDirectory() as tmp:
        temp = Path(tmp)
        (temp / "src").mkdir()
        generated = temp / "generated"
        generated.mkdir()
        (generated / "item_kinds.h").write_text("enum { ITEM_BOOK_FIRE=1, ITEM_BOOK_HEAL=2, ITEM_COUNT=256 };\n")
        (generated / "monster71_meta.h").write_text(
            "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW };\n"
            "static const unsigned char monster71_ai[242]={0};\n")
        (temp / "ui_production.inc").write_text("\n".join(chunks).replace("__attribute__((minsize))", ""))
        exe = temp / "ui"
        subprocess.run([
            os.environ.get("CC", "cc"), "-std=c11", "-O2", "-DGRAPHICS_ASSETS",
            "-fsanitize=undefined", "-fno-sanitize-recover=all", "-I", str(temp),
            "-I", str(SRC), "-I", str(temp / "src"), str(ROOT / "tests/test_ui_consistency.c"),
            "-o", str(exe),
        ], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    run()
