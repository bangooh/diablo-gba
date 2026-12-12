"""Production old/new draw equivalence with pure deterministic query services.

Provide BEFORE_C AFTER_C or compare the retained pre-change function with production.
"""
from pathlib import Path
import os, shlex, subprocess, sys, tempfile
root=Path(__file__).resolve().parents[1]
work=root.parent/'perf-work'
paths=list(map(Path,sys.argv[1:])) or [root/'tests/fixtures/effect_positions_before.inc',root/'game-source/src/gba_mode0.c']
assert len(paths)==2

def extract(text,start):
 p=text.index(start);return text[p:text.index('\n}\n',p)+3]

with tempfile.TemporaryDirectory() as tmp:
 d=Path(tmp)
 for kind,path in zip(('old','new'),paths):
  function=extract(path.read_text(),'THUMB_FN static UI_FN void draw_spell_effects(unsigned frame){')
  (d/f'test_draw_{kind}.inc').write_text(function.replace('draw_spell_effects(',f'draw_{kind}('))
 body=extract((root/'game-source/src/spells.c').read_text(),'unsigned game_spell_bolt_world(')
 (d/'test_bolt_world.inc').write_text(body)
 exe=d/'test'
 subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O2','-DGRAPHICS_ASSETS',
                 '-I'+str(d),'-I'+str(root/'game-source/src'),*shlex.split(os.environ.get('CFLAGS','')),
                 str(root/'tests/test_effect_positions.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
