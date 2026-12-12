"""Build isolated renderer fixtures; never overwrites the playable source tree.
Requires a verified pre-trim baseline build, a trial build, Zig 0.13.0, readelf,
and the mGBA 0.10.5 runner compiled from tests/animation_benchmark_runner.c.
"""
import argparse,json,re,shutil,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
for key in ('zig','baseline-build','trial-build','runner','output'):
 p.add_argument('--'+key,required=True)
p.add_argument('--monster-attacks',action='store_true',help='Compare against the previous idle/walk/death trial')
a=p.parse_args();r=Path(__file__).resolve().parents[1]
out=Path(a.output).resolve();src=out/'source';src.mkdir(parents=True,exist_ok=True)
for name in ('src','generated'):
 shutil.copytree(r/'game-source'/name,src/name,dirs_exist_ok=True)
shutil.copy(r/'game-source/link.ld',src/'link.ld')
f=src/'src/gba_mode0.c';s=f.read_text()
fixture='monster_attack_benchmark.inc' if a.monster_attacks else 'animation_trim_benchmark.inc'
s=s.replace('UI_FN int main(void){',(r/'tests/benchmarks'/fixture).read_text()+'\nUI_FN int main(void){',1)
s=s.replace('frontend_enter(&state.animation_frame,1);','animation_benchmark();',1);f.write_text(s)
header=(r/'game-source/src/animation_trim.h').read_text()
for enabled,name,reuse in ((0,'original',a.baseline_build),(1,'trim',a.trial_build)):
 if a.monster_attacks:
  before=s.replace('if(!coop_active&&count>=16)anim=monster_attack_pose(game.enemies[i-1].kind,anim,count);','')
  before=re.sub(r'static UI_FN unsigned monster_attack_pose\([^}]+}\n','',before)
  f.write_text(s if enabled else before)
  (src/'src/animation_trim.h').write_text(header)
 else:
  (src/'src/animation_trim.h').write_text(header.replace('#define PERF_ANIMATION_TRIM 1','#define PERF_ANIMATION_TRIM '+str(enabled)))
 dest=out/name
 subprocess.run([sys.executable,str(r/'game-source/build.py'),'--zig',a.zig,
  '--source-root',str(src),'--output',str(dest),'--reuse-objects',str(Path(reuse).resolve()),
  '--recompile','gba_mode0.c'],check=True)
 symbols=subprocess.check_output(['readelf','-s',str(dest/'diablo-gba-assets.elf')],text=True)
 address=re.search(r'\s([0-9a-f]+)\s+32\s+OBJECT\s+GLOBAL\s+DEFAULT\s+\d+\s+animation_bench\b',symbols).group(1)
 result=subprocess.check_output([str(Path(a.runner).resolve()),str(dest/'diablo-gba-assets.gba'),'0x'+address],text=True)
 data=json.loads(result);assert data['values'][0]==99
 (out/(name+'-result.json')).write_text(json.dumps(data,indent=2)+'\n')
 print(name,data)
