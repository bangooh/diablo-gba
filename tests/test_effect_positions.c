/* Extracted production draw functions, pure presentation-query stubs, and a
 * complete ordered log of atlas requests and sprite commands. This tests the
 * transformation; it does not replace full ROM/pixel or stack validation. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "coop.h"
#include "hazards.h"
#define UI_FN
#define THUMB_FN
#include "lightning_trail.h"
Game game;QuestProgress quest_progress;
unsigned coop_active,coop_id,coop_members,dungeon_level;
CoopPlayer coop_players[4];
Arrow game_arrows[MAX_ARROWS];SpellBolt game_spell_bolts[MAX_SPELL_BOLTS];SpellCast game_spell_casts[MAX_SPELL_CASTS];
static struct {int x,y;} motion[1],coop_motion[4];
static int cam_x,cam_y;
#include "projectile_view.inc"
#include "test_bolt_world.inc"
enum {EFFECT_TILE_SLOTS=48,EFFECT_TILE_NONE=1024};
typedef struct {uint16_t keys[48],tiles[48];unsigned count;} EffectPlan;
static unsigned queries[3];
static struct {int x,y;unsigned spell,key;} views[SPELL_EFFECT_VIEWS];
static unsigned shields[4],portals[4],effect_active;
static int portal_xy[4][2];
static uint8_t spell_effect_class[37];
static struct {int v[8];} log_entries[2048],old_entries[2048];
static unsigned log_count;
static void record(int t,int a,int b,int c,int d,int e,int f,int g){assert(log_count<2048);log_entries[log_count++]=(typeof(log_entries[0])){{t,a,b,c,d,e,f,g}};}
static unsigned spell_image(unsigned cls,unsigned frame){return (cls<<8)|((frame/3)%(1+cls%31)+1);}
static unsigned spell_art_class(unsigned spell,int vx,int vy){if(spell>36)return spell==MONSTER_MISSILE_ACID?6:spell==MONSTER_MISSILE_FLAME?4:0;if(spell!=SPELL_ELEMENTAL)return spell_effect_class[spell];int x=(vx>0)-(vx<0),y=(vy>0)-(vy<0);unsigned d=y>0?(x>0?0:x<0?2:1):y<0?(x>0?6:x<0?4:5):x<0?3:7;return 14+d;}
static void effect_plan_add(EffectPlan *p,unsigned key){record(1,key,0,0,0,0,0,0);if(!key)return;for(unsigned i=0;i<p->count;i++)if(p->keys[i]==key)return;if(p->count<(game.area?10:48))p->keys[p->count++]=key;}
static void effect_plan_spell(EffectPlan *p,unsigned key){record(2,key,0,0,0,0,0,0);effect_plan_add(p,key);}
static void effect_plan_commit(EffectPlan *p){record(3,p->count,0,0,0,0,0,0);for(unsigned i=0;i<p->count;i++){p->tiles[i]=i*4;record(4,p->keys[i],p->tiles[i],0,0,0,0,0);}}
static unsigned effect_plan_tile(const EffectPlan *p,unsigned key){for(unsigned i=0;i<p->count;i++)if(p->keys[i]==key)return p->tiles[i];return EFFECT_TILE_NONE;}
static void add_spell_obj(int wx,int wy,unsigned tile,unsigned cls){record(5,wx,wy,tile,cls,0,0,0);}
static void add_obj(int x,int y,int depth,int tile,int pal,int shape,int size){record(6,x,y,depth,tile,pal,shape,size);}
static void draw_spell_image(const EffectPlan *p,int wx,int wy,unsigned key){record(7,wx,wy,key,effect_plan_tile(p,key),0,0,0);}
static unsigned persistent_image(unsigned index,unsigned spell,unsigned frame){queries[2]++;(void)spell;(void)frame;return views[index].key;}
unsigned game_spell_effects_active(void){return effect_active;}
/* The mock views may populate any slot. The real pool's upper bound is
 * compared with a full scan in test_effect_limit.py. */
