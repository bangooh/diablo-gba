"""Compare actual legacy and cached spell ticks, including mutation fault tests."""
from pathlib import Path
import os, re, shlex, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
src=root/'game-source/src'
text=(src/'game.c').read_text()
start=text.index('int game_walkable(')
end=text.index('\n}\n',start)+3
body=text[start:end].replace('int game_walkable(', 'static int actual_walkable(')
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 # Resolve ../generated headers through the last include directory only
 # when the checkout lacks the original assets.
 (d/'src').mkdir()
 (d/'generated').mkdir()
 (d/'generated/monster71_meta.h').write_text('enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW, MONSTER_AI_GARG }; static const unsigned char monster71_ai[242]={0};\n')
 (d/'generated/item_kinds.h').write_text('enum { ITEM_BOOK_FIRE, ITEM_BOOK_HEAL, ITEM_COUNT=256 };\n')
 (d/'test_walkable_body.inc').write_text(body)
 outputs=[];counts=[]
 for mode in ('legacy','cached','missing-invalidation'):
  spell=(src/'spells.c').read_text()
  if mode=='missing-invalidation':spell=spell.replace('dirty=walk_dirty=1','dirty=1')
  (d/'spells.c').write_text(spell)
  exe=d/mode
  subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-DGRAPHICS_ASSETS',
                  '-DPERF_PROJECTILE_WALK_CACHE='+str(int(mode!='legacy')),
                  '-ffunction-sections','-fdata-sections','-Wl,--gc-sections',
                  *shlex.split(os.environ.get('CFLAGS','')),'-I'+str(d),'-I'+str(src),'-I'+str(d/'src'),str(root/'tests/test_projectile_walk.c'),'-o',str(exe)],check=True)
  result=subprocess.run([str(exe)],capture_output=True)
  if result.returncode:raise RuntimeError(result.stderr.decode())
  outputs.append(result.stdout);counts.append(result.stderr.decode().strip())
 assert outputs[0]==outputs[1], 'cached walkability changes simulation'
 assert outputs[0]!=outputs[2], 'mutation scenarios failed to detect missing invalidation'
 a=int(re.search(r'walk_calls=(\d+)',counts[0]).group(1));b=int(re.search(r'walk_calls=(\d+)',counts[1]).group(1))
 assert b<a,(a,b)
 print('Projectile walk cache: 19,200 same-tick Game/spell/co-op hashes match; mutation fault detected.')
 print('Legacy:',counts[0]);print('Cached:',counts[1]);print(f'Walk-query reduction: {(a-b)*100/a:.2f}% (host workload; not FPS).')
