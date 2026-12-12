THUMB_FN static UI_FN void draw_spell_effects(unsigned frame){
 uint16_t arrows[MAX_ARROWS]={0},bolts[MAX_SPELL_BOLTS]={0};uint8_t effects[SPELL_EFFECT_VIEWS]={0};
 unsigned portal=spell_image(10,frame),shield=spell_image(11,0),phase=coop_active||game.paused?0:projectile_phase;
 EffectPlan plan={0};int x,y;
 unsigned red=0;int redx=0,redy=0;
 if(!game.area&&((dungeon_level==15&&quest_progress.stage[15]>=2)||(dungeon_level==REGION_VILE&&quest_progress.state[15]==3))){
  for(unsigned i=0;i<MAX_PROPS;i++)if(game.props[i].kind==PROP_VILE_ENTRY){red=spell_image(220,frame);redx=DUNGEON_ORIGIN+(game.props[i].x-game.props[i].y)*16;redy=72+(game.props[i].x+game.props[i].y)*8;break;}
 }
 if(red&&redx>=cam_x-32&&redx<=cam_x+272&&redy>=cam_y-16&&redy<=cam_y+208)effect_plan_spell(&plan,red);else red=0;
 /* Ensure persistent portal/shield pixels have their own identity. */
 for(unsigned owner=0;owner<4;owner++)if(game_spell_portal_at(&game,owner,&x,&y))effect_plan_spell(&plan,portal);
 unsigned shielded=game_spell_shielded(coop_active?coop_id:0)&&game.hp>0;if(shielded)effect_plan_add(&plan,shield);
 if(coop_active)for(unsigned p=0;p<4;p++)if((coop_members&(1u<<p))&&game_spell_shielded(p))effect_plan_add(&plan,shield);
 if(!game.area){
  for(unsigned i=0;i<MAX_ARROWS;i++)if(game_arrows[i].life){
   const Arrow *a=&game_arrows[i];if(a->owner==HOSTILE_TRAP_OWNER&&a->reserved==GAME_TRAP_LIGHTNING&&!(a->direction&HOSTILE_BURST))continue;
   unsigned spell=(a->direction&64)?a->fire:0;
   unsigned visual=spell?spell:((a->direction&(HOSTILE_PROJECTILE|HOSTILE_FARROW))==(HOSTILE_PROJECTILE|HOSTILE_FARROW)?SPELL_FIREBOLT:a->fire?1:a->lightning?3:0);
   int wx,wy;projectile_world(a,spell,&wx,&wy);if(wx<cam_x-32||wx>cam_x+272||wy<cam_y-16||wy>cam_y+208)continue;
   unsigned cls=visual==MONSTER_MISSILE_ACID?((a->direction&HOSTILE_BURST)?48:23+(a->direction&15)):visual==MONSTER_MISSILE_MAGMA?39+((a->direction&15)/2):spell_art_class(visual,(a->direction&HOSTILE_BURST)?0:a->vx,(a->direction&HOSTILE_BURST)?0:a->vy);
   arrows[i]=visual?spell_image(cls,frame):0xf000|(a->direction&15);effect_plan_add(&plan,arrows[i]);
  }
  if(game_spell_bolts_active())for(unsigned i=0;i<MAX_SPELL_BOLTS;i++){
   int wx,wy;unsigned spell=game_spell_bolt_world(i,projectile_phase,&wx,&wy);
   if(!spell||wx<cam_x-32||wx>cam_x+272||wy<cam_y-16||wy>cam_y+208)continue;
   bolts[i]=spell_image(spell_art_class(spell,game_spell_bolts[i].vx,game_spell_bolts[i].vy),frame);effect_plan_add(&plan,bolts[i]);
  }
  if(game_spell_effects_active())for(unsigned i=0;i<SPELL_EFFECT_VIEWS;i++){
   int wx,wy;unsigned spell=game_spell_effect_view_phase(i,phase,&wx,&wy);
   if(!spell||wx<cam_x-32||wx>cam_x+272||wy<cam_y-16||wy>cam_y+208)continue;
   effects[i]=(uint8_t)spell;effect_plan_spell(&plan,persistent_image(i,spell,frame));
  }
 }
 effect_plan_commit(&plan);
 for(unsigned i=0;i<MAX_ARROWS;i++)if(arrows[i]){
  const Arrow *a=&game_arrows[i];unsigned spell=(a->direction&64)?a->fire:0,tile=effect_plan_tile(&plan,arrows[i]);
  int wx,wy;projectile_world(a,spell,&wx,&wy);
  if((arrows[i]&0xf000)!=0xf000)add_spell_obj(wx,wy,tile,arrows[i]>>8);
  else if(tile!=EFFECT_TILE_NONE)add_obj(wx-cam_x-8,wy-cam_y-32,wy,tile,3,0,1);
 }
 for(unsigned i=0;i<MAX_SPELL_BOLTS;i++)if(bolts[i]){
  int wx,wy;unsigned spell=game_spell_bolt_world(i,projectile_phase,&wx,&wy);unsigned tile=effect_plan_tile(&plan,bolts[i]);
  if(spell==SPELL_LIGHTNING||spell==SPELL_CHAIN){const SpellBolt *a=&game_spell_bolts[i];int dx=(a->vx-a->vy)*16,dy=(a->vx+a->vy)*8;int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy,norm=ax>ay?ax:ay;if(!norm)norm=1;
   const SpellCast *cast=&game_spell_casts[a->cast-1];unsigned age=50; /* limited by traveled distance from the cast */
   age=(spell==SPELL_CHAIN?50:100)-cast->ticks;unsigned count=coop_active?1:age<4?age+1:4;
   for(unsigned n=0;n<count;n++)add_spell_obj(wx-dx*(int)(n*10)/norm,wy-dy*(int)(n*10)/norm,tile,bolts[i]>>8);
  }else add_spell_obj(wx,wy,tile,bolts[i]>>8);
 }
 for(unsigned i=0;i<SPELL_EFFECT_VIEWS;i++)if(effects[i]){
  int wx,wy;unsigned spell=game_spell_effect_view_phase(i,phase,&wx,&wy),key=persistent_image(i,spell,frame);
  draw_spell_image(&plan,wx,wy,key);
 }
 for(unsigned owner=0;owner<4;owner++)if(game_spell_portal_at(&game,owner,&x,&y))draw_spell_image(&plan,(game.area?1536:DUNGEON_ORIGIN)+(x-y)*16,(game.area?128:72)+(x+y)*8,portal);
 if(red)draw_spell_image(&plan,redx,redy,red);
 if(shielded)add_spell_obj(motion[0].x>>8,motion[0].y>>8,effect_plan_tile(&plan,shield),11);
 if(coop_active)for(unsigned p=0;p<4;p++)if(p!=coop_id&&(coop_members&(1u<<p))&&coop_players[p].hero.hp>0&&game_spell_shielded(p))add_spell_obj(coop_motion[p].x>>8,coop_motion[p].y>>8,effect_plan_tile(&plan,shield),11);
}
