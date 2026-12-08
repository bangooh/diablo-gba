/* Deterministic render-cost fixture, never included in the playable ROM.
 * No AI/game_step calls: compare identical poses, positions and lighting. */
#include "../generated/monster_death.h"
volatile unsigned animation_bench[8];
static UI_FN void animation_benchmark(void){
 game_seed_next(0x0978);game_init(&game);
 for(unsigned i=0;i<MAX_ENEMIES;i++)game.enemies[i].alive=0;
 unsigned n=0;
 for(int dy=-2;dy<=2&&n<8;dy++)for(int dx=-2;dx<=2&&n<8;dx++){
  int x=game.x+dx,y=game.y+dy;
  if((dx||dy)&&x>0&&y>0&&x<MAP_W&&y<MAP_H&&game.map[y][x])
   game.enemies[n++]=(Enemy){x,y,100,1,0,100};
 }
 animation_bench[1]=n;
 active_game=session_hero=1;menu_mode=0;map_visible=0;map_init=1;map_last_area=-1;
 load_scene();reset_visuals();draw(0);reveal_scene();audio_stop();
 for(unsigned mode=0;mode<3;mode++){
  unsigned kinds[3]={19,88,40},kind=kinds[mode];
  for(unsigned i=0;i<n;i++){game.enemies[i].kind=kind;game.enemies[i].alive=1;}
  reset_visuals();
  unsigned total=0,peak=0,duration=game_monster_attack_ticks(kind);
  for(unsigned s=0;s<480;s++){
   for(unsigned i=0;i<n;i++)game.enemy_attack[i]=duration-((s*2/3+i*3)%duration);
   draw(s*2);
   unsigned cost=frame_profile[0];if(s>=48){total+=cost;if(cost>peak)peak=cost;}
   reveal_scene();
  }
  animation_bench[2+mode]=total;animation_bench[5+mode]=peak;
  animation_bench[0]=mode+1;
 }
 animation_bench[0]=99;
 for(;;){}
}
