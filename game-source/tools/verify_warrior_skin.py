from pathlib import Path
import ast,struct,functools,numpy as np,sys,json,ctypes,hashlib
import argparse,subprocess
p=argparse.ArgumentParser(description="Verify the complete trial frame pool through the production C decoder.")
p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
p.add_argument('--baseline-build',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
args=p.parse_args();root=args.root.resolve()
sys.path.insert(0,str(root/'tools'))
from lz77 import decompress,compress_actor
from refine_hero_pool import encode_nibbles
from asset_bundle import referenced_assets
src=root/'generated';out=args.output.resolve()/'generated';poolnames=['hero_frame_pool.lz','lightning_frame_pool.lz'];pools=[(out/n).read_bytes() for n in poolnames]
module=ast.parse((root/'tools/restore_warrior_skin.py').read_text());functions=[n for n in module.body if isinstance(n,ast.FunctionDef) and n.name in ('nibbles','record','decode')];exec(compile(ast.Module(body=functions,type_ignores=[]),'decoder','exec'))
required=referenced_assets([p for p in args.baseline_build.glob('*.o') if p.name!='assets.o'])
clips={}
for path in out.glob('*.lz'):
 if 'asset_'+path.stem not in required:continue
 b=path.read_bytes()
 if b[:4] not in (b'SPR1',b'SPR3'):continue
 n=struct.unpack_from('<I',b,4)[0];clips[path.name]=(0 if b[:4]==b'SPR1' else 1,struct.unpack_from('<'+'I'*n,b,8),b[:8])
new=[bytearray(p[:8]) for p in pools];mapping={};depths={};fixed=0;flat=0

def emit(pool,off):
 global fixed,flat
 if (pool,off) in mapping:return mapping[pool,off]
 kind,depth,body=record(pool,off)
 if kind in (1,2,3,5):
  pp=0 if kind==5 else pool;ref=emit(pp,struct.unpack_from('<I',body)[0]);d=0 if kind==5 else depths[pp,ref]+1
  body=struct.pack('<I',ref)+body[4:]
  if d>3:
   body=encode_nibbles(decode(pool,off));kind=4;d=0;flat+=1
  if depth!=d:fixed+=1
  depth=d
 pos=len(new[pool]);new[pool].extend(struct.pack('<BBH',kind,depth,len(body))+body);mapping[pool,off]=pos;depths[pool,pos]=depth;return pos
for name,(pool,refs,head) in clips.items():
 refs2=[emit(pool,r) for r in refs];(out/name).write_bytes(head+struct.pack('<'+'I'*len(refs2),*refs2))
for name,p in zip(poolnames,new):struct.pack_into('<I',p,0,len(p));(out/name).write_bytes(p)
print('normalized depth',fixed,'flattened',flat,'pool bytes',list(map(len,new)),flush=True)
so=args.output.resolve()/'skin-codecs.so';subprocess.run(['cc','-shared','-fPIC','-O2','-fno-strict-aliasing','-I',str(root/'src'),str(root/'src/actor_frames.c'),str(root/'src/lz.c'),'-o',str(so)],check=True)
lib=ctypes.CDLL(str(so));func=lib.actor_frame_external;func.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p];func.restype=ctypes.c_uint
def buf(b):return ctypes.create_string_buffer(b)
newbuffers=[buf(bytes(p)) for p in new];oldbuffers=[buf((src/n).read_bytes()) for n in poolnames];dst=(ctypes.c_uint32*512)();scratch=(ctypes.c_uint32*512)();other=(ctypes.c_uint32*512)();count=unchanged=0;hashes={}
for name,(pool,refs,head) in clips.items():
 c=buf((out/name).read_bytes());original=buf((src/name).read_bytes());h=hashlib.sha256();warrior=name.startswith(('hero_w','spell_w'))
 for i,ref in enumerate(refs):
  assert func(c,i,dst,2048,scratch,newbuffers[pool],newbuffers[0])==2048,(name,i,'decode')
  data=bytes(dst);assert data==decode(pool,ref),(name,i,'rewrite changed pixels');h.update(data)
  if not warrior:
   assert func(original,i,other,2048,scratch,oldbuffers[pool],oldbuffers[0])==2048
   assert data==bytes(other),(name,i,'other class changed');unchanged+=1
  count+=1
 hashes[name]=h.hexdigest()
report=json.loads((out/'warrior-skin-report.json').read_text());report.update(production_decoder_verified_frames=count,nonwarrior_identical_frames=unchanged,normalized_depth_records=fixed,flattened_records=flat,pool_bytes_after=sum(map(len,new)),decoded_sha256=hashes)
report['generated_sha256']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in out.glob('*.lz') if p.read_bytes()!=(src/p.name).read_bytes()}
(out/'warrior-skin-report.json').write_text(json.dumps(report,indent=2));print('PASS',count,unchanged,flush=True)
