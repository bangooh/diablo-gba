from pathlib import Path
import sys,struct,json,hashlib,re,functools,shutil
import argparse
p=argparse.ArgumentParser(description="Restore native warrior skin colors in an isolated asset tree.")
p.add_argument("--root",type=Path,default=Path(__file__).resolve().parents[1])
p.add_argument("--mpq",type=Path,required=True)
p.add_argument("--baseline-build",type=Path,required=True)
p.add_argument("--output",type=Path,required=True)
p.add_argument("--palette-mode",choices=("skin", "skin-hair", "keep"),default="skin",help="keep repairs opaque black on an existing Warrior build without changing its palette or opaque colors")
p.add_argument("--all-players",action="store_true",help="Repair all three classes, using keep mode")
args=p.parse_args()
if args.all_players and args.palette_mode!="keep":p.error("--all-players requires --palette-mode keep")
import numpy as np
import mpyq
root=args.root.resolve();src=root/'generated';out=args.output.resolve()/'generated'
assert out!=src, 'Use a separate output directory'
out.parent.mkdir(parents=True,exist_ok=True)
shutil.copytree(src,out,dirs_exist_ok=True);shutil.copytree(root/'src',out.parent/'src',dirs_exist_ok=True);shutil.copy(root/'link.ld',out.parent/'link.ld')
sys.path.insert(0,str(root/'tools'))
from extract_assets import read_mpq,cl2_frames
from warrior_coverage import sample, restore_coverage
from lz77 import decompress,compress_actor,compress,indexed
from refine_hero_pool import encode_nibbles
from asset_bundle import referenced_assets
required=referenced_assets([p for p in args.baseline_build.glob('*.o') if p.name!='assets.o'])
if 'asset_hero_frame_pool' not in required:
 raise ValueError('A production build with player assets is required')
