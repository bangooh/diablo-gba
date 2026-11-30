#!/usr/bin/env python3
"""Compare production RGB555 presets with LCD v2 and exercise save migration."""
from pathlib import Path
import subprocess,tempfile,struct,math
root=Path(__file__).resolve().parents[1];src=root/'game-source/src'
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 (d/'colors.c').write_text('#include <stdio.h>\n#include "brightness.h"\nint main(void){for(unsigned l=1;l<=5;l++)for(unsigned c=0;c<32768;c++){unsigned v=brightness_color(c,l);putchar(v&255);putchar(v>>8);}return 0;}')
 subprocess.run(['cc','-O2','-I',str(src),str(d/'colors.c'),'-o',str(d/'colors')],check=True)
 out=subprocess.check_output([str(d/'colors')]);pos=0
 for l,e in enumerate([1,.85,.70,.60,.50],1):
  curve=[round(31*(v/31)**e) for v in range(32)];gain=[10,10,12,15,18][l-1]
  for c in range(32768):
   rgb=[c&31,(c>>5)&31,(c>>10)&31];m=max(rgb)
   mapped=[min(31,((v*curve[m]+m//2)//m)*gain//10) if m else 0 for v in rgb]
   expected=mapped[0]|mapped[1]<<5|mapped[2]<<10
   assert struct.unpack_from('<H',out,pos)[0]==expected,(l,c);pos+=2
 # Extract actual save helpers; avoid importing unrelated platform declarations.
 s=(src/'options.h').read_text();a=s.index('enum { OPTIONS_DPAD_TAG');b=s.index('/* Rotate screen directions',a)
 code=s[a:b].replace('__attribute__((section(".text.ui"))) ','')
 (d/'save.c').write_text('#include <assert.h>\n'+code+'''int main(void){
 assert(options_brightness_unpack(0)==3);
 for(unsigned r=0;r<3;r++)for(unsigned m=0;m<2;m++){
 unsigned old=options_dpad_pack(r,m);assert(options_brightness_unpack(old)==3);
 for(unsigned l=1;l<=5;l++){
 unsigned v=options_display_pack(r,m,l);
 assert(options_dpad_valid(v));assert(options_brightness_unpack(v)==l);
 assert(options_dpad_unpack(v)==r);assert(options_map_unpack(v)==m);
 }}
 assert(options_brightness_unpack(0xffffffff)==3);
 return 0;}''')
 subprocess.run(['cc','-O2',str(d/'save.c'),'-o',str(d/'save')],check=True);subprocess.run([str(d/'save')],check=True)
text=(src/'ui_panels.inc').read_text();assert text.count('"Brightness"')==2 and '"Gamma"' not in text
assert 'brightness_level=3' in (src/'gba_mode0.c').read_text()
print('PASS: 163840 RGB555 preset comparisons; 30 save combinations; legacy default 3; both menu paths.')

assert 'i==2?"/5"' in (root / "game-source/src/ui_panels.inc").read_text()

# Exhaustive fixed R2/G1 mapping, before hardware lighting.
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 (d/'ui.c').write_text('#include <stdio.h>\n#include "brightness.h"\nint main(void){for(unsigned c=0;c<32768;c++){unsigned v=brightness_ui_color(c);putchar(v&255);putchar(v>>8);}return 0;}')
 subprocess.run(['cc','-O2','-I',str(src),str(d/'ui.c'),'-o',str(d/'ui')],check=True)
 actual=struct.unpack('<32768H',subprocess.check_output([str(d/'ui')]))
 for c,v in enumerate(actual):
  channels=[(c>>s)&31 for s in (0,5,10)];m=max(channels)
  lift=round(31*(m/31)**.70) if m else 0
  expected=sum((min(31,((x*lift+m//2)//m)*12//10) if m else 0)<<s for x,s in zip(channels,(0,5,10)))
  assert v==expected,(c,v,expected)
print('PASS: 32768 fixed UI R2/G1 colors')
