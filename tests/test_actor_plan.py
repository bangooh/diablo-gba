"""Differential test for the visible actor plan and staged-tile counts."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / 'game-source/src'


def function(file, name):
    source = (src / file).read_text()
    start = source.index(name)
    return source[start:source.index('\n}', start)+2]


# Keep the actual draw loop, including the remote call, rejection order, slot
# limits and placement. Only pose selection and the frame/OAM backends are mocked.
draw = function('gba_mode0.c', 'static void draw(unsigned frame){')
dispatch = draw[draw.index('object_count=0;int sprite_slot=0;'):draw.index('draw_dormant_monsters(')]
dispatch = (dispatch[:dispatch.index('const uint8_t *base;int count,anim;')]
            + 'const uint8_t *base=&ids[i];int count=1,anim=0;\n'
            + dispatch[dispatch.index('unsigned bank=actor_plan[i]'):])


program = r'''
#include "actor_palette.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define THUMB_FN
#define UI_FN
#define DEATH_SPRITES 1
#define DEATH_SPRITE_STATE (&deaths)
enum { MAX_ENEMIES=112 };
typedef struct { int x,y,elapsed,total,dir; } Motion;
typedef struct { unsigned kind,alive,hidden; } Enemy;
typedef struct { Enemy enemies[MAX_ENEMIES]; int area,target,swing_target,attack_wait; } Game;
static Game game;
typedef struct {struct {int hp;} hero; int attack_wait,swing,target;} CoopPlayer;
static CoopPlayer coop_players[4];
static struct {unsigned actor;} focus;
static Motion motion[MAX_ENEMIES+1];
static unsigned coop_active,coop_id,infravision_frame,hero_render_variants[4];
static unsigned actor_palette_hw_actors,actor_palette_cpu_actors;
static ActorPaletteState actor_palettes;
static struct {unsigned count;} deaths;
static int cam_x,cam_y;
static uint8_t visible_actors[MAX_ENEMIES+1],visible_actor_count;
static unsigned game_enemy_hidden(const Game *g,int i){return g->enemies[i].hidden;}
static unsigned game_hero_class(void){return 2;}
static unsigned hero_palette_bank(unsigned cls){return cls*3;}
static unsigned monster_palette_bank(unsigned k,unsigned highlight){return (k+highlight*7)&15;}
static unsigned lighting_at(int x,int y){return ((x*17+y*3)&32)?3:0;}
static uint32_t prng=0x091279u;
static uint32_t next(void){prng^=prng<<13;prng^=prng>>17;prng^=prng<<5;return prng;}
''' + '\n'.join([
    function('dormant_monsters.inc','void visible_actors_collect('),
    function('actor_palette.inc','enum { ACTOR_NOT_VISIBLE'),
    function('actor_frames.h','unsigned actor_tile_count('),
]) + r'''
/* Trace every attempt, including actors rejected after image sharing or limits. */
static struct {int event[256][6],n,slots,objects,doors;} trace,reference;
static uint8_t ids[MAX_ENEMIES+1];
static int object_count,closed_door_skipped,actor_infra_tint;
static unsigned closed_door_monster_hidden(unsigned i){return (game.enemies[i].kind&7)==3;}
static void event(int a,int b,int c,int d,int e,int f){
 assert(trace.n<256);memcpy(trace.event[trace.n++],(int[]){a,b,c,d,e,f},6*sizeof(int));
}
static void coop_draw_remote(unsigned frame,int *slot){
 int count=coop_active?(int)((frame/32)%4):0;
 event(-1,*slot,object_count,count,0,0);*slot+=count;object_count+=count;
}
static int crowd_actor_frame(int *slot,const uint8_t *id,int dir,int anim,int count,
                             int x,int y,int foot,unsigned *bank,int monster,unsigned band){
 int i=(int)(id-ids);
 event(i,*slot,*bank,band,actor_infra_tint,monster);
 if(i&&game.enemies[i-1].kind%11==0)return -1; /* fully masked */
 if(i&&!game.area&&*slot>=2&&game.enemies[i-1].kind%2)return 1; /* shared */
 return *slot>=(game.area?13:11)?-1:(*slot)++;
}
static void add_obj(int x,int y,int z,int tile,int bank,int shape,int size){
 event(-2,x,y,z,tile,bank);
 if(x>=-64&&x<240&&y>=-80&&y<160)object_count++;
}
static void dispatch_actors(unsigned frame,const uint8_t *actor_plan,int old){
 memset(&trace,0,sizeof trace);closed_door_skipped=0;
 if(old){
  /* 8810db6 scanned every motion, inserting remote heroes at index one. */
  object_count=0;int sprite_slot=0;
  for(int i=0;i<MAX_ENEMIES+1;i++){
   if(i==1)coop_draw_remote(frame,&sprite_slot);
   if(game.area?sprite_slot>=13:object_count>=16)break;
   if(i&&game.enemies[i-1].alive!=1)continue;
   Motion *m=&motion[i];int wx=m->x>>8,wy=m->y>>8,x=wx-cam_x,y=wy-cam_y;
   if(x< -32||x>272||y<0||y>208)continue;
   if(i&&game_enemy_hidden(&game,i-1))continue;
   unsigned behind=i&&closed_door_monster_hidden(i-1);
   if(behind&&!infravision_frame){closed_door_skipped++;continue;}
   int target=game.attack_wait?game.swing_target:game.target;
   int lift=i||hero_render_variants[coop_active?coop_id:0]==27?63:60;
   unsigned bank=i?monster_palette_bank(game.enemies[i-1].kind,!coop_active&&i-1==target):
       hero_palette_bank(hero_render_variants[coop_active?coop_id:0]==27?3:game_hero_class());
   actor_infra_tint=i&&infravision_frame&&(behind||lighting_at(wx,wy-16));
   int slot=crowd_actor_frame(&sprite_slot,&ids[i],0,0,1,wx-32,wy-lift,wy,&bank,i,lighting_at(wx,wy-16));
   actor_infra_tint=0;
   if(slot>=0)add_obj(x-32,y-lift,wy,slot*64,bank,0,3);
  }
  trace.slots=sprite_slot;
 }else{
''' + dispatch + r'''
  trace.slots=sprite_slot;
 }
 trace.objects=object_count;trace.doors=closed_door_skipped;
}
int main(void){
 /* Give each player a different target and exercise attack/clear paths. */
 uint8_t check[MAX_ENEMIES+1]={0};coop_active=1;
 for(int j=0;j<4;j++){
  coop_players[j]=(CoopPlayer){{20},0,3-j,j};
  game.enemies[j].alive=1;
 }
 for(coop_id=0;coop_id<4;coop_id++){
  actor_palette_plan(check);assert(focus.actor==coop_id+1);
  coop_players[coop_id].attack_wait=1;
  actor_palette_plan(check);assert(focus.actor==4-coop_id);
  game.enemies[3-coop_id].alive=0;
  actor_palette_plan(check);assert(!focus.actor);
  game.enemies[3-coop_id].alive=1;
  coop_players[coop_id].hero.hp=0;
  actor_palette_plan(check);assert(!focus.actor);
 }
 memset(&game,0,sizeof(game));
 unsigned actors=0,dormant_targets=0,town_full=0,dungeon_full=0;
 for(unsigned iteration=0;iteration<8192;iteration++){
  cam_x=500+(int)(next()%500);cam_y=500+(int)(next()%500);
  game.area=(iteration&7)==0;coop_active=(iteration&8)!=0;coop_id=next()%4;
  infravision_frame=(iteration&16)!=0;deaths.count=(iteration&96)==96;
  game.target=(int)(next()%(MAX_ENEMIES+1))-1;game.swing_target=(int)(next()%(MAX_ENEMIES+1))-1;
  game.attack_wait=next()&1;hero_render_variants[coop_active?coop_id:0]=(next()&1)?27:0;
  for(unsigned i=0;i<=MAX_ENEMIES;i++){
   int x=(int)(next()%411)-90,y=(int)(next()%300)-40;
   if(i&&i<12){x=(int[]){-33,-32,272,273,0,1}[i%6];y=(int[]){0,208,-1,209}[i%4];}
   if(iteration%31<2){x=(i||iteration%31==0)?-33:0;y=0;} /* empty, then hero only */
   if(iteration%31==2){x=20+i;y=100;} /* force both budget limits */
   motion[i]=(Motion){(cam_x+x)*256+(int)(next()&255),(cam_y+y)*256+(int)(next()&255)};
   if(i)game.enemies[i-1]=(Enemy){next()%242,next()%3,!(next()&7)};
   if(i&&iteration%31==2)game.enemies[i-1]=(Enemy){1,1,0};
  }
  uint8_t plan[MAX_ENEMIES+1];memset(plan,0x80,sizeof plan);
  visible_actors_collect();
  for(unsigned b=0;b<16;b++)actor_palettes.current[b]=(uint8_t)(next()&31);
  ActorPaletteState old=actor_palettes;
  actor_palette_plan(plan);
  dispatch_actors(iteration,plan,1);reference=trace;
  dispatch_actors(iteration,plan,0);assert(!memcmp(&reference,&trace,sizeof trace));
  town_full+=game.area&&trace.slots==13;dungeon_full+=!game.area&&trace.objects==16;
  unsigned reserved=(1u<<3)|(1u<<5)|(1u<<15),dark=0;
  int target=game.attack_wait?game.swing_target:game.target;
  /* Old rendering used separate direct lookups in the active and dormant loops. */
  for(int i=0;i<=MAX_ENEMIES;i++){
   int wx=motion[i].x>>8,wy=motion[i].y>>8,x=wx-cam_x,y=wy-cam_y;
   if(x< -32||x>272||y<0||y>208){assert(plan[i]==0x80);continue;}
   if(i&&(!game.enemies[i-1].alive||game_enemy_hidden(&game,i-1))){assert(plan[i]==ACTOR_NOT_VISIBLE);continue;}
   unsigned bank=i?monster_palette_bank(game.enemies[i-1].kind,!coop_active&&i-1==target):
       hero_palette_bank(hero_render_variants[coop_active?coop_id:0]==27?3:game_hero_class());
   reserved|=1u<<bank;
   if(!(i&&infravision_frame)&&lighting_at(wx,wy-16))dark|=1u<<bank;
   if(i&&game.enemies[i-1].alive==2){
    if(!coop_active&&i-1==target)dormant_targets++;
    bank=monster_palette_bank(game.enemies[i-1].kind,0);
   }
   assert((plan[i]&15)==bank);assert((plan[i]>>4)==lighting_at(wx,wy-16));actors++;
  }
  if(coop_active||game.area||deaths.count)actor_palette_state_plan(&old,65535,0);
  else actor_palette_state_plan(&old,reserved,dark);
  assert(!memcmp(&old,&actor_palettes,sizeof old));
 }
 assert(dormant_targets>0&&town_full&&dungeon_full);
 printf("Actor dispatch: 8192 matches, %u town and %u dungeon budget hits PASS\n",town_full,dungeon_full);
 for(unsigned i=0;i<131072;i++){
  uint32_t b=i<65536?(i|(i<<16)):next();
  for(int j=0;j<2;j++){
   unsigned count=0;
   for(unsigned k=0;k<32;k++)count+=(b>>k)&1;
   assert(count==actor_tile_count(b));b&=~(b<<1);
  }
 }
 printf("Actor plans: 8192 frames, %u visible actors, %u dormant targets, 262144 tile/run counts PASS\n",actors,dormant_targets);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp)/'actor-plan')
    subprocess.run(['cc','-std=c11','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
                    '-I',str(src),'-x','c','-','-o',exe],input=program,text=True,check=True)
    subprocess.run([exe],check=True)
