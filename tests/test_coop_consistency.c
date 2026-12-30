#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "coop.h"

/* Strip explicit GBA section/target attributes so the linker can discard
 * unrelated game code. Spell pools and their fast queries are production code. */
#define __attribute__(args)
#include "spells.c"
#include "region_input.inc"

static Game game;
QuestProgress quest_progress;
uint8_t monster_credit[MAX_ENEMIES],game_difficulty;
Corpse game_corpses[MAX_ENEMIES];
unsigned dungeon_level=5,butcher_quest;
uint32_t campaign_seed;
uint32_t game_shop_hash(uint32_t h){return h;}
uint32_t game_item_drag_hash(uint32_t h){return h;}
uint32_t game_monsters_hash(uint32_t h){return h;}
uint32_t game_arrows_hash(uint32_t h){return h;}
void game_item_drag_reset(void){}
unsigned item_gold(uint32_t seed){return 1;}
int game_walkable(const Game *g,int x,int y){return 1;}
int game_item_target(const Game *g){return -1;}
int game_prop_target(const Game *g){return -1;}
int game_prop_direction(const Game *g,int i){return 0;}
int game_ranged_target(const Game *g,int manual){return -1;}
int game_shortcut_target(const Game *g){return 0;}
int game_quest_entry_target(const Game *g){return -1;}
int game_quest_entry(Game *g){return 0;}
const char *game_environment_notice(unsigned n){return 0;}
int game_region_portal(Game *g,unsigned n,int x,int y){assert(0);return 0;}
int game_region_shortcut(Game *g,unsigned n){assert(0);return 0;}
int game_region_floor(Game *g,unsigned n){return coop_request_region(n,-1,-1,-1);}
void game_enter_town(Game *g,int fresh){assert(0);}
void game_enter_dungeon(Game *g){assert(0);}

static int highlighted_drop=-1,info_count;
static const char *npc_names[]={"NPC"};
static char panel[128];
static int nearby_npc(void){return -1;}
static void info_reset(void){panel[0]=0;info_count=0;}
static void info_add(const char *s){strcat(panel,s);info_count++;}
static void info_value(const char *s,unsigned n){info_add(s);}
static void info_render(void){}
static void info_player(unsigned i){info_add("PLAYER");}
static void info_prop(unsigned i){info_add("PROP");}
static void info_monster(unsigned i){info_add("MONSTER");}
Item item_from_drop(const Drop *d){return (Item){.kind=d->kind};}
static void info_item(const Item *it,unsigned n){info_add("ITEM");}

/* The wire reports the same guest save result on both devices. A local
 * scene reload or mode-3 diagnostic is forbidden while the guest stays. */
#define UI_FN
#define dialogue_end()
#define inventory_release()
#define link_diag_stage(n)
#define coop_pause(s) assert(0)
#define campaign_vote(a,b) 1
static unsigned audio_stops,audio_restarts;
#define audio_stop() (++audio_stops)
#define audio_start(track) (++audio_restarts)
#define coop_scene_resume() assert(0)
#define link_diag_end_screen(a,b) assert(0)
static unsigned menu_mode,menu_choice,quick_mode,frame_state,panel_key;
static unsigned coop_clock_valid,coop_clock_remainder,coop_control_command;
static uint32_t coop_control_token;
static const char *menu_notice;
static struct {unsigned active;} link_state;
static unsigned save_ok,left,removed;
static void menu_draw(void){assert(menu_mode==4&&menu_notice);}
static int coop_save_session(void){assert(coop_id==1);return save_ok;}
static void coop_leave_finish(unsigned a,unsigned b){assert(a&&b);left++;}
int coop_wire_commit_frame(uint16_t local,uint16_t values[4],uint16_t hash){
 assert(local==(coop_id?save_ok:1));values[0]=1;values[1]=save_ok;return 1;
}
unsigned coop_wire_members(void){return 3;}
int coop_wire_remove(unsigned mask){removed=mask;return 1;}
void coop_wire_park(void){assert(save_ok);}
#include "coop_fixture.inc"

static void action(Game *g,unsigned pressed){
#include "coop_action.inc"
}
static void retry_key(unsigned pressed){
 if(0){}
#include "coop_retry.inc"
}