mpq=mpyq.MPQArchive(str(args.mpq),listfile=False)
palbytes=read_mpq(mpq,r'Levels\L1Data\L1_1.PAL');pal=[tuple(palbytes[i:i+3]) for i in range(0,768,3)]
oldpal=decompress((src/'obj_palette.lz').read_bytes());colors=list(struct.unpack('<16H',oldpal[:32]));oldrgb=[tuple(((c>>s)&31)*255//31 for s in (0,5,10)) for c in colors]
keep=args.palette_mode=="keep"
skin_slots={} if keep else {15:196,14:201,12:205}
native_slots=skin_slots.copy()
newcolors=colors.copy()
if args.palette_mode=="skin-hair":
 skin_slots={3:196,4:200,8:202,12:204,14:206,15:207}
 # Native head pixels use 206/207 plus dark red 174 and dark brown 223.
 # Four gray levels retain metal silhouette/highlights; sacrifice midtones.
 native_slots={**skin_slots,9:174,13:223}
 newcolors[2]=colors[3];newcolors[7]=colors[8]
for j,i in native_slots.items():newcolors[j]=sum((pal[i][k]>>3)<<(k*5) for k in range(3))
newrgb=[tuple(((c>>s)&31)*255//31 for s in (0,5,10)) for c in newcolors]
# Preserve original luminance/chroma families: native 192..207 is the skin ramp.
def nearest(i,indices,rgb):return min(indices,key=lambda j:sum((rgb[j][k]-pal[i][k])**2 for k in range(3)))
oldlut=[0]+[nearest(i,range(1,16),oldrgb) for i in range(1,256)]
lut=None if keep else [0]+[nearest(i,list(skin_slots) if 192<=i<=207 else [j for j in range(1,16) if j not in skin_slots],newrgb) for i in range(1,256)]
black_slot=nearest(0,range(1,16),newrgb)
restored=0
black_slots={}
# Write directly from native five-bit components.
if not keep:
 newpal=struct.pack('<16H',*newcolors)+oldpal[32:];(out/'obj_palette.lz').write_bytes(compress(newpal));(out/'obj_palette.bin').write_bytes(newpal)
poolnames=['hero_frame_pool.lz','lightning_frame_pool.lz'];pools=[(src/n).read_bytes() for n in poolnames]
def nibbles(data):
 a=[v for b in data for v in (b&15,b>>4)];dst=[];p=0
 while len(dst)<4096:
  v=a[p];p+=1
  if v:dst.append(v);continue
  n=a[p];p+=1
  if n==15:n=15+a[p]+16*a[p+1];p+=2
  elif n==0:n=271+a[p]+16*a[p+1]+256*a[p+2];p+=3
  dst.extend([0]*n)
 assert len(dst)==4096
 return bytes(dst[i]|dst[i+1]<<4 for i in range(0,4096,2))
def record(pool,off):
 kind,depth,size=struct.unpack_from('<BBH',pools[pool],off);body=pools[pool][off+4:off+4+size];return kind,depth,body
@functools.lru_cache(None)
def decode(pool,off):
 kind,depth,b=record(pool,off)
 if kind==0:return decompress(b)
 if kind==4:return nibbles(b)
 parent=struct.unpack_from('<I',b)[0];base=decode(0 if kind==5 else pool,parent)
 if kind in (3,5):delta=nibbles(b[4:])
 else:
  raw=decompress(b[4:]) if kind==2 else b[4:];delta=bytearray();p=0
  while p<len(raw):
   t=raw[p];p+=1;n=(t&127)+1
   if t&128:delta.extend(bytes(n))
   else:delta.extend(raw[p:p+n]);p+=n
  delta=bytes(delta)
 assert len(base)==len(delta)==2048
 return bytes(np.bitwise_xor(np.frombuffer(base,dtype=np.uint8),np.frombuffer(delta,dtype=np.uint8)))
clips={};desired={};primary={};standalone=0;verified=0;sources={}
for path in sorted(src.glob('*.lz')):
 if 'asset_'+path.stem not in required:continue
 b=path.read_bytes()
 if b[:4] in (b'SPR1',b'SPR3'):
  pool=0 if b[:4]==b'SPR1' else 1;n=struct.unpack_from('<I',b,4)[0];refs=struct.unpack_from('<'+'I'*n,b,8);clips[path.name]=(pool,refs,b[:8])
for name in sorted(required):
 name=name[6:];m=re.fullmatch(r'(hero|spell)_([wrs][lmh][nusdbmhta])_(as|aw|at|ht|st|wl|bl|fm|qm|lm)',name);death=re.fullmatch(r'hero_death_([wrs][lmh]n)',name)
 if not m and not death:continue
 prefix=(m[2] if m else death[1]).upper();state=m[3] if m else 'dt'
 if prefix[0]!='W' and not args.all_players:continue
 cls='WRS'.index(prefix[0]);folder=('Warrior','Rogue','Sorceror')[cls]
 if keep:
  palette=decompress((src/('obj_palette.lz','rogue_palette.lz','sorcerer_palette.lz')[cls]).read_bytes())
  rgb=[tuple(((v>>shift)&31)*255//31 for shift in (0,5,10)) for v in struct.unpack('<16H',palette[:32])]
  black_slot=nearest(0,range(1,16),rgb)
  black_slots[folder]=black_slot
 mpqpath=f'PlrGFX\\{folder}\\{prefix}\\{prefix}{state.upper()}.CL2';raw=read_mpq(mpq,mpqpath);sources[mpqpath]=hashlib.sha256(raw).hexdigest()
 width=128 if state=='dt' or (state=='at' and not (cls==0 and prefix[-1]=='B')) or (cls==2 and state in ('fm','qm','lm')) else 96
 groups=cl2_frames(raw,width);count=len(groups[0]);selected=list(range(count))
 # CL2 transparent runs and opaque source index 0 are distinct. A second
 # decode supplies coverage only, so no native palette entry is reserved.
 # Preserve the historical skin and skin-hair trials byte for byte.
 covered=cl2_frames(raw,width,opaque_zero=1) if keep else groups
 if state=='fm':selected=json.loads((src/'cast-frames-report.json').read_text())['selection'][cls]
 if state=='qm':
  release=(13,11,7)[cls];selected=[0,release//2,release,release+1,(release+count-1)//2,count-1]
 if state=='lm':selected=json.loads((src/'cast-families-stage69-report.json').read_text())['selection'][cls]
 if death:selected=[count-1];groups=[groups[0]]*8;covered=[covered[0]]*8
 b=(src/(name+'.lz')).read_bytes();frames=[]
 for d,group in enumerate(groups):
  for j,idx in enumerate(selected):
   native=sample(group[idx]);solid=sample(covered[d][idx])!=0
   f=d*len(selected)+j
   if name+'.lz' in clips:
    pool,refs,_=clips[name+'.lz'];assert len(refs)==len(selected)*8
    original=decode(pool,refs[f])
   else:
    n=struct.unpack_from('<I',b)[0];assert n==len(selected)*8
    off=struct.unpack_from('<I',b,4+4*f)[0];original=decompress(b[off:])
   try:
    new,added=restore_coverage(original,native,solid,black_slot,lut,oldlut)
   except ValueError as error:
    raise ValueError(f'{name} direction {d} frame {j}: {error}') from error
   restored+=added;frames.append(new)
   if name+'.lz' in clips:
    key=(pool,refs[f],new);desired[(name+'.lz',f)]=key;primary.setdefault((pool,refs[f]),key)
   verified+=1
 if name+'.lz' not in clips:(out/(name+'.lz')).write_bytes(indexed(b''.join(frames),2048));standalone+=1
 print('native verified',name,len(frames),flush=True)
# Preserve the original reference graph for changed poses; retain original nodes
# wherever other classes or LM external references still need their exact pixels.
outputs=[bytearray(p[:8]) for p in pools];mapped={};newdecode={};newdepth={};seen=[{},{}]
def emit(key):
 if key in mapped:return mapped[key]
 pool,off,pixels=key;kind,depth,body=record(pool,off)
 value=decode(pool,off) if pixels is None else pixels
 if value in seen[pool]:mapped[key]=seen[pool][value];return mapped[key]
 if pixels is None:
  if kind in (1,2,3,5):
   parent=(0 if kind==5 else pool,struct.unpack_from('<I',body)[0],None);ref=emit(parent);body=struct.pack('<I',ref)+body[4:]
 else:
  # Keyframes and XOR patches use the same existing bounded decoder.
  encoded=encode_nibbles(value);newkind=4;newdep=0
  if not keep or kind==0:
   packed=compress_actor(value)
   if len(packed)<len(encoded):encoded=packed;newkind=0
  if kind in (1,2,3,5):
   pk=(0 if kind==5 else pool,struct.unpack_from('<I',body)[0]);parent=primary.get(pk,(*pk,None));ref=emit(parent)
   pv=newdecode[(pk[0],ref)];pd=newdepth[(pk[0],ref)]
   if kind==5 or pd<3:
    delta=bytes(np.bitwise_xor(np.frombuffer(value,dtype=np.uint8),np.frombuffer(pv,dtype=np.uint8)));enc=struct.pack('<I',ref)+encode_nibbles(delta)
    if len(enc)<len(encoded):encoded=enc;newkind=5 if kind==5 else 3;newdep=0 if kind==5 else pd+1
  kind,depth,body=newkind,newdep,encoded
 offset=len(outputs[pool]);outputs[pool].extend(struct.pack('<BBH',kind,depth,len(body))+body)
 mapped[key]=offset;seen[pool][value]=offset;newdecode[(pool,offset)]=value;newdepth[(pool,offset)]=depth;return offset
unchanged=0
for name,(pool,refs,head) in clips.items():
 newrefs=[]
 for f,off in enumerate(refs):
  key=desired.get((name,f),(pool,off,None));ref=emit(key);newrefs.append(ref)
  if key[2] is None:assert newdecode[(pool,ref)]==decode(pool,off);unchanged+=1
 (out/name).write_bytes(head+struct.pack('<'+'I'*len(newrefs),*newrefs))
for name,old,new in zip(poolnames,pools,outputs):
 struct.pack_into('<I',new,0,len(new));(out/name).write_bytes(new);print('POOL',name,len(old),'->',len(new),flush=True)
report={'source_palette_sha256':hashlib.sha256(palbytes).hexdigest(),'source_skin_range':[192,207],'palette_mode':args.palette_mode,'palette_slots':native_slots,'old_rgb':oldrgb,'new_rgb':newrgb,'native_frames_verified':verified,'nonwarrior_pooled_frames_verified':unchanged,'standalone_clips':standalone,'sources':sources,'pool_bytes_before':sum(map(len,pools)),'pool_bytes_after':sum(map(len,outputs)),'generated_sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in out.glob('*.lz') if p.read_bytes()!=(src/p.name).read_bytes()}}
if keep:report.update(opaque_black_slots=black_slots,restored_pixels=restored)
(out/'warrior-skin-report.json').write_text(json.dumps(report,indent=2));print('DONE',verified,unchanged,restored,flush=True)
