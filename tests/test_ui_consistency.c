#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

#define UI_FN
static Game game;
static unsigned menu_mode,menu_choice,confirm_action,active_game=1,brightness_level,dpad_rotation,map_layout;
static unsigned audio_music_volume=1,audio_music_enabled=1,audio_effects_volume=5,sounds;
enum { AUDIO_UI_SELECT, AUDIO_UI_MOVE };
static void audio_ui(unsigned sound){sounds++;}
static void audio_set_music_volume(unsigned level){audio_music_volume=level;}
static void menu_draw(void){}
static int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}

HeroProgress hero_progress;
ItemEffects item_effects;
static Inventory bag;
static unsigned cls,errors,coop_active,coop_campaign_active,coop_turn,coop_cpu_mask,shield[4];
volatile unsigned spell_failures;
unsigned game_hero_class(void){return cls;}
unsigned game_effective_stat(unsigned stat){return 250;}
int game_spell_bonus(void){return 0;}
int game_staff_slot(void){return 0;}
Inventory *game_inventory(void){return &bag;}
static const Inventory *inventory_view(void){return &bag;}
unsigned item_spell(const Item *it){return it->flags&127;}
int item_scroll(const Item *it){return !!(it->flags&128);}
static int other_player(const Game *g,int revive){return -1;}
static int apply(Game *g,unsigned spell,unsigned level){return 1;}
void game_hero_error(const Game *g,unsigned reason){assert(reason==HERO_ERROR_MANA);errors++;}
#include "ui_production.inc"

static void menus(void){
 menu_mode=2;
 unsigned live=live_key(),death=death_key();
 music(KEY_LEFT);
 assert(!audio_music_enabled&&audio_music_volume==1&&live_key()!=live&&death_key()!=death);
 music(KEY_RIGHT);
 assert(audio_music_enabled&&live_key()==live&&death_key()==death);
 menu_mode=1;menu_choice=3;game.hp=0;
 menu_input_sound(KEY_R);shortcut(KEY_R);
 assert(!sounds&&menu_mode==1&&menu_choice==3);
 game.hp=1;menu_input_sound(KEY_R);shortcut(KEY_R);
 assert(sounds==1&&menu_mode==6&&!menu_choice);
}

static void costs(unsigned s,unsigned base,unsigned hp){
 char text[64];
 set_level(&hero_progress,s,1);
 game.hp=20;game.mana=base;shield[0]=0;
 spellbook_detail(s,text);
 assert(strstr(text,hp==5?"Mana 25  HP 5":"Mana 24  HP 6"));
 assert(release_effect(&game,s,1,game_spell_cost(s),0)&&game.mana==0&&game.hp==20-hp);
 shield[0]=1;spellbook_detail(s,text);
 assert(strstr(text,"Mana 30  Dmg")&&!strstr(text,"  HP "));
 for(game.mana=base;game.mana<30;game.mana++){
  assert(game_spell_icon_key(&game,s)>>8==SPELL_ICON_INVALID);
  errors=0;request_failure(&game,s,s,255);assert(errors==1);
 }
 assert(game_spell_icon_key(&game,s)>>8==SPELL_ICON_LEARNED);
 assert(release_effect(&game,s,1,game_spell_cost(s),0)&&game.mana==0&&game.hp==20-hp);
 bag.items[0]=(Item){.flags=s,.charges=8};
 game.mana=hp;spellbook_detail(SPELL_STAFF,text);
 assert(!strcmp(text,hp==5?"Staff (8 charges)  Mana 5":"Staff (8 charges)  Mana 6"));
 assert(release_effect(&game,s,1,game_spell_cost(s),129)&&!game.mana&&bag.items[0].charges==7);
 shield[0]=0;spellbook_detail(SPELL_STAFF,text);
 assert(!strcmp(text,hp==5?"Staff (7 charges)  HP 5":"Staff (7 charges)  HP 6"));
}

int main(void){
 menus();costs(SPELL_BLOOD_STAR,25,5);costs(SPELL_BONE_SPIRIT,24,6);
 char text[64];cls=1;shield[0]=1;game.mana=23;
 spellbook_detail(SPELL_BLOOD_STAR,text);assert(strstr(text,"Mana 23.75"));
 hero_progress.mana_fraction=47;assert(!resource_valid(&game,SPELL_BLOOD_STAR,0));
 hero_progress.mana_fraction=48;assert(resource_valid(&game,SPELL_BLOOD_STAR,0));
 /* Tiny type begins at x37, advances 4 pixels and ends before the frame at x229. */
 unsigned longest=0;
 hero_progress.level=50;
 for(cls=0;cls<3;cls++)for(shield[0]=0;shield[0]<2;shield[0]++)
  for(unsigned s=1;s<=SPELL_MAX;s++)if(game_spell_supported(s))for(unsigned level=1;level<=15;level++){
   set_level(&hero_progress,s,level);spellbook_detail(s,text);
   if(strlen(text)>longest)longest=strlen(text);
   assert(37+4*strlen(text)<=229);
  }
 printf("Menu music, death shortcut, spellbook resource costs PASS (longest line %u/48)\n",longest);
}