unsigned game_spell_effect_view_limit(void){return effect_active?SPELL_EFFECT_VIEWS:0;}
unsigned game_spell_effect_view_phase(unsigned i,unsigned phase,int *wx,int *wy){queries[0]++;*wx=views[i].x+(int)phase;*wy=views[i].y-(int)phase;return views[i].spell;}
int game_spell_shielded(unsigned i){return shields[i];}
int game_spell_portal_at(const Game *g,unsigned i,int *x,int *y){(void)g;*x=portal_xy[i][0];*y=portal_xy[i][1];return portals[i];}
#include "test_draw_old.inc"
#include "test_draw_new.inc"
static uint32_t rng=173;
static unsigned rnd(unsigned n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
static unsigned samples,queries_old,queries_new;
static void compare(unsigned frame){
 unsigned h=0;for(unsigned i=0;i<3;i++)queries[i]=0;
 log_count=0;draw_old(frame);unsigned n=log_count;memcpy(old_entries,log_entries,n*sizeof log_entries[0]);for(unsigned i=0;i<3;i++)h+=queries[i];queries_old+=h;
 for(unsigned i=0;i<3;i++)queries[i]=0;
 log_count=0;draw_new(frame);if(n!=log_count||memcmp(old_entries,log_entries,n*sizeof log_entries[0])){fprintf(stderr,"mismatch sample %u frame %u old %u new %u\n",samples,frame,n,log_count);assert(0);}
 for(unsigned i=0;i<3;i++)queries_new+=queries[i];samples++;
}
int main(void){
 static const int boundsx[]={-33,-32,-31,0,239,271,272,273},boundsy[]={-17,-16,-15,0,159,207,208,209};
 static const unsigned spells[]={0,SPELL_FIREBOLT,SPELL_FIREWALL,SPELL_CHAIN,SPELL_LIGHTNING,SPELL_ELEMENTAL,SPELL_NOVA,SPELL_INFERNO,SPELL_GOLEM,SPELL_FLASH,SPELL_APOCALYPSE,SPELL_GUARDIAN};
 for(unsigned i=0;i<37;i++)spell_effect_class[i]=(i*7)%220;
 for(unsigned sample=0;sample<30000;sample++){
  memset(&game,0,sizeof game);memset(&quest_progress,0,sizeof quest_progress);memset(game_arrows,0,sizeof game_arrows);memset(game_spell_bolts,0,sizeof game_spell_bolts);memset(game_spell_casts,0,sizeof game_spell_casts);
  game.area=sample%5==0;game.paused=sample%7==0;game.hp=sample%13==0?0:100;coop_active=sample&1;coop_id=rnd(4);coop_members=rnd(16);projectile_phase=sample%3;dungeon_level=sample%11==0?15:sample%9==0?REGION_VILE:13;
  quest_progress.stage[15]=sample%4;quest_progress.state[15]=sample%4;game.props[0]=(Prop){.kind=PROP_VILE_ENTRY,.x=rnd(80),.y=rnd(80)};
  cam_x=(int)rnd(6000)-2000;cam_y=(int)rnd(6000)-2000;effect_active=sample%11!=0;
  motion[0].x=(cam_x+120)*256;motion[0].y=(cam_y+84)*256;
  for(unsigned i=0;i<4;i++){shields[i]=rnd(2);portals[i]=rnd(2);portal_xy[i][0]=rnd(80);portal_xy[i][1]=rnd(80);coop_players[i].hero.hp=rnd(2)*100;coop_motion[i].x=motion[0].x+i*100;coop_motion[i].y=motion[0].y-i*200;}
  for(unsigned i=0;i<8;i++)game_spell_casts[i]=(SpellCast){.spell=spells[1+rnd(11)],.count=sample%17==0?0:2,.ticks=rnd(101)};
  for(unsigned i=0;i<MAX_ARROWS;i++)game_arrows[i]=(Arrow){.x=(int)rnd(65536)-32768,.y=(int)rnd(65536)-32768,.vx=(int)rnd(65536)-32768,.vy=(int)rnd(65536)-32768,.life=sample%19==0?0:1,.owner=rnd(2)?HOSTILE_TRAP_OWNER:0,.reserved=rnd(2)?GAME_TRAP_LIGHTNING:0,.direction=rnd(256),.fire=spells[rnd(12)],.lightning=rnd(2)};
  for(unsigned i=0;i<MAX_SPELL_BOLTS;i++)game_spell_bolts[i]=(SpellBolt){.x=(int)rnd(65536)-32768,.y=(int)rnd(65536)-32768,.vx=(int)rnd(65536)-32768,.vy=(int)rnd(65536)-32768,.cast=sample%23==0?0:1+rnd(8)};
  for(unsigned i=0;i<SPELL_EFFECT_VIEWS;i++){
   views[i].x=cam_x+boundsx[(sample+i)%8];views[i].y=cam_y+boundsy[(sample/8+i)%8];views[i].spell=spells[rnd(12)];views[i].key=(rnd(221)<<8)|(1+rnd(31));
  }
  /* Bring one real projected arrow/bolt exactly to each culling boundary.
   * Other random samples include negative world coordinates and int16 ends. */
  if(sample%3==0){int wx,wy;projectile_world(&game_arrows[0],(game_arrows[0].direction&64)?game_arrows[0].fire:0,&wx,&wy);cam_x=wx-boundsx[(sample/3)%8];cam_y=wy-boundsy[(sample/24)%8];}
  else if(sample%3==1&&game_spell_bolts[0].cast){int wx,wy;game_spell_bolt_world(0,projectile_phase,&wx,&wy);cam_x=wx-boundsx[(sample/3)%8];cam_y=wy-boundsy[(sample/24)%8];}
  compare(sample*7);
 }
 /* Every culling boundary pair across all interpolation/paused/co-op states. */
 memset(&game,0,sizeof game);game.hp=100;memset(game_arrows,0,sizeof game_arrows);memset(game_spell_bolts,0,sizeof game_spell_bolts);memset(game_spell_casts,0,sizeof game_spell_casts);memset(portals,0,sizeof portals);memset(shields,0,sizeof shields);dungeon_level=1;cam_x=1000;cam_y=600;effect_active=1;
 for(unsigned p=0;p<3;p++)for(unsigned flags=0;flags<4;flags++)for(unsigned x=0;x<8;x++)for(unsigned y=0;y<8;y++)for(unsigned sp=0;sp<12;sp++){
  projectile_phase=p;coop_active=flags&1;game.paused=flags>>1;
  for(unsigned i=0;i<SPELL_EFFECT_VIEWS;i++){views[i].x=cam_x+boundsx[x];views[i].y=cam_y+boundsy[y];views[i].spell=spells[sp];views[i].key=((i%221)<<8)|(i%31+1);}
  compare(p+sp*3);
 }
 assert(queries_new<queries_old);printf("Effect position cache: %u snapshots; identical ordered atlas/sprite commands. Persistent view/pose queries %u -> %u.\n",samples,queries_old,queries_new);
}
