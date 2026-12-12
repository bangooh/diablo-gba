"""Check production stable index ordering and OAM output against the old renderer."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'game-source/src/gba_mode0.c').read_text()


def braced_block(start):
    opening = source.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


ordering = braced_block(source.index('THUMB_FN static __attribute__((noinline)) void object_order_indices('))
obj_type = re.search(r'typedef struct \{[^\n]+\} Obj;', source).group()
# Compile the actual final packing loop as well as the extracted sort helper.
# A change to how the renderer consumes order[] must be covered by this test.
draw = source.index('static void draw(unsigned frame)')
packing = braced_block(source.index('for(int i=0;i<object_count;i++){', draw))
assert 'objects[object_order[i]]' in packing

program = r'''
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define THUMB_FN
#define UI_FN
''' + obj_type + '\n' + ordering + r'''
enum { TOWN_ACTOR_OAM=64 };
static uint32_t rng=0x0bad0979u;
static uint32_t random_word(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void pack_actual(Obj *objects,int object_count,unsigned area,uint16_t *oam,uint8_t *object_order){
 struct {unsigned area;} game={area};
''' + packing + r'''
}
static void check(unsigned count,unsigned pattern,unsigned area){
 Obj input[84],reference[84],original[84];
 uint8_t guarded[86];memset(guarded,0xcd,sizeof guarded);
 uint8_t *order=guarded+1;
 uint16_t actual[512],expected[512];
 for(unsigned i=0;i<84;i++){
  int depth=(int16_t)random_word();
  if(pattern==0)depth=(int)i;                  /* worst-case old shifts */
  if(pattern==1)depth=-(int)i;                 /* already sorted */
  if(pattern==2)depth=11;                      /* all equal: stable ties */
  if(pattern==3)depth=(int)(random_word()%5)-2; /* frequent ties */
  if(pattern==4)depth=i&1?32767:-32768;        /* signed extremes */
  if(pattern==5)depth=i%3?180-(int)i:-10000;   /* actors/effects/corpses */
  input[i]=(Obj){(uint16_t)random_word(),(uint16_t)random_word(),(int16_t)random_word(),(int16_t)depth};
 }
 memcpy(reference,input,sizeof input);memcpy(original,input,sizeof input);
 object_order_indices(input,count,order);
 assert(guarded[0]==0xcd);
 for(unsigned i=count+1;i<sizeof guarded;i++)assert(guarded[i]==0xcd);
 assert(!memcmp(input,original,sizeof input));
 /* Independent reference: exact former production stable insertion sort. */
 for(unsigned i=1;i<count;i++){
  Obj value=reference[i];unsigned j=i;
  while(j&&reference[j-1].depth<value.depth){reference[j]=reference[j-1];j--;}
  reference[j]=value;
 }
 uint8_t seen[84]={0};
 for(unsigned i=0;i<count;i++){
  assert(order[i]<count&&!seen[order[i]]++);
  assert(!memcmp(&input[order[i]],&reference[i],sizeof(Obj)));
  if(i&&input[order[i-1]].depth==input[order[i]].depth)assert(order[i-1]<order[i]);
 }
 for(unsigned i=0;i<512;i++)actual[i]=expected[i]=(uint16_t)random_word();
 pack_actual(input,(int)count,area,actual,order);
 for(unsigned i=0;i<count;i++){
  const Obj *o=&reference[i];unsigned n=i+(area?64:42);
  expected[n*4]=(uint16_t)((o->y&255)|(o->x_pal_shape&0xe000));
  expected[n*4+1]=(uint16_t)((o->x_pal_shape&511)|(o->tile_size&0xc000));
  expected[n*4+2]=(uint16_t)((o->tile_size&1023)|(2<<10)|(((o->x_pal_shape>>9)&15)<<12));
  expected[n*4+3]=0;
 }
 assert(!memcmp(actual,expected,sizeof actual));
}
int main(void){
 unsigned checks=0;
 for(unsigned area=0;area<2;area++){
  unsigned max=area?40:84;
  for(unsigned count=0;count<=max;count++)for(unsigned pattern=0;pattern<7;pattern++){
   check(count,pattern,area);checks++;
  }
  for(unsigned i=0;i<10000;i++){check(random_word()%(max+1),6,area);checks++;}
 }
 printf("Object ordering: %u exact OAM comparisons PASS\n",checks);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as td:
    directory = Path(td)
    (directory / 'check.c').write_text(program)
    subprocess.run(['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    str(directory / 'check.c'), '-o', str(directory / 'check')], check=True)
    subprocess.run([str(directory / 'check')], check=True)
