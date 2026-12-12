/* Real spells.c tick and hashes; unrelated combat/co-op services are adversarial
 * deterministic stubs. The Python runner injects the real game_walkable body. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define __attribute__(x)
#include "spells.c"
unsigned coop_active,coop_turn,coop_members;
CoopPlayer coop_players[4]; HeroProgress hero_progress;
const uint8_t monster_undead[MONSTER_TYPES]={1};
static unsigned calls,hits,mutation;
uint8_t town_collision[1152];

#include "test_walkable_body.inc"
int game_walkable(const Game *g,int x,int y){calls++;return actual_walkable(g,x,y);}
int game_enemy_hidden(const Game *g,int i){return g->enemies[i].kind==7;}
int game_monster_blocks(const Game *g,int x,int y,int skip){for(int i=0;i<MAX_ENEMIES;i++)if(i!=skip&&g->enemies[i].alive==1&&g->enemies[i].x==x&&g->enemies[i].y==y)return 1;return 0;}
int coop_blocks(int x,int y,int skip){(void)x;(void)y;(void)skip;return 0;}
int game_monster_missile_target(const Game *g,int i){return g->enemies[i].alive==1&&g->enemies[i].kind!=6;}
unsigned game_effective_stat(unsigned stat){(void)stat;return 100;}
unsigned game_monster_level(unsigned kind){return kind;}
unsigned game_hero_class(void){return coop_turn%3;}
unsigned game_fallen_retreat(int i){(void)i;return 0;}
void game_item_drag_reset(void){}
void coop_capture(Game *g,unsigned p){coop_players[p].hero.hp=g->hp;coop_players[p].x=g->x;coop_players[p].y=g->y;}
void coop_select(Game *g,unsigned p){coop_turn=p;g->hp=coop_players[p].hero.hp;g->x=coop_players[p].x;g->y=coop_players[p].y;}
void game_damage_enemy(Game *g,int i,int damage){
 hits++;g->enemies[i].hp-=damage;if(g->enemies[i].hp<=0)g->enemies[i].alive=0;
 if(mutation==1)g->props[0].state^=1;
 if(mutation==2)g->map[10][11]^=1;
 /* Damage may also move/spawn actors; retain the preexisting hash invalidation. */
 if(mutation==3){g->enemies[(i+1)%MAX_ENEMIES]=(Enemy){.x=11,.y=10,.hp=300,.max_hp=300,.alive=1};g->enemies[i].x=13;}
}
void game_damage_enemy_element(Game *g,int i,int damage,unsigned element){(void)element;game_damage_enemy(g,i,damage);}
static uint32_t rng=1;
static unsigned rnd(unsigned n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
static uint32_t bytes(uint32_t h,const void *p,unsigned n){const unsigned char *b=p;while(n--)h=(h^*b++)*16777619u;return h;}
static void trace(const Game *g,unsigned scene,unsigned tick){uint32_t h=bytes(game_spells_hash(2166136261u),g,sizeof(*g));h=bytes(h,coop_players,sizeof coop_players);printf("%u %u %08x\n",scene,tick,h);}
static void cache_bounds(void){
 Game g={0};memset(g.map,1,sizeof g.map);ProjectileWalkCache c;projectile_walk_clear(&c);
 for(int y=-2;y<MAP_H+2;y++)for(int x=-2;x<MAP_W+2;x++){
  assert(projectile_walkable(&c,&g,x,y)==actual_walkable(&g,x,y));
  assert(projectile_walkable(&c,&g,x,y)==actual_walkable(&g,x,y));
 }
 g.props[0]=(Prop){.x=20,.y=20,.kind=PROP_SARC};projectile_walk_clear(&c);
 assert(!projectile_walkable(&c,&g,20,19));assert(!projectile_walkable(&c,&g,20,20));
 assert(projectile_walkable(&c,&g,36,20));assert(!projectile_walkable(&c,&g,20,20));
 for(unsigned kind=0;kind<256;kind++)for(unsigned state=0;state<2;state++){
  g.props[0]=(Prop){.x=20,.y=20,.kind=kind,.state=state};projectile_walk_clear(&c);
  for(int y=18;y<22;y++)for(int x=18;x<22;x++)assert(projectile_walkable(&c,&g,x,y)==actual_walkable(&g,x,y));
 }
 g.area=1;memset(town_collision,255,sizeof town_collision);assert(projectile_walkable(&c,&g,90,90));
}
int main(void){
 cache_bounds();calls=0;unsigned corridor_calls=0;
 static const unsigned ids[]={SPELL_FIREBOLT,SPELL_FIREBALL,SPELL_LIGHTNING,SPELL_CHAIN,SPELL_WAVE,SPELL_ELEMENTAL,SPELL_BONE_SPIRIT,SPELL_CHARGED,SPELL_HOLY,SPELL_INFERNO};
 for(unsigned scene=0;scene<240;scene++){
  Game g={0};memset(g.map,1,sizeof g.map);memset(coop_players,0,sizeof coop_players);memset(&hero_progress,0,sizeof hero_progress);game_spells_reset();
  coop_active=scene&1;coop_members=15;coop_turn=0;hero_progress.level=10;g.hp=1000;g.x=g.y=10;mutation=scene%4;
  for(unsigned p=0;p<4;p++){coop_players[p].x=10+p;coop_players[p].y=10;coop_players[p].hero.hp=1000;}
  for(unsigned i=0;i<MAX_PROPS;i++)g.props[i]=(Prop){.x=20+rnd(50),.y=20+rnd(50),.kind=i&1?PROP_DOOR_L:PROP_SARC,.state=rnd(2)};
  for(unsigned i=0;i<120;i++)g.map[rnd(MAP_H)][rnd(MAP_W)]=0;
  for(unsigned i=0;i<MAX_ENEMIES;i++)g.enemies[i]=(Enemy){.x=8+rnd(12),.y=8+rnd(12),.hp=200,.max_hp=200,.alive=rnd(2),.kind=rnd(8)};
  if(scene<8||scene==239){
   memset(g.map,1,sizeof g.map);memset(g.enemies,0,sizeof g.enemies);g.props[0]=(Prop){.x=11,.y=10,.kind=PROP_DOOR_L,.state=1};
   g.enemies[0]=(Enemy){.x=12,.y=10,.hp=1000,.max_hp=1000,.alive=1};
  }
  for(unsigned c=0;c<MAX_SPELL_CASTS;c++)game_spell_casts[c]=(SpellCast){.ticks=80,.power=20,.spell=ids[rnd(sizeof ids/sizeof ids[0])],.owner=c%4};
  for(unsigned i=0;i<MAX_SPELL_BOLTS;i++){
   unsigned c=(scene<8||scene==239)?0:i/2;game_spell_casts[c].count++;
   int x=(scene<8||scene==239)?10:9+rnd(9),y=(scene<8||scene==239)?10:9+rnd(9);
   game_spell_bolts[i]=(SpellBolt){.x=x*256,.y=y*256,.vx=(scene<8||scene==239)?512:(int)rnd(769)-384,.vy=(scene<8||scene==239)?0:(int)rnd(769)-384,.last_x=x,.last_y=y,.cast=c+1,.target=-1};
  }
  if(scene<8||scene==239)game_spell_casts[0].spell=SPELL_LIGHTNING;
  if(scene==239){mutation=0;memset(g.enemies,0,sizeof g.enemies);corridor_calls=calls;}
  if(scene>=8&&scene%3==0)for(unsigned i=0;i<16;i++)persistent_add(i&1?SPELL_FIREWALL:SPELL_GUARDIAN,2,10,8+i%4,8+i/4,100);
  if(scene>=8&&scene%7==0)nova_add(&g,50);
  for(unsigned tick=0;tick<80;tick++){
   if(tick==20&&scene!=239){g.props[0].state^=1;g.map[10][11]^=1;}
   game_spell_projectiles_step(&g);trace(&g,scene,tick);
  }
 }
 corridor_calls=calls-corridor_calls;
 assert(hits>100);fprintf(stderr,"walk_calls=%u damage_callbacks=%u corridor_calls=%u\n",calls,hits,corridor_calls);
 return 0;
}
