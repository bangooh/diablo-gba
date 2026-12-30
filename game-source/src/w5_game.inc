
#include "w5.h"
WLIST(core,
 WPART(game),
 WPART(game_difficulty),
 WPART(game_attack_repeat),
 WPART(monster_credit),
 WPART(game_drop_notices),
 WPART(campaign_seed),
 WPART(dungeon_level),
 WPART(butcher_quest),
 WPART(quest_progress),
 WPART(town_smith),
 WPART(town_other),
 WPART(town_premium));
UI_FN int w5_ready(void){
 if(!coop_active||!coop_campaign_active||!(coop_members&1)||(coop_members&~15u)||
    (coop_cpu_mask&~coop_members)||(coop_cpu_mask&1)||game.area>1||game.won||
    dungeon_level>SAVE_FLOORS||!dungeon_level)return 0;
 for(unsigned i=0;i<4;i++)if(coop_members&(1u<<i)){
  unsigned size=game.area?96:80;
  if((unsigned)coop_players[i].x>=size||(unsigned)coop_players[i].y>=size)return 0;
 }
 coop_checksum(&game);return 1;
}
UI_FN int w5_can_join(void){
 return !menu_mode&&!quick_mode&&!inventory_command&&!coop_control_command&&!shop_pending_command()&&
        !coop_region_pending()&&!game.won&&!game.paused&&game.hp>0;
}
UI_FN void w5_progress(unsigned n){
 link_diag.progress=n;audio_update();
 if(!link_state.role&&active_game){
  /* The live small-font tiles are streamed. Direct tilemap writes here
   * replace two HP cells and bypass the info raster cache. */
  if(!n){
   info_reset();info_add("SYNCING PARTY...");info_render();
   /* The blocking snapshot runs before the next regular draw. Publish
    * the belt and backdrop now so they do not hide the status line. */
   info_box_oam();
   for(unsigned i=4;i<14;i++)oam[i*4]=150-INFO_STEP;
   unsigned line;do{line=R16(0x04000006);}while(line<160||line>210);
   dma(oam+4*4,(void*)0x07000020,10*8);
   dma(oam+34*4,(void*)0x07000110,8*8);
   last_hud_tick=~0u;
  }
 }else if(link_state.search&&(R16(0x04000000)&7)==4){
  // The guest is still on the suspended Mode 4 connection screen.
  unsigned base=0x06000000u+((R16(0x04000000)&16)?0xa000:0);
  for(unsigned y=120;y<123;y++)for(unsigned x=0;x<n&&x<90;x++)R16(base+y*240+30+2*x)=0xfdfd;
 }
}
UI_FN int w5_prepare(unsigned id,unsigned resume,void *candidate){
 CoopPlayer *p=candidate;
 if(!campaign_hero_valid(&p->hero,resume))return 0;
 if(!resume){p->kills=0;p->facing=game.facing;}
 p->target=p->swing=-1;p->attack_wait=p->attack_queued=p->move_wait=p->previous=0;
 campaign_hero_effects(p);
 for(int r=1;r<=10;r++)for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++){
  if(dx!=r&&dx!=-r&&dy!=r&&dy!=-r)continue;
  int x=game.x+dx,y=game.y+dy;
  if(!game_walkable(&game,x,y)||coop_blocks(x,y,id)||game_monster_blocks(&game,x,y,-1)||game_spell_golem_at(x,y,0))continue;
  p->x=x;p->y=y;return 1;
 }
 return 0;
}
UI_FN int w5_add_player(unsigned id,unsigned resume,void *candidate){
 (void)resume;
 if(!id||id>3||((coop_members&~coop_cpu_mask)&(1u<<id)))return 0;
 // Clear only a replaced CPU's effects, held items and AI state. A guest's
 // personal inventory always comes from the verified candidate.
 if(coop_cpu_mask&(1u<<id))coop_set_members(&game,coop_members&~(1u<<id));
 w5_cpu_clear(id);coop_players[id]=*(CoopPlayer*)candidate;
 game_attack_repeat[id]=0;coop_members|=1u<<id;coop_cpu_mask&=~(1u<<id);
 if(link_state.role==id)coop_id=id;
 coop_enemy_invalidate();coop_select(&game,coop_id);coop_checksum(&game);
 place(&coop_motion[id],coop_players[id].x,coop_players[id].y);
 coop_clock_valid=coop_clock_remainder=coop_video_valid=0;
 return 1;
}
static UI_FN int w5_guest(void){
 audio_stop();link_diag_start(0,1);link_diag_stage(LD_SYNC);
 CharacterState local;uint32_t history[MONSTER_HISTORY_TYPES];
 if(save_read()){local=save_buffer.hero;for(unsigned i=0;i<MONSTER_HISTORY_TYPES;i++)history[i]=saved_history(i);}
 else if(coop_campaign_can_initialize()){game_create_hero(&local,0);for(unsigned i=0;i<MONSTER_HISTORY_TYPES;i++)history[i]=0;}
 else goto failed;
 if(!campaign_hero_valid(&local,0))goto failed;
 R16(0x04000100)=0;R16(0x04000102)=0x0083;
 coop_id=coop_cpu_mask=coop_active=coop_campaign_active=coop_failed=0;
 party_notice_since=0;coop_render_frame=0;coop_region_clear();
 if(!w5_accept(&local))goto failed;
 for(unsigned i=0;i<MONSTER_HISTORY_TYPES;i++)monster_history[i]=history[i];
 map_visible=menu_mode=quick_mode=quick_blocked=inventory_command=coop_control_command=0;
 shop_cancel_pending();active_game=session_hero=1;
 link_diag.id=coop_id;link_diag.screen=0;link_diag_stage(LD_SCENE);
 // Rebuild presentation from the synchronized world. reset_visuals would
 // reset the AI, missiles and RNG only on the newly joined machine.
 cave_handoff_key=0;dungeon_workspace=(uint8_t*)town_map;
 load_scene();w5_visuals();
 for(unsigned i=0;i<4;i++)place(&coop_motion[i],coop_players[i].x,coop_players[i].y);
 draw(0);reveal_scene();link_diag_stage(LD_RUNNING);
 return 1;
 failed:
 link_close();coop_active=coop_campaign_active=active_game=coop_id=coop_cpu_mask=0;
 coop_members=0;link_state.role=0;return 0;
}
