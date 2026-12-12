"""Build/run matched combat scenes; private generated assets and mGBA runner required."""
from pathlib import Path
import argparse,json,os,re,shutil,subprocess,sys
p=argparse.ArgumentParser(description=__doc__)
for k in ('zig','runner','output'):p.add_argument('--'+k,required=True)
p.add_argument('--baseline-ref',default='c48399ad8337283c939cf4fa9fb4181a4921f416');p.add_argument('--generated',type=Path)
a=p.parse_args();root=Path(__file__).resolve().parents[1];out=Path(a.output).resolve();out.mkdir(parents=True,exist_ok=False)
assets=a.generated or root/'game-source/generated'
for label in ('before','after'):
 src=out/(label+'-source');shutil.copytree(root/'game-source/src',src/'src');shutil.copytree(assets,src/'generated')
 if label=='before':
  for file in ('gba_mode0.c','spells.c','monster_ai.c','monster_path.inc'):
   (src/'src'/file).write_bytes(subprocess.check_output(['git','show',a.baseline_ref+':game-source/src/'+file],cwd=root))
 code=(src/'src/gba_mode0.c').read_text();code=code.replace('UI_FN int main(void){',(root/'tests/fixtures/combat_stress.inc').read_text()+'\nUI_FN int main(void){',1).replace('frontend_enter(&state.animation_frame,1);','perf_setup();',1).replace('singleplayer_run_frame(held,pressed,elapsed,&state);','perf_update();singleplayer_run_frame(held,pressed,elapsed,&state);',1);(src/'src/gba_mode0.c').write_text(code)
 build=out/label
 with (out/(label+'-build.log')).open('w') as log:subprocess.run([sys.executable,str(root/'game-source/build.py'),'--zig',a.zig,'--source-root',str(src),'--output',str(build)],stdout=log,stderr=log,check=True)
 symbols=subprocess.check_output(['readelf','-sW',str(build/'diablo-gba-assets.elf')],text=True)
 def sym(n):return '0x'+re.search(r'\s([0-9a-f]+)\s+\d+\s+OBJECT\s+\w+\s+DEFAULT\s+\d+\s+'+n+r'\b',symbols).group(1)
 results=[]
 for scene in (5,7,8,9,10,11,12,13,14):
  data=json.loads(subprocess.check_output([str(Path(a.runner).resolve()),str(build/'diablo-gba-assets.gba'),sym('perf_control'),sym('frame_state'),sym('frame_profile'),str(scene)],text=True));data['fps']=data['commits']*(16777216/280896)/1800;results.append(data);print(label,scene,data['fps'],flush=True)
  (out/(label+'.json')).write_text(json.dumps(results,indent=2)+'\n')
