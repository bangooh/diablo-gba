/* Host-controlled performance fixture. Not a distribution ROM. */
volatile unsigned perf_control[8];
static UI_FN void perf_setup(void){
 perf_control[1]=123;while(!perf_control[0]){}
 unsigned scene=perf_control[0];
 game_seed_next(0x0978);game_init(&game);
 if(scene<=2){
  game.area=1;game.x=npc_xy[7][0]+2;game.y=npc_xy[7][1]+2;
  for(unsigned i=0;i<sizeof(game.map);i++)((uint8_t*)game.map)[i]=0;
  for(unsigned i=0;i<sizeof(game.props);i++)((uint8_t*)game.props)[i]=0;
  for(unsigned i=0;i<MAX_ENEMIES;i++){game.enemies[i].alive=0;game.enemy_attack[i]=0;}
 }
 else {
  unsigned levels[7]={1,5,9,13,13,13,13};dungeon_level=levels[scene-3];
  game_generate_dungeon(&game,game_floor_seed(0x0978,dungeon_level));
  int bx=game.x,by=game.y,best=-1;
  for(int y=by-8;y<=by+8;y++)for(int x=bx-8;x<=bx+8;x++)if(x>3&&y>3&&x<MAP_W-4&&y<MAP_H-4&&game.map[y][x]==1){
   int score=0;for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++)score+=game.map[y+dy][x+dx]==1;
   if(score>best){best=score;game.x=x;game.y=y;}
  }
  if(scene>=7){
   for(unsigned i=0;i<MAX_ENEMIES;i++)game.enemies[i].alive=0;
   unsigned n=0,limit=scene>=8?4:24;
   for(int dy=-4;dy<=4&&n<limit;dy++)for(int dx=-4;dx<=4&&n<limit;dx++){
    int x=game.x+dx,y=game.y+dy;
    if((dx||dy)&&x>0&&y>0&&x<MAP_W&&y<MAP_H&&game.map[y][x]==1)
     game.enemies[n++]=(Enemy){x,y,30000,1,scene>=8?0:19,30000};
   }
   perf_control[7]=n;
  }
 }
 if(scene>=8){hero_progress.level=50;item_effects.armor=250;}
 if(scene==8)game_spell_grant(SPELL_FIREWALL);
 if(scene==9)game_spell_grant(SPELL_CHAIN);
 active_game=session_hero=1;menu_mode=0;map_visible=0;map_init=1;map_last_area=-1;
 load_scene();reset_visuals();draw(0);reveal_scene();
 region_error=0;perf_control[1]=1;
}
static UI_FN void perf_update(void){
 /* Test-only survival/resources keep a 30s stress sample from ending early. */
 game.hp=30000;game.mana=30000;
 if(perf_control[0]>=8&&game.ticks-perf_control[2]>=20){
  perf_control[2]=game.ticks;
  game_spell_request(&game,perf_control[0]==8?SPELL_FIREWALL:SPELL_CHAIN);
 }
 perf_control[3]=game.ticks;perf_control[4]=game.x|((unsigned)game.y<<16);
 perf_control[5]=spell_casts;perf_control[6]=menu_mode|((unsigned)game.area<<8)|((unsigned)dungeon_level<<16);
}
