"""Compile production travel decisions and HUD with mocked world transitions.

No assets or emulator are required. These assertions cover the action advertised
by the panel, including notice expiration and quest entrance state boundaries.
"""
from pathlib import Path
import os,re,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
src=root/'game-source/src'
def extract(pattern,text):
 m=re.search(pattern,text,re.S)
 if not m:raise AssertionError(pattern)
 return m.group(0)
def portable(s):
 return s.replace('__attribute__((section(".text.ui"),target("thumb"),minsize))','').replace('__attribute__((target("thumb"),minsize))','')
h=(src/'game.h').read_text()
pre='\n'.join(['#include <stdint.h>\n#include <assert.h>\n#include <stdio.h>\n#include <string.h>\n#define GRAPHICS_ASSETS\n#define UI_FN\n#define QUEST_FN\ntypedef int32_t GameGold;',
 extract(r'enum \{ MAP_W=80,.*?\};',h),
 *[extract(r'typedef struct \{[^{}]*\} '+n+r';',h) for n in ['Enemy','Drop','Prop','QuestProgress']],
 extract(r'typedef struct \{\s*uint8_t map\[.*?\} Game;',h),
 extract(r'enum \{ TRAVEL_NONE.*?\};',h),extract(r'enum \{ TARGET_ITEM.*?\};',h),extract(r'enum \{ PROP_SARC.*?\};',h),
 *[extract(r'#define '+n+r' [^\n]+',h) for n in ['REGION_BONE','REGION_KING','REGION_WATER','REGION_VILE']],
 extract(r'enum \{ GAME_BOOK_NOTICE_BASE.*?\};',h),
 extract(r'#define SPELL_CASTING\(s\) [^\n]+',(src/'spells.h').read_text()),
 extract(r'#define SPELL_SKILL_SWING [^\n]+',(src/'spells.h').read_text()),
 extract(r'enum \{ SPELL_LIGHTNING.*?\};',(src/'spells.h').read_text())])
quest=(src/'quests.c').read_text();quest=quest[quest.index('QUEST_FN int game_quest_entry_target'):quest.index('\n#include "finale.inc"')]
world=(src/'infopanel.inc').read_text();world=world[world.index('static UI_FN __attribute__((target("thumb"),minsize)) void info_world(void){'):]
body=(root/'tests/test_travel_prompt.c').read_text()
stubs,tests=body.split('/* PRODUCTION INSERT */')
region=portable((src/'region_input.inc').read_text())
# game_step must capture the advertised action before decrementing notices.
s=(src/'game.c').read_text();start=s.index('void game_step(')
assert s.index('int travel_prompt=',start)<s.index('g->pickup_notice_ticks--',start)
assert 'travel_prompt==game_travel_prompt(g)&&game_try_travel(g)' in s
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'test.c').write_text(pre+'\n'+stubs+'\n'+quest+'\n'+region+'\n'+portable(world)+'\n'+tests)
 subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-Wall','-Wextra','-Wno-unused-parameter',str(p/'test.c'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
