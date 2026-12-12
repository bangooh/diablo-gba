/* Production controller, caster, projectiles, monster state and XP distribution.
 * Stub inventory, unrelated world events and the link transport. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "arrows.c"
#include "world_rooms.h"
#include "combat_fixture.h"

ItemEffects item_effects;
QuestProgress quest_progress;
unsigned coop_active,coop_members,coop_turn,coop_cpu_mask,coop_id,coop_campaign_active,dungeon_level=1;
CoopPlayer coop_players[4];
uint8_t *coop_enemy_indices,town_collision[1152];
const Game *coop_enemy_game;
const MonsterDef monster_defs[MONSTER_TYPES]={[0]={.intelligence=3}};
const uint8_t monster_undead[MONSTER_TYPES]={0};
static int bow;
static unsigned wear;
static Inventory bag;
int coop_blocks(int x,int y,int except){return 0;}
int coop_movement_blocks(int x,int y,unsigned mover){return 0;}
void coop_capture(Game *g,unsigned i){}
void coop_select(Game *g,unsigned i){}
unsigned coop_enemy_total(const Game *g){return MAX_ENEMIES;}
int coop_request_region(unsigned i,int x,int y,int owner){return 0;}
unsigned game_armor(void){return 0;}
unsigned game_hero_class(void){return bow?1:0;}
unsigned game_block_chance(const Game *g,unsigned level){return 0;}
unsigned game_character_max_hp(const CharacterState *h){return 100;}
void game_damage_enemy(Game *g,int i,int damage){}
void game_damage_enemy_element(Game *g,int i,int damage,unsigned element){}
void game_damage_enemy_environment(Game *g,int i,int damage,unsigned element){}
unsigned game_effective_stat(unsigned stat){return 150;}
int game_finale_protected(unsigned k){return 0;}
void game_hero_error(const Game *g,unsigned reason){}
Inventory *game_inventory(void){return &bag;}
void game_item_drag_reset(void){}
int game_item_pickup(Game *g,int i){return 0;}
int game_max_hp(void){return 100;}
unsigned game_monster_accuracy(unsigned k,int secondary){return 0;}
unsigned game_monster_armor(unsigned k){return 21;}
unsigned game_monster_base_level(unsigned k){return 26;}
unsigned game_monster_damage_bound(unsigned k,int secondary,int high){return 1;}
unsigned game_monster_immunities(unsigned k){return 0;}
unsigned game_monster_level(unsigned k){return k?1:100;}
int game_open_prop(Game *g,int i){return 0;}
int game_quest_pickable(const Game *g,const Drop *d){return 0;}
unsigned game_recovery_duration(unsigned cls,int block){return 6;}
int game_region_floor(Game *g,unsigned level){return 0;}
int game_region_town(Game *g,int fresh){return 0;}
void game_restore_mana(Game *g,unsigned amount,int full){}
int game_room_at(int x,int y){return 1;}
int game_skill_item(Game *g,unsigned i){return 0;}
int game_spell_bonus(void){return 0;}
int game_staff_slot(void){return -1;}
int game_uses_bow(void){return bow;}
unsigned game_weapon_element_roll(uint32_t seed,int bow,unsigned element){return 0;}
void game_weapon_hit(Game *g,unsigned i,unsigned damage,unsigned fire,unsigned lightning){}
void game_wear_equipment(Game *g,unsigned event){wear++;}
void item_build_effects(const HeroProgress *p,const Inventory *b,unsigned cls,ItemEffects *out){*out=item_effects;}
int item_scroll(const Item *i){return 0;}
unsigned item_weapon_roll(uint32_t roll,unsigned bonus){return 10;}
uint32_t item_seed(uint32_t seed){return seed;}
unsigned item_spell(const Item *i){return 0;}
unsigned game_weapon_type(void){return 1;}
uint32_t game_monster_xp(unsigned kind){return 100;}
void game_get_character(const Game *g,CharacterState *h){*h=(CharacterState){.hp=g->hp,.progress=hero_progress};}
void game_apply_character(Game *g,const CharacterState *h){hero_progress=h->progress;}
unsigned game_monster_base_kind(unsigned kind){return kind;}
int game_monster_is_unique(unsigned kind){return 0;}
int game_monster_is_pack_minion(unsigned kind){return 0;}
unsigned game_monster_attack_ticks(unsigned kind){return 10;}
unsigned game_monster_hp_bound(unsigned kind,int maximum){return 100;}
unsigned game_monster_hp(unsigned kind,uint32_t roll){return 100;}
void game_receive_melee(Game *g,unsigned i,unsigned damage,unsigned roll){}

static Game setup(int ranged){
 Game g={.x=40,.y=40,.hp=100,.mana=100,.max_mana=100,.target=-1,.swing_target=-1,.facing=7};
 memset(g.map,1,sizeof g.map);
 g.enemies[0]=(Enemy){.x=41,.y=40,.hp=200,.kind=1,.alive=1};
 hero_progress=(HeroProgress){.level=1,.spell_slot={SPELL_FIREBOLT},.spell_level={1,0}};
 item_effects=(ItemEffects){.usable=1u<<EQUIP_HAND};
 coop_active=coop_turn=coop_members=wear=0;bow=ranged;
 game_monster_reset(0);game_arrows_reset();
 return g;
}

static void cast(Game *g,unsigned s){
 game_spell_grant(s);
 unsigned casts=spell_casts;
 assert(game_spell_request(g,s));
 game_spell_control(g);
 while(g->attack_wait){g->attack_wait--;game_spell_control(g);}
 assert(spell_casts==casts+1);
}

static void attack_input(void){
 for(int ranged=0;ranged<2;ranged++)for(int offset=-1;offset<=1;offset++){
  Game g=setup(ranged);
  game_controller_step(&g,KEY_A,KEY_A);
  int impact=game_attack_hit_wait(game_hero_class(),g.attack_duration);
  unsigned strikes=0,casts=spell_casts;
  while(g.attack_wait){
   --g.attack_wait;
   unsigned b=g.attack_wait==impact+offset?KEY_B:0;
   int target=game_controller_step(&g,b,b);
   strikes+=target>=0;
  }
  assert(strikes==!ranged&&bow_shots==ranged);
  assert(!spell_pending[0]&&spell_casts==casts&&g.mana==100);
  /* A B press during a committed spell must still process its release. */
  game_controller_step(&g,KEY_B,KEY_B);
  assert(g.attack_wait);
  while(g.attack_wait){
   --g.attack_wait;
   unsigned b=g.attack_wait==game_spell_frames(ranged)-game_spell_release(ranged)+1?KEY_B:0;
   game_controller_step(&g,b,b);
  }
  assert(spell_casts==casts+1&&!spell_pending[0]&&g.mana<100);
 }
}

