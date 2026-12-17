"""Run against a generated game-source. Use actual C branches with fixture terrain and equipment."""
import subprocess, sys, tempfile
from pathlib import Path
src=Path(sys.argv[1]).resolve()/'src'
def read(file):return (src/file).read_text()
def section(file,start,end):
 s=read(file);i=s.index(start);return s[i:s.index(end,i)]
def func(file,signature):
 s=read(file);i=s.index(signature);depth=0
 for j in range(s.index('{',i),len(s)):
  depth+=(s[j]=='{')-(s[j]=='}')
  if depth==0:return s[i:j+1]+'\n'
 raise ValueError(signature)
code='''
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "game.h"
#include "prop_archive.h"
#define WORLD_THEME_LIMIT 64
#define GEN_WORK()
unsigned dungeon_level,coop_active,coop_campaign_active;
int room_x=-1;
uint32_t campaign_seed;
ItemEffects item_effects;
HeroProgress hero_progress;
static Inventory bag;
Inventory *game_inventory(void){return &bag;}
int item_unidentified(const Item *it){return it->flags;}
unsigned item_power_count(const Item *it){return 1;}
ItemPower item_power_at(const Item *it,unsigned i){return (ItemPower){13,16,16};}
int item_power_value(const Item *it,unsigned i){return 16;}
static unsigned snd;
void game_hazard_sound(unsigned t){snd=t;}
int game_max_hp(void){return 100;}
static int stats[4];
static void shrine_stat(Game *g,unsigned s,int d){stats[s]+=d;}
int game_room_candidate_at(int x,int y){return x<10?0:1;}
int game_wall_trap_protected(int x,int y){return y<9;}
static unsigned theme_native_flags(int x,int y){return 0;}
'''
code+=func('dungeon.c','static uint32_t rnd(')
code+=section('theme_rooms.inc','typedef struct {uint8_t room','enum { THEME_SCRATCH')
code+='static ThemeScratch scratch,*theme_scratch=&scratch;\n'
for name in ('int theme_room','int theme_reserved','int theme_prop_at','int theme_occupied','int theme_floor','void theme_reachable','void theme_add','int theme_commit'):
 code+=func('theme_rooms.inc','static '+name+'(')
code+=read('environment_remaining_generation.inc')
code+=func('items.c','uint32_t item_seed(')+func('objects.c','static uint32_t random_n(')
code+=section('environment_objects.inc','static int environment_is_shrine','static const char *fountain_name')
code+=func('environment_objects.inc','unsigned game_shrine_type(')
code+=func('item_effects.inc','void game_restore_mana(')
code+=section('fountain_objects.inc','enum { ENV_NOTICE_BLOOD','static const char *fountain_name')
code+=section('fountain_objects.inc','static unsigned pool_duration',' case PROP_BOOKSTAND:')+'default:return 0;}return 1;}\n'
code+='static int tk(Game*g,int i){return '+section('spells.c','game_prop_is_door(g->props[i].kind)||(!g->props[i].state','){\n   int dx=g->props[i].x')+';}\n'
code+='''
int main(){
 Game world={0},*g=&world;Prop*p=g->props;
 memset(g->map,1,sizeof g->map);g->x=20;g->y=20;g->down_x=g->down_y=40;
 scratch.held[0]=1;
 for(dungeon_level=13;dungeon_level<=16;dungeon_level++){
  int hist[3]={0};
  for(unsigned seed=1;seed<=256;seed++){
   memset(g->props,0,sizeof g->props);
   unsigned n=remaining_population(g,62,seed);assert(n<=2);
   assert(dungeon_level==16?n==0:n>=1);hist[n]++;
   for(unsigned i=0;i<n;i++){
    Prop q=p[i];assert(q.kind==PROP_CAULDRON&&q.x>10&&q.y>9);
    assert(q.x!=g->x||q.y!=g->y);assert(q.x!=40||q.y!=40);
   }
  }
  printf("floor %u: none=%d one=%d two=%d\\n",dungeon_level,hist[0],hist[1],hist[2]);
 }
 memset(&bag,255,sizeof bag);
 int expect[]={2004,2535,3207,4057};
 for(unsigned i=1;i<=4;i++)assert(pool_duration(i)==expect[i-1]);
 bag.items[0]=(Item){.kind=0,.pos=BAG_CELLS};item_effects.usable=1;
 assert(pool_duration(1)==2254);bag.items[0].flags=1;assert(pool_duration(1)==2004);
 for(unsigned kind=60;kind<=80;kind++){
  *p=(Prop){22,23,kind,0};
  assert(!!tk(g,0)==(kind<=67||kind>=79));p->state=1;assert(!tk(g,0));
  for(int x=0;x<80;x++)for(int y=0;y<80;y++)for(int t=0;t<16;t++){
   Prop q={x,y,kind,t},r=game_prop_archive_unpack(game_prop_archive_pack(&q));
   assert(!memcmp(&q,&r,sizeof q));
  }
 }
 *p=(Prop){22,23,64,0};g->hp=g->mana=98;g->max_mana=100;
 for(;p->kind<=65;p->kind++)for(int i=0;i<3;i++){snd=0;assert(fountain_use(g,0,1)&&snd==2&&!p->state);}
 assert(g->hp==100&&g->mana==100);
 dungeon_level=13;assert(fountain_use(g,0,1)&&p->state&&hero_progress.infra_ticks==4057);
 for(int i=1;i<=10000;i++){
  *p=(Prop){22,23,67,0};assert(fountain_use(g,0,i)&&p->state);
  int a=0,b=0;for(int j=0;j<4;j++){a+=stats[j]==1;b+=stats[j]==-1;stats[j]=0;}assert(a==1&&b==1);
 }
 for(coop_active=0;coop_active<2;coop_active++)for(int k=0;k<3;k++){
  p->kind=k==0?60:k==1?79:80;dungeon_level=k==0?3:k==1?7:14;int cnt[26]={0};
  for(campaign_seed=1;campaign_seed<=100000;campaign_seed++){
   unsigned type=game_shrine_type(g,0);assert(type<26);cnt[type]++;
  }
  for(int j=0;j<26;j++)assert(!!cnt[j]==((coop_active?(j!=2&&j!=3&&j!=8):(j!=18&&j!=25))&&!(k&&j==8)&&!(k==2&&j==7)));
 }
 puts("PASS: 1024 synthetic floors, 2150400 prop round trips, 600000 shrine rolls, TK filter, pool duration, 10000 Tears rolls");
}
'''
with tempfile.TemporaryDirectory() as t:
 out=Path(t)/'test'
 subprocess.run(['gcc','-DGRAPHICS_ASSETS','-O2','-Wno-attributes','-I',src,'-x','c','-','-o',out],input=code.encode(),check=True)
 subprocess.run([out],check=True)
