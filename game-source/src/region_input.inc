/* Keep the HUD and A action on the same read-only selection. Do not rerun
 * target selection here: a newly found monster was not the displayed action. */
#define TRAVEL_FN __attribute__((section(".text.ui"),target("thumb"),minsize))
TRAVEL_FN int game_info_target(const Game *g){
 return g->attack_wait&&!SPELL_CASTING(g->swing_target)?g->swing_target:g->target;
}
TRAVEL_FN int game_travel_prompt(const Game *g){
 if(g->hp<=0||game_spell_player_target(g)>=0)return TRAVEL_NONE;
 int target=game_info_target(g);
 if(!g->area&&target>=0&&target<MAX_ENEMIES&&g->enemies[target].alive)return TRAVEL_NONE;
 if(!g->area&&target<=-2&&target>=-65&&g->props[-target-2].kind)return TRAVEL_NONE;
 if(target==TARGET_ITEM&&game_item_target(g)>=0)return TRAVEL_NONE;
 if(target!=TARGET_PORTAL&&game_drop_notice(g))return TRAVEL_NONE;
 if(!g->area&&g->pickup_notice_ticks){
  unsigned spell=(unsigned)g->pickup_notice-GAME_BOOK_NOTICE_BASE;
  if((g->pickup_notice>=GAME_BOOK_NOTICE_BASE&&game_spell_supported(spell))||game_environment_notice(g->pickup_notice))return TRAVEL_NONE;
 }
 if(game_spell_portal_target(g)>=0)return TRAVEL_PORTAL;
 if(game_shortcut_target(g))return TRAVEL_SHORTCUT;
 if(g->area)return abs_i(g->x-25)<=2&&abs_i(g->y-29)<=2?TRAVEL_DUNGEON:TRAVEL_NONE;
 if(game_quest_entry_target(g)>=0)return TRAVEL_QUEST;
 for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
  int x=g->x+dx,y=g->y+dy;
  if((unsigned)x<MAP_W&&(unsigned)y<MAP_H&&g->map[y][x]==2)return TRAVEL_UP;
 }
 if(g->down_x&&abs_i(g->x-g->down_x)<=2&&abs_i(g->y-g->down_y)<=2){
  if(dungeon_level==15&&quest_progress.state[15]!=3)return TRAVEL_LOCKED;
  return dungeon_level<16?TRAVEL_DOWN:TRAVEL_UNAVAILABLE;
 }
 return TRAVEL_NONE;
}
static TRAVEL_FN int game_try_travel(Game *g){
 int prompt=game_travel_prompt(g);
 if(prompt==TRAVEL_PORTAL)return !g->hit_flash&&game_spell_portal_use(g);
 if(prompt==TRAVEL_DUNGEON){if(g->move_wait)return 0;game_enter_dungeon(g);return 1;}
 if(g->hit_flash||g->move_wait||g->attack_wait)return 0;
 switch(prompt){
 case TRAVEL_SHORTCUT:game_region_shortcut(g,(unsigned)game_shortcut_target(g));return 1;
 case TRAVEL_QUEST:return game_quest_entry(g);
 case TRAVEL_UP:
  if(game_campaign_layout()){
   if(dungeon_level>1)game_region_floor(g,dungeon_level==REGION_BONE?6:dungeon_level==REGION_KING?3:dungeon_level==REGION_WATER?2:dungeon_level-1);
   else game_enter_town(g,0);
  }return 1;
 case TRAVEL_DOWN:if(game_campaign_layout())game_region_floor(g,dungeon_level+1);return 1;
 case TRAVEL_NONE:if(!g->area)return game_quest_entry(g);break;
 }
 return 0;
}
#undef TRAVEL_FN
