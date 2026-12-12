"""Exact lightning presentation equivalence, including signed truncation."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
program = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define THUMB_FN
#define UI_FN
#include "lightning_trail.h"

static uint32_t rng=0x09791212;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static unsigned long cases;
static void check(int vx,int vy){
 for(unsigned count=1;count<=4;count++){
  int actual[6][2];for(unsigned i=0;i<6;i++)actual[i][0]=actual[i][1]=0x76543210;
  lightning_trail_offsets(vx,vy,count,actual+1);
  int dx=(vx-vy)*16,dy=(vx+vy)*8;
  int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy,norm=ax>ay?ax:ay;if(!norm)norm=1;
  for(unsigned n=0;n<count;n++){
   assert(actual[n+1][0]==dx*(int)(n*10)/norm);
   assert(actual[n+1][1]==dy*(int)(n*10)/norm);
  }
  for(unsigned i=0;i<6;i++)if(!i||i>count)
   assert(actual[i][0]==0x76543210&&actual[i][1]==0x76543210);
  cases++;
 }
}
int main(void){
 /* A speed-32 bolt has |vx| and |vy| <= 8192*sqrt(5)/32 < 573.
  * Exhaust the enclosing integer square, beyond actual generated directions. */
 for(int vx=-573;vx<=573;vx++)for(int vy=-573;vy<=573;vy++)check(vx,vy);
 /* Also generate every in-map source/target displacement with production
  * integer normalization, including the fallback direction's unit vectors. */
 for(int x=-79;x<=79;x++)for(int y=-79;y<=79;y++)if(x||y){
  int sx=(x-y)*16,sy=(x+y)*8;unsigned r=1;
  while(r*r<(unsigned)(sx*sx+sy*sy))r++;
  check(x*8192/(int)r,y*8192/(int)r);
 }
 /* Stored int16 limits and randomized values cover malformed/imported input
  * too. Every intermediate expression stays within signed 32-bit range. */
 int edge[]={-32768,-32767,-1,0,1,32766,32767};
 for(unsigned i=0;i<7;i++)for(unsigned j=0;j<7;j++)check(edge[i],edge[j]);
 for(unsigned i=0;i<100000;i++)check((int16_t)next(),(int16_t)next());
 printf("PASS: %lu exact lightning offset cases\n",cases);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path / 'check.c').write_text(program)
    subprocess.run(['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-I', str(root / 'game-source/src'), str(path / 'check.c'),
                    '-o', str(path / 'check')], check=True)
    subprocess.run([str(path / 'check')], check=True)