static void shared_xp(void){
 const unsigned spells[]={0,SPELL_STONE,SPELL_TELEKINESIS};
 for(unsigned i=0;i<3;i++){
  Game g=setup(0);coop_active=1;coop_members=3;
  coop_players[0].hero=(CharacterState){.progress=hero_progress,.hp=100};
  game_credit_hit(&g,0);coop_turn=1;
  if(spells[i])cast(&g,spells[i]);
  if(i==1)assert(game_spell_stoned(0));
  if(i==2)assert(g.enemies[0].x==42);
  assert(monster_credit[0]==1);
  game_credit_hit(&g,0);game_credit_kill(&g,0);
  assert(coop_players[0].hero.progress.experience==50&&hero_progress.experience==50);
  assert(!monster_credit[0]);
  game_credit_hit(&g,0);game_monster_reset(0);assert(!monster_credit[0]);
 }
}

static void stone_accuracy(void){
 uint32_t normal_rng=0;
 for(int stoned=0;stoned<2;stoned++){
  Game g=setup(1);
  if(stoned)cast(&g,SPELL_STONE);
  g.target=0;
  for(int i=0;i<100;i++){
   assert(game_spell_stoned(0)==stoned);
   game_bow_aim(&g);game_bow_fire(&g);game_arrows_step(&g);
   memset(game_arrows,0,sizeof game_arrows);
  }
  if(!stoned){assert(bow_hits==44&&bow_misses==56);normal_rng=bow_rng;}
  else{
   assert(bow_hits==100&&!bow_misses&&bow_rng==normal_rng);
   g.map[40][41]=0;
   game_bow_aim(&g);game_bow_fire(&g);game_arrows_step(&g);
   assert(bow_blocked==1&&bow_hits==100);
  }
 }
}

