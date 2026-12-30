/* Hardware actor shading uses only banks absent from this draw's ordinary
 * 4bpp OAM users. 8bpp deaths force the immutable full palette, exactly as
 * their scene LUT expects. Palette/OAM commits must share a safe VBlank. */
#include "actor_palette.h"
static ActorPaletteState actor_palettes;
volatile unsigned actor_palette_hw_actors,actor_palette_cpu_actors;
volatile unsigned actor_palette_bank_uploads;
static UI_FN void actor_palette_reset(void){
 focus.resident=focus.pending=focus.actor=0;
 actor_palette_state_reset(&actor_palettes);
 actor_palette_hw_actors=actor_palette_cpu_actors=0;
}
/* apply_brightness first restores all ordinary banks. Current assignments only
 * refer to ordinary source banks, so reading hardware preserves exact gamma
 * rounding without another color workspace or per-actor RGB calculation. */
static UI_FN void actor_palette_refresh(void){
 focus.pending=0; /* apply_brightness just republished all source banks. */
 for(unsigned b=0;b<16;b++)if(actor_palettes.current[b]>=16){
  unsigned source=actor_palettes.current[b]-16;
  for(unsigned i=1;i<16;i++)R16(0x05000200+b*32+i*2)=R16(0x05000200+source*32+light_obj[source*16+i]*2);
 }
}
/* Once per visible actor, share hidden state and light/palette lookups with
 * the later active and dormant passes. The plan is local to draw(); only
 * entries passing visible_actors_collect's identical bounds may be read. */
enum { ACTOR_NOT_VISIBLE=255 };
THUMB_FN static UI_FN void actor_palette_plan(uint8_t *plan){
 unsigned reserved=(1u<<3)|(1u<<5)|(1u<<15),dark=0;
 actor_palette_hw_actors=actor_palette_cpu_actors=0;
 unsigned hardware=!(coop_active||game.area||(DEATH_SPRITES&&DEATH_SPRITE_STATE->count));
 int target=game.attack_wait?game.swing_target:game.target;
 focus.actor=0;
 if(coop_active&&!game.area){
  const CoopPlayer *me=&coop_players[coop_id];
  int picked=me->attack_wait?me->swing:me->target;
  if(me->hero.hp>0&&(unsigned)picked<MAX_ENEMIES&&game.enemies[picked].alive==1)
   focus.actor=(uint8_t)(picked+1);
 }
 for(unsigned n=0;n<visible_actor_count;n++){
  unsigned i=visible_actors[n];
  if(i&&(!game.enemies[i-1].alive||game_enemy_hidden(&game,i-1))){plan[i]=ACTOR_NOT_VISIBLE;continue;}
  const Motion *m=&motion[i];
  unsigned selected=!coop_active&&(int)i-1==target;
  unsigned bank=i?monster_palette_bank(game.enemies[i-1].kind,selected):hero_palette_bank(hero_render_variants[coop_active?coop_id:0]==27?3:game_hero_class());
  unsigned band=lighting_at(m->x>>8,(m->y>>8)-16);
  reserved|=1u<<bank;
  if(!(i&&infravision_frame)&&band)dark|=1u<<bank;
  /* Dormant rendering never highlights the target, even when the palette
   * planner had to reserve the highlighted variant for a stale target. */
  if(i&&selected&&game.enemies[i-1].alive==2)bank=monster_palette_bank(game.enemies[i-1].kind,0);
  plan[i]=(uint8_t)(bank|(band<<4));
 }
 actor_palette_state_plan(&actor_palettes,hardware?reserved:65535,hardware?dark:0);
}
/* Return the OAM bank and only the residual software band. Raw tile caches
 * then survive transitions between bright and hardware-dark actor palettes. */
THUMB_FN static UI_FN unsigned actor_palette_resolve(unsigned bank,unsigned *band){
 if(*band){
  unsigned display=actor_palette_state_bank(&actor_palettes,bank);
  if(display!=bank){*band=0;actor_palette_hw_actors++;return display;}
  actor_palette_cpu_actors++;
 }
 return bank;
}
static UI_FN int actor_palette_pending(void){return focus.pending||actor_palette_state_pending(&actor_palettes);}
/* Caller waits for a safe early VBlank only when pending() is true, then
 * calls this immediately before uploading the matching OAM. Restore normal
 * source banks first; they may have been dark duplicates in the last draw. */
static UI_FN void actor_palette_commit(void){
 if(focus.pending){
  dma(focus.output,(void*)(0x05000200+FOCUS_FIRST*2),sizeof focus.output);
  focus.pending=0;
  /* Hardware dark banks are disabled in co-op. */
  return;
 }
 for(unsigned b=0;b<16;b++)if(actor_palettes.current[b]!=actor_palettes.next[b]&&actor_palettes.current[b]>=16){
  for(unsigned i=1;i<16;i++)R16(0x05000200+b*32+i*2)=brightness_color(base_palette[256+b*16+i],brightness_level);
  actor_palette_bank_uploads++;
 }
 for(unsigned b=0;b<16;b++)if(actor_palettes.current[b]!=actor_palettes.next[b]){
  unsigned key=actor_palettes.next[b];
  if(key>=16){
   unsigned source=key-16;
   for(unsigned i=1;i<16;i++)R16(0x05000200+b*32+i*2)=R16(0x05000200+source*32+light_obj[source*16+i]*2);
   actor_palette_bank_uploads++;
  }
  actor_palettes.current[b]=(uint8_t)key;
 }
}
