/* Host-controlled performance fixture. Never included in distribution ROMs.
 * Scenes 1..9 retain general_performance.inc's behavior. Scenes 10..14 add
 * sustained combat: real walkability/AI/projectile/cast APIs, test-only HP/MP.
 * For stress scenes control[5] = casts16 | arrows8 | spell-bolts8;
 * control[6] high byte = active monsters; control[7] = placed8 | living8 | actor-OAM8 | effect-OAM8. OAM counts reflect
 * the completed draw plan, not merely spell requests. Sample once per tick. */
/* Opt in separately to leave the original nine measured scenes unchanged.
 * 15/16 combine a wall, hostile volleys and player Fire Wall/Chain Lightning. */
#ifdef COMBAT_STRESS_COMBINED
#define COMBINED_BARRAGE(s) ((s)==15||(s)==16)
#else
#define COMBINED_BARRAGE(s) 0
#endif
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
  unsigned levels[7]={1,5,9,13,13,13,13};dungeon_level=scene>=10?13:levels[scene-3];
  game_generate_dungeon(&game,game_floor_seed(0x0978,dungeon_level));
  int bx=game.x,by=game.y,best=-1;
  for(int y=by-8;y<=by+8;y++)for(int x=bx-8;x<=bx+8;x++)if(x>3&&y>3&&x<MAP_W-4&&y<MAP_H-4&&game.map[y][x]==1){
   int score=0;for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++)score+=game.map[y+dy][x+dx]==1;
   if(score>best){best=score;game.x=x;game.y=y;}
  }
  if(scene>=7&&scene<10){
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
 if(scene>=10){
  /* Pick a legal center with at least 24 distinct, legal nearby cells. The
   * wall case requires an adjacent blocked tile instead of modifying maps. */
  int origin_x=game.x,origin_y=game.y,best_score=-2147483647,bx=-1,by=-1;
  for(int y=5;y<MAP_H-5;y++)for(int x=5;x<MAP_W-5;x++){
   if(!game_walkable(&game,x,y))continue;
   if((scene==14||COMBINED_BARRAGE(scene))&&game.map[y-1][x]&&game.map[y+1][x]&&game.map[y][x-1]&&game.map[y][x+1])continue;
   unsigned cells=0;
   for(int dy=-4;dy<=4;dy++)for(int dx=-4;dx<=4;dx++)
    if((dx||dy)&&game_walkable(&game,x+dx,y+dy))cells++;
   if(cells<24)continue;
   int dx=x-origin_x,dy=y-origin_y,score=(int)cells*4-dx*dx-dy*dy;
   if(score>best_score){best_score=score;bx=x;by=y;}
  }
  if(bx<0){perf_control[1]=2;for(;;){}}
  game.x=bx;game.y=by;game.target=-1;game.attack_wait=0;game.move_wait=0;
  for(unsigned i=0;i<MAX_ENEMIES;i++){
   game.enemies[i].alive=0;game.enemy_attack[i]=0;game_monster_reset((int)i);
  }
  unsigned n=0;
  /* Unique perimeter enumeration, nearest first. Every chosen tile passes
   * the same prop-aware walkability used by movement. */
  for(int radius=1;radius<=4&&n<24;radius++)
   for(int dy=-radius;dy<=radius&&n<24;dy++)for(int dx=-radius;dx<=radius&&n<24;dx++){
    if(dx!=-radius&&dx!=radius&&dy!=-radius&&dy!=radius)continue;
    int x=bx+dx,y=by+dy;if(!game_walkable(&game,x,y))continue;
    unsigned kind=(scene==13||COMBINED_BARRAGE(scene))?(n%3==0?MONSTER_BURNING_BOW:n%3==1?MONSTER_ADVOCATE:MONSTER_BLACK_KNIGHT):MONSTER_BLACK_KNIGHT;
    game.enemies[n]=(Enemy){x,y,30000,1,kind,30000};game.enemy_facing[n]=0;n++;
   }
  perf_control[7]=n;
  if(n!=24){perf_control[1]=2;for(;;){}}
 }
 if(scene>=8){hero_progress.level=50;item_effects.armor=250;}
 if(scene==8)game_spell_grant(SPELL_FIREWALL);
 if(scene==9||scene==11||scene==14)game_spell_grant(SPELL_CHAIN);
 if(scene==10)game_spell_grant(SPELL_FIREWALL);
 if(scene==12)game_spell_grant(SPELL_NOVA);
 if(COMBINED_BARRAGE(scene))game_spell_grant(scene==15?SPELL_FIREWALL:SPELL_CHAIN);
 active_game=session_hero=1;menu_mode=0;map_visible=0;map_init=1;map_last_area=-1;
 load_scene();reset_visuals();draw(0);reveal_scene();
 region_error=0;perf_control[1]=1;
}
static UI_FN void perf_update(void){
 /* Test-only survival/resources keep a 30s stress sample from ending early. */
 game.hp=30000;game.mana=30000;
 unsigned scene=perf_control[0];
 if(scene>=10)for(unsigned i=0;i<MAX_ENEMIES;i++)if(game.enemies[i].alive)game.enemies[i].hp=30000;
 if(scene>=8&&game.ticks-perf_control[2]>=20){
  perf_control[2]=game.ticks;
  if(scene==13||COMBINED_BARRAGE(scene)){
   /* Sustained hostile barrage uses the normal bounded pool and aiming. */
   for(unsigned i=0;i<24;i++)if(game.enemies[i].alive==1){
    if(game.enemies[i].kind==MONSTER_BURNING_BOW)game_monster_arrow(&game,i);
    else if(game.enemies[i].kind==MONSTER_ADVOCATE)game_monster_cast(&game,i,SPELL_FIREBALL);
   }
   if(COMBINED_BARRAGE(scene))game_spell_request(&game,scene==15?SPELL_FIREWALL:SPELL_CHAIN);
  }else game_spell_request(&game,scene==8||scene==10?SPELL_FIREWALL:scene==12?SPELL_NOVA:SPELL_CHAIN);
 }
 if(scene>=10&&perf_control[3]!=game.ticks){
  unsigned alive=0,active=0,arrows=0,bolts=0,actors=0,effects=0;
  for(unsigned i=0;i<MAX_ENEMIES;i++){alive+=!!game.enemies[i].alive;active+=game.enemies[i].alive==1;}
  for(unsigned i=0;i<MAX_ARROWS;i++)arrows+=!!game_arrows[i].life;
  for(unsigned i=0;i<MAX_SPELL_BOLTS;i++)bolts+=!!game_spell_bolts[i].cast;
  for(int i=0;i<object_count;i++){
   unsigned tile=objects[i].tile_size&1023;
   if(tile<704)actors++;
   else if((tile>=704&&tile<832)||(tile>=868&&tile<880)||(tile>=884&&tile<936))effects++;
  }
  perf_control[5]=(spell_casts&65535)|(arrows<<16)|(bolts<<24);
  perf_control[7]=(perf_control[7]&255)|(alive<<8)|(actors<<16)|(effects<<24);
  perf_control[6]=(perf_control[6]&0xffffff)|(active<<24);
 }else if(scene<10)perf_control[5]=spell_casts;
 perf_control[3]=game.ticks;perf_control[4]=game.x|((unsigned)game.y<<16);
 perf_control[6]=(scene>=10?perf_control[6]&0xff000000:0)|menu_mode|((unsigned)game.area<<8)|((unsigned)dungeon_level<<16);
}
