"""Test sparse actor decoding and packed masking against direct pixel references."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / 'game-source/src'
source = (src / 'gba_mode0.c').read_text()
masking = source[source.index('static __attribute__((noinline)) unsigned actor_depth_row('):
                 source.index('/* Update new occupied tiles')]
masking += source[source.index('static UI_FN int actor_column_clear('):
                  source.index('static unsigned load_town_frame(')]
program = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "render_coords.h"
#include "actor_frames.h"
#define PERF_COARSE_MASK 0
#define UI_FN
#define lighting_actor(...) ((void)0)
enum { WORLD_TILES=651 };
static unsigned fast;
static int cam_x,cam_y;
static int16_t ring_x[651],ring_y[651];
static uint16_t depth_max[651];
static uint8_t town_depth[651][64] __attribute__((aligned(4)));
static uint32_t seed=12345678;
static uint32_t number(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
''' + masking + r'''
static void decode(unsigned iteration){
 uint32_t clip[7+512]={0x32525053,1,0,16},decoded[512],expected[512]={0};
 uint32_t masks[2]={~0u,~0u},original[2];
 unsigned n=0;
 for(unsigned tile=0;tile<64;tile++)if(iteration==1||(iteration>1&&(number()&1))){
  clip[5+tile/32]|=1u<<(tile%32);
  for(unsigned j=0;j<8;j++)clip[7+n++]=expected[tile*8+j]=number();
 }
 clip[4]=n*4;clip[2]=28+clip[4];
 const uint8_t *data=(const uint8_t*)clip;
 assert(actor_frame_tiles(data,0,original));
 assert(actor_frame_with_tiles(data,0,decoded,2048,0,0,0,masks)==2048);
 assert(!memcmp(original,masks,sizeof masks)&&!memcmp(masks,clip+5,sizeof masks));
 assert(!memcmp(decoded,expected,sizeof expected));
 /* A bad payload length must leave both masks and output pixels untouched. */
 clip[4]^=32;masks[0]=123;masks[1]=456;
 assert(!actor_frame_with_tiles(data,0,decoded,2048,0,0,0,masks));
 assert(masks[0]==123&&masks[1]==456&&!memcmp(decoded,expected,sizeof expected));
}
static void decode_pairs(unsigned iteration){
 uint32_t clip[7+16+512]={0x34525053,1,0,16},decoded[512],expected[512]={0};
 uint32_t masks[2],original[2];
 uint8_t *flags=(uint8_t*)(clip+7);
 unsigned count=0;
 for(unsigned tile=0;tile<64;tile++){
  unsigned bits=iteration==0?0:iteration==1?15:number()&15;
  if(!bits)continue;
  clip[5+tile/32]|=1u<<(tile%32);
  flags[count++]=(uint8_t)bits;
 }
 unsigned n=(count+3)/4,j=0;
 for(unsigned tile=0;tile<64;tile++)if((clip[5+tile/32]>>(tile%32))&1){
  unsigned bits=flags[j++];
  for(unsigned row=0;row<8;row++)if(bits&(1u<<(row/2)))
   clip[7+n++]=expected[tile*8+row]=number();
 }
 clip[4]=n*4;clip[2]=28+clip[4];
 const uint8_t *data=(const uint8_t*)clip;
 memset(decoded,0xff,sizeof decoded);
 assert(actor_frame_tiles(data,0,original));
 assert(actor_frame_with_tiles(data,0,decoded,2048,0,0,0,masks)==2048);
 assert(!memcmp(original,masks,sizeof masks)&&!memcmp(masks,clip+5,sizeof masks));
 assert(!memcmp(decoded,expected,sizeof expected));
 assert(!actor_frame_tiles(data,1,original));
 assert(!actor_frame_with_tiles(data,0,decoded,2047,0,0,0,masks));
 if(count&&(iteration&1))flags[0]|=0x10;else clip[2]--;
 masks[0]=123;masks[1]=456;
 assert(!actor_frame_tiles(data,0,original));
 assert(!actor_frame_with_tiles(data,0,decoded,2048,0,0,0,masks));
 assert(masks[0]==123&&masks[1]==456&&!memcmp(decoded,expected,sizeof expected));
}
static void mask(unsigned n){
 int left=(int)(number()%2048)-500,top=(int)(number()%2048)-500;
 if(n&2)left&=~7;
 int foot=top+(int)(number()%255);
 cam_x=left+((int)(number()%264)-248);cam_y=top+((int)(number()%184)-168);
 for(int ty=top>>3;ty<=((top+7)>>3);ty++)for(int tx=left>>3;tx<=((left+7)>>3);tx++){
  unsigned id=render_slot(tx,ty);ring_x[id]=tx;ring_y[id]=ty;depth_max[id]=0;
  if(!(number()&7))ring_x[id]=RING_INVALID;
  for(unsigned i=0;i<64;i++){
   unsigned depth=town_depth[id][i]=(uint8_t)(number()&((n&4)?255:31));
   if(depth&&ty*8+(int)depth>depth_max[id])depth_max[id]=ty*8+depth;
  }
 }
 uint32_t rows[8],expected[8],any=0;unsigned hidden=0,removed=0,hero=n&1;
 for(int y=0;y<8;y++){
  rows[y]=expected[y]=number();
  for(int x=0;x<8;x++){
   int px=left+x,py=top+y,tx=px>>3,ty=py>>3;
   if((unsigned)(px-cam_x)>=240||(unsigned)(py-cam_y)>=160)continue;
   unsigned id=render_slot(tx,ty),depth=town_depth[id][(py&7)*8+(px&7)],bits=15u<<(4*x);
   if(ring_x[id]==tx&&ring_y[id]==ty&&depth&&ty*8+(int)depth>foot&&(rows[y]&bits)){
    expected[y]&=~bits;removed++;
   }
  }
  any|=expected[y];
 }
 /* Include the real column-level rejection and tile occupancy update. */
 uint32_t frame[512]={0},tiles[2]={0};unsigned tile=n&63,bit=1u<<(tile&31),lost=0;
 tiles[tile>>5]=bit;memcpy(frame+tile*8,rows,sizeof rows);
 if(!(left&7)&&actor_column_clear(left,top,foot))fast++;
 actor_mask_and_light((uint8_t*)frame,tiles,&lost,0,left-(int)(tile&7)*8,
                      top-(int)(tile>>3)*8,foot,!hero,0,0);
 assert(tiles[tile>>5]==(any?bit:0)&&!tiles[1-(tile>>5)]);
 assert(!memcmp(frame+tile*8,expected,sizeof rows)&&lost==(hero?removed:!!removed));
 assert(actor_mask_tile(rows,left,top,foot,hero,&hidden)==any);
 assert(!memcmp(rows,expected,sizeof rows)&&hidden==(hero?removed:!!removed));
}
int main(void){
 for(unsigned n=0;n<4096;n++)decode(n);
 for(unsigned n=0;n<65536;n++)mask(n);
 for(unsigned n=0;n<4096;n++)decode_pairs(n);
 assert(fast>1000);printf("Aligned mask fast paths: %u. ",fast);
 puts("Actor tiles: 4096 SPR2 and 4096 SPR4 frames + 8192 corrupt records, 65536 packed mask cases PASS");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp)/'actor-tiles')
    subprocess.run(['cc','-std=c11','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
                    '-I',str(src),str(src/'actor_frames.c'),str(src/'lz.c'),'-x','c','-','-o',exe],
                   input=program,text=True,check=True)
    subprocess.run([exe],check=True)
