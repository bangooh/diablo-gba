"""Asset-free lobby, save, floor-validation and codec regressions. Requires a C compiler."""
from pathlib import Path
import ast,os,subprocess,tempfile,sys
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
 for enabled in (0,1):
  exe=Path(d)/'test-animation-trim'
  subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-Wall','-Wextra',
                  '-DPERF_ANIMATION_TRIM='+str(enabled),'-DPERF_MONSTER_ATTACK_TRIM='+str(enabled),'-I',str(r/'game-source/src'),
                  str(r/'tests/test_animation_trim.c'),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
subprocess.run([sys.executable, '-m', 'unittest', 'discover', '-s', str(r/'tests'), '-p', 'test_build_environment.py'], check=True)
for f in r.rglob('*.py'):ast.parse(f.read_text(),filename=str(f))
with tempfile.TemporaryDirectory() as d:
 exe=Path(d)/'test-lobby'
 subprocess.run([os.environ.get('CC','cc'),'-std=c11','-DLINK_HOST_TEST','-I',str(r/'game-source/src'),str(r/'tests/test_lobby.c'),str(r/'game-source/src/link.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

# Run each distributed flash implementation against the same fault scenarios.
with tempfile.TemporaryDirectory() as d:
 for source in ('game-source/src/flash.c','variants/flash-standard.c','variants/flash-ez4.c'):
  exe=Path(d)/'test-flash'
  subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-DFLASH_HOST_TEST',
                  '-I',str(r/'game-source/src'),str(r/'tests/test_flash.c'),str(r/source),
                  '-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

 exe=Path(d)/'test-ez4-sram'
 subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-DEZ4_HOST_TEST',
                 '-I',str(r/'game-source/src'),str(r/'tests/test_ez4_sram.c'),
                 str(r/'variants/flash-ez4.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

# Compile the actual Game/archive declarations and validator without MPQ assets.
# Only ITEM_COUNT is supplied as a boundary fixture; no generated item art/catalog
# is needed. Pull layouts from production text so tests cannot silently drift.
import re
game=(r/'game-source/src/game.h').read_text()
menu=(r/'game-source/src/menu.inc').read_text()
def extract(pattern,text):
 match=re.search(pattern,text,re.S)
 if not match:raise RuntimeError('Production declaration changed: '+pattern)
 return match.group(0)
declarations='\n'.join([
 '#include <stdint.h>\n#include <stddef.h>\n#define GRAPHICS_ASSETS\n#define UI_FN\ntypedef int32_t GameGold;',
 extract(r'enum \{ MAP_W=80,.*?\};',game),
 *[extract(r'typedef struct \{[^{}]*\} '+name+r';',game) for name in ('Enemy','Drop','Prop')],
 extract(r'typedef struct \{\s*uint8_t map\[.*?\} Game;',game),
 extract(r'#define MONSTER_TYPES \d+',game),
 *[extract(r'typedef struct \{[^{}]*\} '+name+r';',menu) for name in ('SavedEnemy','SavedDrop','SavedProp')],
 *[extract(r'#define '+name+r' [^\n]+',menu) for name in ('FLOOR_MIDDLE_OFFSET','FLOOR_MIDDLE_BYTES','FLOOR_END_OFFSET')],
 extract(r'typedef struct \{SavedEnemy.*?\} FloorState;',menu),
])
with tempfile.TemporaryDirectory() as d:
 harness=Path(d)/'floor.c'
 harness.write_text(declarations+'\n'+(r/'tests/test_floor_validation.c').read_text())
 for count in (200,256):
  exe=Path(d)/'test-floor'
  subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-Wall','-Wextra',
                  '-DITEM_COUNT='+str(count),'-I',str(r/'game-source/src'),str(harness),
                  '-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

with tempfile.TemporaryDirectory() as d:
 exe=Path(d)/'test-codecs'
 subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-fno-strict-aliasing',
                 '-I',str(r/'game-source/src'),str(r/'tests/test_codecs.c'),
                 str(r/'game-source/src/lz.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

subprocess.run([sys.executable, str(r/"tests/test_release_regressions.py")], check=True)
subprocess.run([sys.executable, str(r/"tests/test_build_regressions.py")], check=True)

subprocess.run([sys.executable, str(r/"tests/test_brightness.py")], check=True)
subprocess.run([sys.executable, str(r/"tests/test_fixed_ui.py")], check=True)

for test in ("test_object_order.py", "test_lightning_trail.py", "test_projectile_walk.py",
             "test_travel_prompt.py", "test_effect_positions.py", "test_monster_hazard_query.py",
             "test_monster_path.py", "test_actor_plan.py", "test_effect_atlas.py",
             "test_door_cache.py", "test_actor_tiles.py", "test_effect_limit.py",
             "test_warrior_coverage.py", "test_container_audio.py", "test_audio_dma.py",
             "test_door_redraw.py",
             "test_portal_save.py", "test_coop_consistency.py", "test_quest_generation.py",
             "test_combat_regressions.py", "test_item_consistency.py", "test_ui_consistency.py"):
 subprocess.run([sys.executable,str(r/"tests"/test)],check=True)
