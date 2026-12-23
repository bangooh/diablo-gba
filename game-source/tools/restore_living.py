"""Repair drawn CL2 zeroes after final actor packing, in an isolated generated/ tree."""
from pathlib import Path
import argparse, ctypes as ct, hashlib, json, re, struct, tempfile
import numpy as np
from PIL import Image
import mpyq
from compact_warrior_pool import host_library
from extract_assets import read_mpq
from lz77 import decompress

def native_frame(raw,width):
    """CL2 skip runs are transparent. Literal and solid runs are opaque even for zero."""
    cursor=struct.unpack_from('<H',raw)[0]
    pixels=bytearray()
    coverage=bytearray()
    while cursor<len(raw):
        op=raw[cursor]
        cursor+=1
        if op<128:
            pixels.extend(bytes(op))
            coverage.extend(bytes(op))
        elif op>=191:
            length=256-op
            pixels.extend(raw[cursor:cursor+length])
            coverage.extend(b'\1'*length)
            cursor+=length
        else:
            length=191-op
            pixels.extend(bytes([raw[cursor]])*length)
            coverage.extend(b'\1'*length)
            cursor+=1
    assert cursor==len(raw) and len(pixels)==len(coverage) and not len(pixels)%width
    height=len(pixels)//width
    size=max(128,width,height)
    def sample(buf):
        canvas=Image.new('L',(size,size))
        im=Image.frombytes('L',(width,height),bytes(buf)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        canvas.paste(im,((size-width)//2,size-height))
        return np.asarray(canvas.resize((64,64),Image.Resampling.NEAREST))
    return sample(pixels),sample(coverage)

def sample_clip(raw,width):
    frames=[]
    for pos in struct.unpack_from('<8I',raw):
        n=struct.unpack_from('<I',raw,pos)[0]
        offsets=struct.unpack_from('<%dI'%(1+n),raw,pos+4)
        for a,b in zip(offsets,offsets[1:]):
            frames.append(native_frame(raw[pos+a:pos+b],width))
    return [np.stack(arr) for arr in zip(*frames)]

def decode(lib,blob,pool):
    count=struct.unpack_from('<I',blob,4 if blob[:3]==b'SPR' else 0)[0]
    dst=ct.create_string_buffer(2048)
    tmp=ct.create_string_buffer(2048)
    assert 0<count<=1024
    frames=[]
    for i in range(count):
        assert lib.actor_frame_external(blob,i,dst,2048,tmp,pool,pool)==2048
        frames.append(dst.raw)
    v=np.frombuffer(b''.join(frames),np.uint8)
    return np.stack([v&15,v>>4],1).reshape(count,8,8,8,8).transpose(0,1,3,2,4).reshape(count,64,64)

def encode(frames):
    """SPR4 consists of two tile masks, one flag byte per live tile, then pairs of rows."""
    packed=frames[:,:,::2] | (frames[:,:,1::2]<<4)
    tiles=packed.reshape(-1,8,8,8,4).transpose(0,1,3,2,4).reshape(-1,64,4,8)
    first=12+4*len(frames)
    body=bytearray()
    offsets=[]
    seen={}
    for tile in tiles:
        key=tile.tobytes()
        if key not in seen:
            seen[key]=first+len(body)
            active=tile.any(2)
            mask=np.packbits(active.any(1),bitorder='little').tobytes()
            flags=np.packbits(active,axis=1,bitorder='little').ravel()
            runs=flags[flags!=0].tobytes()
            data=runs+bytes(-len(runs)%4)+tile[active].tobytes()
            body.extend(struct.pack('<I',len(data))+mask+data)
        offsets.append(seen[key])
    return struct.pack('<4sII',b'SPR4',len(frames),first+len(body))+struct.pack('<%dI'%len(offsets),*offsets)+body

def palette_slot(rows):
    # A shared CL2 clip must work with every base and highlighted palette.
    # Minimize worst-case distance to black, breaking ties by average energy.
    words=np.array(rows,dtype=np.int32).reshape(-1,2,16)[:,:,1:]
    rgb=(words[...,None]>>np.array([0,5,10]))&31
    energy=(rgb*rgb).sum(3)
    return 1+int(np.argmin(energy.max((0,1))*10*len(rows)+energy.sum((0,1))))

def run(mpq,catalog_path,work,output):
    g=work/'generated'
    table=json.loads(catalog_path.read_text())['records']
    lines=[(g/f'monster71_{n}.inc').read_text().splitlines() for n in ['art','hit','special']]
    groups={}
    for x in table:
        k=x['kind']
        r=table[x['base_kind']] if x.get('role')=='minion' else x
        names=re.findall(r'asset_(\w+)',lines[0][k])
        pal=names.pop()
        palette=struct.unpack('<32H',decompress((g/(pal+'.lz')).read_bytes()))
        names.extend(re.findall(r'asset_(\w+)',lines[1][k]+lines[2][k]))
        assert len(names) in (4,5)
        for name,state in zip(names,'nwahs'):
            ref=(r['graphic'].replace('%c',state),r['width'])
            group=groups.setdefault(name,{'ref':ref,'palettes':[],'ids':[]})
            assert group['ref']==ref
            group['palettes'].append(palette)
            group['ids'].append(k)
    pool=(g/'hero_frame_pool.lz').read_bytes()
    archive=mpyq.MPQArchive(str(mpq),listfile=False)
    report={}
    with tempfile.TemporaryDirectory() as tmp:
        lib=host_library(work/'src',Path(tmp)/'decode.so')
        for name,group in groups.items():
            path=g/(name+'.lz')
            original=path.read_bytes()
            frame=decode(lib,original,pool)
            resource,width=group['ref']
            native,mask=sample_clip(read_mpq(archive,resource),width)
            assert native.shape==frame.shape
            blank=(mask!=0)&(native==0)
            slot=palette_slot(group['palettes'])
            assert np.array_equal(frame>0,native>0) or (original[:4]==b'SPR4' and np.array_equal(frame>0,mask!=0)),name
            repaired=frame.copy()
            repaired[blank]=slot
            assert np.array_equal(repaired>0,mask!=0)
            assert np.array_equal(frame[~blank],repaired[~blank])
            encoded=encode(repaired)
            assert np.array_equal(decode(lib,encoded,pool),repaired)
            path.write_bytes(encoded)
            report[name]=dict(resource=resource,slot=slot,ids=group['ids'],count=len(frame),
                frames=int(blank.any((1,2)).sum()),restored=int(blank.sum()),old_bytes=len(original),
                new_bytes=len(encoded),sha256=hashlib.sha256(encoded).hexdigest())
    output.write_text(json.dumps(report,indent=2)+'\n')
    print('clips',len(report),{k:sum(s[k] for s in report.values())
         for k in ['count','frames','restored','old_bytes','new_bytes']})

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ['mpq','catalog','work','output']:
        p.add_argument('--'+arg,required=True,type=Path)
    x=p.parse_args()
    run(x.mpq,x.catalog,x.work,x.output)
