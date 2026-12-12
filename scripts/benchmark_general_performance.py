from pathlib import Path
import subprocess,re,shutil,json,argparse
p=argparse.ArgumentParser()
for key in ("zig","release-build","trial-build","runner","output"):p.add_argument("--"+key,required=True)
a=p.parse_args()
repo=Path(__file__).resolve().parents[1]
work=Path(a.output).resolve();work.mkdir(parents=True,exist_ok=True)
root=repo/'game-source';src=work/'source';src.mkdir(exist_ok=True)
for name in ['src','generated']:shutil.copytree(root/name,src/name,dirs_exist_ok=True)
shutil.copy(root/'link.ld',src/'link.ld')
for label,reuse in [('release',a.release_build),('trial',a.trial_build)]:
 s=subprocess.check_output(['git','-C',str(repo),'show','b098dfb3c3cbe05e76b55c3446d42dcf1637156e:game-source/src/gba_mode0.c'],text=True) if label=='release' else (root/'src/gba_mode0.c').read_text()
 s=s.replace('UI_FN int main(void){',(repo/'tests/benchmarks/general_performance.inc').read_text()+'\nUI_FN int main(void){',1).replace('frontend_enter(&state.animation_frame,1);','perf_setup();',1)
 s=s.replace('singleplayer_run_frame(held,pressed,elapsed,&state);','perf_update();singleplayer_run_frame(held,pressed,elapsed,&state);',1)
 (src/'src/gba_mode0.c').write_text(s);dest=(work/label)
 with open(str(dest)+'.log','w') as log:
  subprocess.run(['python',str(root/'build.py'),'--zig',a.zig,'--source-root',str(src.resolve()),'--output',str(dest.resolve()),'--reuse-objects',str(Path(reuse).resolve()),'--recompile','gba_mode0.c'],stdout=log,stderr=log,check=True)
 symbols=subprocess.check_output(['readelf','-s',str(dest/'diablo-gba-assets.elf')],text=True)
 def sym(n):return '0x'+re.search(r'\s([0-9a-f]+)\s+\d+\s+OBJECT\s+\w+\s+DEFAULT\s+\d+\s+'+n+r'\b',symbols).group(1)
 results=[]
 for scene in range(1,10):
  result=subprocess.check_output([str(Path(a.runner).resolve()),str(dest/'diablo-gba-assets.gba'),sym('perf_control'),sym('frame_state'),sym('frame_profile'),str(scene)],text=True)
  data=json.loads(result);results.append(data);print(label,result,flush=True)
  (work/(label+'.json')).write_text(json.dumps(results,indent=2))
