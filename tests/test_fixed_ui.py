"""Validate reserved font colors and lossless terrain index redirects."""
from pathlib import Path
import subprocess,tempfile,struct
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as td:
 p=Path(td)
 (p/'check.c').write_text('''#include <stdint.h>
#include <stdio.h>
#include <assert.h>
struct {unsigned area;} game;
static uint16_t base_palette[512],hw[512];
static unsigned watching;
static uint16_t *palette_address(unsigned address);
#define R16(a) (*palette_address(a))
#include "brightness.h"
#include "fixed_ui.h"
static uint16_t *palette_address(unsigned address){
 if(watching)for(unsigned j=0;j<8;j++)assert(hw[fixed_ui_slots[!!game.area][j]]==brightness_ui_color(fixed_ui_rgb[j]));
 return &hw[(address-0x05000000)/2];
}
int main(void){for(unsigned area=0;area<2;area++){
 game.area=area;
 for(unsigned i=0;i<256;i++)base_palette[i]=i;
 for(unsigned j=0;j<8;j++){unsigned slot=fixed_ui_slots[area][j];base_palette[slot]=base_palette[fixed_ui_remap[area][slot]];}
 for(unsigned level=1;level<=5;level++){
  for(unsigned i=0;i<256;i++)hw[i]=brightness_color(base_palette[i],level);
  fixed_ui_palette();
  watching=1;fixed_ui_canvas_palette();palette_address(0x05000000);watching=0;
  for(unsigned j=0;j<8;j++)assert(hw[fixed_ui_index(j)]==brightness_ui_color(fixed_ui_rgb[j]));
 }
 for(unsigned start=0;start<256;start+=64){uint8_t pixels[64];for(unsigned i=0;i<64;i++)pixels[i]=start+i;fixed_ui_terrain(pixels);for(unsigned i=0;i<64;i++){assert(base_palette[start+i]==base_palette[pixels[i]]);assert(fixed_ui_remap[area][pixels[i]]==pixels[i]);putchar(pixels[i]);}}
}return 0;}
''')
 subprocess.run(['cc','-O2','-I',str(root/'game-source/src'),str(p/'check.c'),'-o',str(p/'check')],check=True)
 maps=subprocess.check_output([str(p/'check')]);assert len(maps)==512
 # Full generation supplies these palettes; public asset-free CI still runs
 # the synthetic alias and fixed-color invariants above.
 for area,name in enumerate(('bg','town')):
  palette=root/'game-source/generated'/f'{name}_palette.bin'
  if palette.exists():
   rgb=struct.unpack('<256H',palette.read_bytes()[:512]);lut=maps[area*256:(area+1)*256]
   assert all(rgb[i]==rgb[lut[i]] for i in range(256)),name
print('Fixed font palette and lossless terrain redirects PASS')
