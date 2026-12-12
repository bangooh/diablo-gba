"""Check cached door visibility against the original per-actor graph query."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / 'game-source/src'
# Compile the real graph, the flood fallback and their invalidation paths.
def renderer(name):
    return (src / name).read_text().replace('__attribute__((target("thumb"),minsize))', '')

code = r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define UI_FN
#define THUMB_FN
enum { GAME_ROOMS_LIVE_OFFSET=0, GAME_ROOMS_LIVE_BYTES=6400, MAX_PROPS=64, MAX_ENEMIES=112 };
typedef struct {uint8_t x,y;} Enemy;
typedef struct {uint8_t x,y,kind,state;} Prop;
static struct {unsigned area,x,y; Enemy enemies[MAX_ENEMIES]; Prop props[MAX_PROPS]; uint8_t map[80][80];} game;
static uint8_t town_map[6400+2368], PROP_LOOKUP[6400];
static uint32_t load_buffer[4672];
static const uint8_t *raw_base[4];
static unsigned door_graph_state,closed_door_cull_valid;
static unsigned game_prop_is_door(unsigned k){return k==1;}
''' + renderer('closed_door_monsters.inc') + '\n' + renderer('door_graph.inc') + r'''
static uint32_t rng=0x0979;
static unsigned pick(unsigned n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
static unsigned checks,blocked;
static void verify(unsigned i){
 const Enemy *e=&game.enemies[i];
 unsigned expected=0;
 if(!game.area&&closed_door_cull_enabled){
  if(door_graph_state!=1)expected=closed_door_fallback_hidden(i);
  else{
   unsigned to=door_graph_at(e->x,e->y);
   expected=door_graph_origin&&to&&!closed_door_bit(DG_CLOSED,to)&&!closed_door_tile(e->y*80+e->x);
  }
 }
 for(unsigned pass=0;pass<2;pass++){
  assert(closed_door_monster_hidden(i)==expected);checks++;blocked+=expected;
 }
}
int main(void){
 for(unsigned level=0;level<48;level++){
  /* Alternating full walls and doors. A checkerboard forces the >255
   * components fallback, then the next level must discard old cache hits. */
  unsigned fallback=level%8==7;
  memset(PROP_LOOKUP,0,sizeof PROP_LOOKUP);memset(game.props,0,sizeof game.props);
  for(unsigned y=0;y<80;y++)for(unsigned x=0;x<80;x++)
   game.map[y][x]=fallback?((x+y)&1):(x!=20&&x!=40&&x!=60);
  if(!fallback)for(unsigned p=0;p<3;p++){
   unsigned x=20*(p+1),y=pick(80);
   game.map[y][x]=1;game.props[p]=(Prop){x,y,1,0};PROP_LOOKUP[y*80+x]=p+1;
  }
  door_graph_state=0;game.area=0;closed_door_cull_enabled=1;game.x=1;game.y=0;
  closed_door_prepare();assert(door_graph_state==(fallback?2:1));
  game.enemies[0]=(Enemy){0,0};game.enemies[64]=(Enemy){79,79};
  for(unsigned step=0;step<64;step++){
   if(!fallback&&step%3==0){game.props[pick(3)].state^=1;closed_door_cull_valid=0;}
   if(step%4==1){game.x=pick(80);game.y=pick(80);}
   closed_door_prepare();
   /* The same tile aliases across IDs and changed cells invalidate tags. */
   verify(0);verify(64);verify(0);
   for(unsigned i=1;i<MAX_ENEMIES;i++)if(i!=64){
    if(i<=3&&!fallback)game.enemies[i]=(Enemy){game.props[i-1].x,game.props[i-1].y};
    else if(step==0||!pick(4))game.enemies[i]=(Enemy){pick(80),pick(80)};
    verify(i);
   }
   if(!fallback){
    /* A cached unreachable door must still consult its live door state. */
    game.props[0].state^=1;verify(1);game.props[0].state^=1;
    game.enemies[4]=(Enemy){255,80};verify(4);
   }
   closed_door_cull_enabled=0;verify(0);closed_door_cull_enabled=1;
   game.area=1;verify(64);game.area=0;
  }
 }
 assert(blocked>0&&blocked<checks);
 printf("Door reach cache: %u comparisons, %u hidden, 48 maps including 6 flood fallbacks PASS\n",checks,blocked);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp)/'door-cache')
    subprocess.run(['cc','-std=c11','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
                    '-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