static Game acid_scene(void){
 Game g=setup(1);
 g.x=11;g.y=8;g.target=0;
 g.enemies[0]=(Enemy){.x=5,.y=8,.alive=1,.kind=0,.hp=100};
 return g;
}

static void acid_impacts(void){
 for(unsigned test=0;test<4;test++){
  Game g=acid_scene();
  int x=7,y=8;
  if(test==0)g.map[8][8]=0;
  if(test==1||test==2)g.props[0]=(Prop){8,8,PROP_L2_DOOR_L,test==2};
  if(test==2)x=11;
  if(test==3){g.y=14;g.map[10][8]=0;y=10;} /* Block (8,10) beside the diagonal. */
  assert(game_monster_cast(&g,0,MONSTER_MISSILE_ACID));
  Arrow *a=game_arrows;
  for(int i=0;i<40&&!(a->direction&HOSTILE_BURST);i++)game_arrows_step(&g);
  assert(a->direction&HOSTILE_BURST);
  assert(a->last_x==x&&a->last_y==y&&game_walkable(&g,x,y));
  assert(a->x==x*256&&a->y==y*256&&a->lightning==8);
  assert((g.hp<100)==(test==2));
  g.x=x;g.y=y;g.hp=100;
  for(int i=0;i<8;i++)game_arrows_step(&g);
  assert(g.hp==100);game_arrows_step(&g);assert(g.hp==99);
 }
}

static void door_closure(void){
 Game g=acid_scene();
 g.props[0]=(Prop){8,8,PROP_L2_DOOR_L,1};
 g.map[8][9]=0;
 assert(game_monster_cast(&g,0,MONSTER_MISSILE_ACID));
 Arrow *a=game_arrows;
 for(int i=0;i<40&&!(a->direction&HOSTILE_BURST);i++)game_arrows_step(&g);
 assert(a->life&&a->last_x==8&&a->last_y==8);
 g.x=8;assert(!game_operate_prop(&g,0)&&a->life);
 g.x=11;
 game_arrows[1]=game_arrows[2]=*a;
 game_arrows[1].last_x=7;game_arrows[1].x=7*256;
 game_arrows[2].direction=HOSTILE_PROJECTILE;
 assert(game_operate_prop(&g,0)&&!a->life);
 assert(game_arrows[1].life&&game_arrows[2].life);
 /* No splash on a door that closed under a bolt one tick before impact. */
 game_arrows[2].vx=256;game_arrows[2].vy=0;
 game_arrows_step(&g);
 assert(!game_arrows[2].life&&game_arrows[1].life);
}

static void pool_pressure(void){
 Game g=acid_scene();
 g.map[8][8]=0;
 for(int i=0;i<MAX_ARROWS;i++){
  assert(game_monster_cast(&g,0,MONSTER_MISSILE_ACID));
  game_arrows_step(&g);
 }
 for(int i=0;i<12;i++)game_arrows_step(&g);
 for(int i=0;i<MAX_ARROWS;i++){
  const Arrow *a=&game_arrows[i];
  assert(a->life&&(a->direction&HOSTILE_BURST)&&a->last_x==7&&a->last_y==8);
 }
 assert(!game_monster_cast(&g,0,MONSTER_MISSILE_MAGMA));
 game_arrows[2].life=game_arrows[3].life=9;
 game_bow_aim(&g);game_bow_fire(&g);
 assert(bow_shots==1&&wear==1&&!(game_arrows[2].direction&HOSTILE_PROJECTILE));
 assert(game_arrows[3].life==9);
 game_arrows[7].life=0;
 game_bow_aim(&g);game_bow_fire(&g);
 assert(bow_shots==2&&game_arrows[7].life&&game_arrows[3].life==9);
 for(int i=0;i<MAX_ARROWS;i++)game_arrows[i].direction=HOSTILE_PROJECTILE;
 game_bow_aim(&g);game_bow_fire(&g);
 assert(bow_shots==2&&wear==2); /* No in-flight eviction or durability charge. */
}

int main(void){
 attack_input();shared_xp();stone_accuracy();acid_impacts();door_closure();pool_pressure();
 puts("Combat impact, shared XP, Stone Curse accuracy, acid placement and saturation PASS");
}
