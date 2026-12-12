"""Exercise co-op travel, guest save retry and spell cleanup without a ROM."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = root / 'game-source/src'


def section(name, start, end=None):
    text = (source / name).read_text()
    pos = text.index(start)
    return text[pos:text.index(end, pos) if end else None]


with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    src = work / 'src'
    shutil.copytree(source, src)
    generated = work / 'generated'
    generated.mkdir()
    (generated / 'item_kinds.h').write_text(
        'enum { ITEM_GOLD, ITEM_BOOK_FIRE, ITEM_BOOK_HEAL, ITEM_COUNT=256 };\n')
    (generated / 'monster71_meta.h').write_text(
        'enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW, MONSTER_AI_GARG };\n'
        'static const unsigned char monster71_ai[242]={0};\n')
    (src / 'coop_fixture.inc').write_text(
        section('items.c', 'DropNotice game_drop_notices[', '/* Capture the speaking class')
        + section('items.c', 'int __attribute__((section(".text.ui"))) game_drop_put(', '#include "item_magic.inc"')
        + section('infopanel.inc', 'static UI_FN __attribute__((target("thumb"),minsize)) void info_world(void){')
        + section('coop_runtime.inc', 'static UI_FN void coop_depart(', 'static UI_FN __attribute__((minsize)) void coop_enter('))
    # Keep the order of the actual A decision and countdown, omitting combat.
    (src / 'coop_action.inc').write_text(
        section('game.c', 'int travel_prompt=(pressed&KEY_A)', '#endif')
        + section('game.c', 'if((pressed&KEY_A)&&travel_prompt==', '\n'))
    (src / 'coop_retry.inc').write_text(
        section('coop_runtime.inc', 'else if(menu_mode==4){', 'else if(menu_mode==13){'))
    exe = work / 'check'
    subprocess.run([
        os.environ.get('CC', 'cc'), '-std=gnu11', '-O2', '-DGRAPHICS_ASSETS',
        '-Wno-attributes', '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
        '-fsanitize=undefined', '-fno-sanitize-recover=all',
        '-I', str(src), str(root / 'tests/test_coop_consistency.c'), str(src / 'coop.c'),
        '-o', str(exe)
    ], check=True)
    subprocess.run([str(exe)], check=True)
