#!/usr/bin/env python3
"""Validate the linked effects table and actual ROM guard bytes for DMA2 tails."""
import argparse
import hashlib
import json
import struct
import subprocess
from pathlib import Path

p=argparse.ArgumentParser();p.add_argument('base',type=Path);p.add_argument('--output',type=Path,required=True)
p.add_argument('--stage66', type=Path, help='Use the linked 6144 Hz clip manifest for short tails')
a=p.parse_args()
rom=a.base.with_suffix('.gba').read_bytes()
symbols=subprocess.check_output(['readelf','-sW',str(a.base.with_suffix('.elf'))],text=True)
rows=[r.split() for r in symbols.splitlines()]
entry=next(r for r in rows if len(r)>=8 and r[-1]=='effects' and r[3]=='OBJECT')
address=int(entry[1],16);size=int(entry[2]);assert size%8==0
at=address-0x08000000;assert 0<=at<len(rom)
short={}
if a.stage66:
    manifest=json.loads(a.stage66.read_text())
    assert manifest['rate']==6144
    for clip in manifest['clips']:
        if 'effect_id' in clip and clip['guard_bytes']==672:
            assert clip['codec']=='pcm8'
            short[clip['effect_id']]=clip
checks=[]
for i in range(size//8):
    pointer,length=struct.unpack_from('<II',rom,at+i*8)
    offset=pointer-0x08000000
    required=1024
    clip=short.get(i)
    # Stage 66 is followed by replacements (e.g. gold and HQ item sounds).
    # Only trust shortened tails when the linked bytes match the 6 kHz master.
    if clip and length==clip['samples'] and hashlib.sha256(
            rom[offset:offset+clip['bytes']]).hexdigest()==clip['sha256']:
        required=672
    # Gold uses an 8 kHz DMA payload behind a 6144 Hz duration entry.
    physical=length
    if a.stage66 and i==26:
        gold=json.loads(a.stage66.with_name('audio134-report.json').read_text())[-1]
        assert gold['rate']==8000 and gold['source'].lower().endswith('gold.wav')
        physical=gold['samples']
        assert hashlib.sha256(rom[offset:offset+((physical+3)&~3)+1024]).hexdigest()==gold['asset_sha256']
        required=1024
    guard=rom[offset+physical:offset+physical+required]
    item=dict(id=i,address=f'0x{pointer:08x}',length=length,physical=physical,aligned4=pointer%4==0,required=required,guardBytes=len(guard),guardAllZero=len(guard)==required and not any(guard))
    assert 0<=offset<len(rom) and (length>0 or (i in (188,189) and i in short and short[i]['samples']==0)),item
    checks.append(item)
report=dict(romSha256=hashlib.sha256(rom).hexdigest(),effectsTable=f'0x{address:08x}',effects=len(checks),shortTails=sum(c["required"]==672 for c in checks),checks=checks,result='PASS' if all(c['aligned4'] and c['guardAllZero'] for c in checks) else 'FAIL')
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps({k:v for k,v in report.items() if k!='checks'}));assert report['result']=='PASS'