static uint32_t travel(unsigned device,unsigned actor,unsigned age){
 game=(Game){.x=20,.y=20,.hp=100,.target=-1,.swing_target=-1,.down_x=20,.down_y=20,.ticks=65530};
 coop_active=coop_campaign_active=1;coop_members=3;coop_id=device;coop_turn=0;
 coop_region_clear();
 coop_players[0].x=20;coop_players[1].x=33;coop_players[0].y=coop_players[1].y=20;
 assert(game_drop_put(&game,(Drop){.x=23,.y=20,.active=1,.kind=2,.seed=77})==0);
 /* P2 approaches after the drop. The last notice belongs only to P1. */
 coop_players[1].x=20;
 for(unsigned t=0;t<age;t++){
  game.ticks++;
  for(coop_turn=0;coop_turn<2;coop_turn++)action(&game,0);
 }
 coop_turn=actor;
 int blocked=actor==0&&age<100;
 info_world();
 assert(strstr(panel,blocked?"ITEM":"DOWN TO LEVEL"));
 assert(game_travel_prompt(&game)==(blocked?TRAVEL_NONE:TRAVEL_DOWN));
 action(&game,KEY_A);
 assert(coop_region_request.destination==(blocked?0:6));
 if(!blocked)assert(coop_region_request.actor==actor);
 coop_checksum(&game);return coop_hash;
}

static void check_travel(void){
 const unsigned ages[]={0,1,99,100,65535,65536,65635};
 for(unsigned a=0;a<2;a++)for(unsigned n=0;n<sizeof ages/sizeof *ages;n++){
  unsigned h=travel(0,a,ages[n]);assert(h==travel(1,a,ages[n]));
 }
 coop_active=0;coop_turn=0;game_drop_notice_reset();
 game.drops[0]=(Drop){0};
 assert(game_drop_put(&game,(Drop){.x=20,.y=20,.active=1,.kind=2,.seed=88})==0);
 assert(game_drop_notice(&game)==&game.drops[0]);
 for(unsigned t=0;t<65536;t++){game.ticks++;action(&game,0);}
 assert(!game_drop_notice(&game));
}

static void check_retry(void){
 coop_active=1;coop_members=3;coop_campaign_epoch=17;
 game_spell_casts[0]=(SpellCast){.spell=SPELL_FIREBOLT,.count=1,.ticks=10};
 game_spell_bolts[0]=(SpellBolt){.cast=1,.x=20};
 game_corpses[0]=(Corpse){.x=2,.y=3,.ticks=30};monster_credit[0]=1;
 coop_checksum(&game);uint32_t before=coop_hash;
 for(coop_id=0;coop_id<2;coop_id++){
  coop_depart(2);coop_checksum(&game);
  assert(before==coop_hash&&!removed&&!left);
  assert(audio_stops==coop_id&&audio_restarts==coop_id);
 }
 coop_id=1;assert(menu_mode==4&&strstr(menu_notice,"retry"));
 retry_key(KEY_B);assert(menu_mode==1&&menu_choice==1&&!coop_control_command);
 game.hp=0;coop_depart(2);retry_key(KEY_B);assert(menu_mode==1&&menu_choice==3);
 coop_depart(2);retry_key(KEY_A);
 assert(coop_control_command==(15u<<6)+1&&coop_control_token==coop_campaign_epoch);
 save_ok=1;coop_depart(2);assert(removed==2&&left==1);
 /* Four guest save attempts plus successful exit cleanup. */
 assert(audio_stops==5&&audio_restarts==3);
}

static void check_effects(void){
 for(unsigned slot=1;slot<4;slot++){
  game_spells_reset();coop_turn=0;
  assert(persistent_add(SPELL_GOLEM,1,2,10,14,600));
  assert(persistent_add(SPELL_FIREWALL,1,2,11,14,100));
  assert(nova_add(&game,1));apocalypse_queue(20,20);
  coop_turn=slot;
  assert(persistent_add(SPELL_FIREWALL,1,2,15,14,100));
  assert(persistent_add(SPELL_GUARDIAN,1,2,18,14,100));
  game_spells_remove_owner(slot);
  assert(game_spell_golem_at(10,14,0)&&game_spell_firewall_at(11,14));
  assert(!game_spell_firewall_at(15,14)&&game_spell_effects_active()==(2|4|8|64));
  assert(persistent[0].ticks==600&&nova_waves[0].age==1&&apocalypse.count==1);
 }
}

int main(void){
 check_travel();check_retry();check_effects();
 puts("Co-op consistency passed: travel/HUD, guest save retry and departing spell owners.");
}
