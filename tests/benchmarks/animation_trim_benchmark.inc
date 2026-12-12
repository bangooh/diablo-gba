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
  reset_visuals();
  if(mode==2){
   for(unsigned i=0;i<n;i++)game.enemies[i].alive=0;
   for(unsigned i=0;i<4&&i<n;i++)game_corpses[i]=(Corpse){CORPSE_TICKS+1,game.enemies[i].x,game.enemies[i].y,0,0};
  }
  unsigned total=0,peak=0;
  for(unsigned s=0;s<480;s++){
   if(mode==1)for(unsigned i=0;i<n;i++){
    Motion *m=&motion[i+1];place(m,game.enemies[i].x,game.enemies[i].y);
    m->total=48;m->elapsed=(s*2)%48;m->x+=m->elapsed*64;
   }
   if(mode==2)for(unsigned i=0;i<4&&i<n;i++){
    unsigned duration=monster_death_frames[0]*monster_death_ticks[0];
    game_corpses[i].ticks=CORPSE_TICKS+duration-(s*2/3)%duration;
   }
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
