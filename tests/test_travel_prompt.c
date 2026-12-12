/* Service stubs retain the real Game layout and production decision code. */
static Game game;
static QuestProgress quest_progress;
static unsigned dungeon_level,coop_active,coop_test;
static int support,portal,shortcut,item,recent,environment,campaign,prop_fallback,npc_result;
static int transition,npc_calls,highlighted_drop=-1,info_count,checks;
static char panel[512];
static int abs_i(int a){return a<0?-a:a;}
static int game_spell_player_target(const Game*g){return support;}
static int game_spell_portal_target(const Game*g){return portal;}
static int game_spell_portal_destination(int n){return 5;}
static int game_spell_portal_use(Game*g){transition=100;return 1;}
static int game_shortcut_target(const Game*g){return shortcut;}
static int game_item_target(const Game*g){return item;}
static const Drop*game_drop_notice(const Game*g){return recent?g->drops:0;}
static const char*game_environment_notice(unsigned n){return environment?"NOTICE":0;}
static int game_spell_supported(unsigned n){return n==1;}
static int game_campaign_layout(void){return campaign;}
static int game_region_floor(Game*g,unsigned n){transition=(int)n;return 1;}
static int game_region_shortcut(Game*g,unsigned n){transition=(int)n;return 1;}
static void game_enter_town(Game*g,int n){transition=101;}
static void game_enter_dungeon(Game*g){transition=1;}
static int game_late_use(Game*g,unsigned n){transition=REGION_BONE;return 1;}
static int game_finale_use(Game*g,unsigned n){transition=dungeon_level==15?REGION_VILE:15;return 1;}
static int npc_talk(Game*g){npc_calls++;return npc_result;}
static int game_quest_entry_target(const Game*g);
static int game_travel_prompt(const Game*g);
static void info_reset(void){panel[0]=0;info_count=0;}
static void info_add(const char*s){strcat(panel,s);strcat(panel,"|");info_count++;}
static void info_value(const char*s,unsigned n){char b[80];snprintf(b,sizeof(b),"%s%u",s,n);info_add(b);}
static void info_render(void){}
static void info_player(unsigned n){info_add("PLAYER");}
static void info_monster(unsigned n){info_add("MONSTER");}
static void info_prop(unsigned n){info_add("PROP");}
typedef struct {uint8_t kind,flags;}Item;
enum {ITEM_BOOK_FIRE=1};
static Item item_from_drop(const Drop*d){return(Item){0};}
static void info_item(const Item*i,unsigned n){info_add("ITEM");}
static int nearby_npc(void){return -1;}
static const char*const npc_names[]={"NPC"};
static int game_prop_target(const Game*g){return prop_fallback;}
static int game_prop_is_door(unsigned k){return k==PROP_DOOR_L||k==PROP_DOOR_R;}
static int game_prop_direction(const Game*g,int i){return 0;}
static int game_ranged_target(const Game*g,int manual){return -1;}
/* PRODUCTION INSERT */
static void setup(void){
 memset(&game,0,sizeof(game));memset(&quest_progress,0,sizeof(quest_progress));
 game.hp=100;game.x=game.y=20;game.target=game.swing_target=-1;game.down_x=game.down_y=20;
 dungeon_level=5;coop_active=coop_test;support=portal=item=prop_fallback=-1;
 recent=environment=shortcut=npc_result=transition=npc_calls=0;campaign=1;highlighted_drop=-1;
}
static void expect(int prompt,const char*message,int moved){
 checks++;assert(game_travel_prompt(&game)==prompt);info_world();
 if(message)assert(strstr(panel,message));
 game_try_travel(&game);assert(transition==moved);
}
int main(void){
 for(unsigned coop=0;coop<2;coop++){
  coop_test=coop;
  setup();coop_active=coop;expect(TRAVEL_DOWN,"DOWN TO LEVEL 6",6);
  setup();game.enemies[0].alive=1;game.target=0;expect(TRAVEL_NONE,"MONSTER",0);
  setup();game.enemies[0].alive=1;game.attack_wait=2;game.swing_target=0;expect(TRAVEL_NONE,"MONSTER",0);
  setup();game.attack_wait=2;game.swing_target=-68;expect(TRAVEL_DOWN,"DOWN TO LEVEL",0);
  for(unsigned open=0;open<2;open++){
   setup();game.props[0]=(Prop){20,20,PROP_DOOR_L,open};game.target=-2;expect(TRAVEL_NONE,"PROP",0);
   setup();game.props[0]=(Prop){20,20,PROP_DOOR_R,open};game.target=-2;expect(TRAVEL_NONE,"PROP",0);
  }
  setup();game.target=TARGET_ITEM;item=0;expect(TRAVEL_NONE,"ITEM",0);
  setup();recent=1;expect(TRAVEL_NONE,"ITEM",0);
  setup();support=1;expect(TRAVEL_NONE,"PLAYER",0);
  setup();game.pickup_notice_ticks=1;game.pickup_notice=GAME_BOOK_NOTICE_BASE+1;expect(TRAVEL_NONE,"ITEM",0);
  setup();game.pickup_notice_ticks=1;environment=1;expect(TRAVEL_NONE,"NOTICE",0);
  setup();portal=0;expect(TRAVEL_PORTAL,"TOWN PORTAL",100);
  setup();portal=0;recent=1;game.target=TARGET_PORTAL;expect(TRAVEL_PORTAL,"TOWN PORTAL",100);
  setup();shortcut=9;expect(TRAVEL_SHORTCUT,"UP TO TOWN",9);
  setup();game.map[20][20]=2;expect(TRAVEL_UP,"UP TO LEVEL 4",4);
  setup();game.map[20][20]=2;dungeon_level=1;expect(TRAVEL_UP,"UP TO TOWN",101);
  setup();dungeon_level=15;expect(TRAVEL_LOCKED,"DEFEAT LAZARUS FIRST",0);
  setup();dungeon_level=15;quest_progress.state[15]=3;expect(TRAVEL_DOWN,"DOWN TO LEVEL 16",16);
  setup();dungeon_level=16;expect(TRAVEL_UNAVAILABLE,"LOWER FLOORS NOT READY",0);
  setup();game.area=1;game.x=25;game.y=29;expect(TRAVEL_DUNGEON,"DOWN TO DUNGEON",1);
  setup();game.area=1;game.x=25;game.y=29;recent=1;expect(TRAVEL_NONE,"ITEM",0);
 }
 for(unsigned q=0;q<4;q++)for(unsigned ready=0;ready<2;ready++){
  setup();game.down_x=0;
  static const unsigned level[]={2,3,6,15},kind[]={PROP_WATER_ENTRY,PROP_KING_ENTRY,PROP_BONE_ENTRY,PROP_VILE_ENTRY},dest[]={REGION_WATER,REGION_KING,REGION_BONE,REGION_VILE};
  dungeon_level=level[q];game.props[0]=(Prop){20,20,kind[q],0};
  quest_progress.state[13]=quest_progress.state[12]=ready;quest_progress.stage[14]=ready;quest_progress.stage[15]=ready*2;
  expect(ready?TRAVEL_QUEST:TRAVEL_NONE,0,ready?(int)dest[q]:0);
  transition=0;game.x++;assert(game_quest_entry_target(&game)==(ready&&q<2?0:-1));checks++;
  game.x++;assert(game_quest_entry_target(&game)==-1);checks++;
 }
 setup();dungeon_level=REGION_VILE;quest_progress.state[15]=3;game.props[0]=(Prop){20,20,PROP_VILE_ENTRY,0};expect(TRAVEL_QUEST,"PROP",15);
 setup();game.down_x=0;npc_result=1;assert(game_try_travel(&game)==1);assert(npc_calls==1&&transition==0);checks++;
 /* A press while a notice is visible cannot enter when that notice expires. */
 setup();game.pickup_notice_ticks=1;environment=1;int captured=game_travel_prompt(&game);game.pickup_notice_ticks--;
 if(captured==game_travel_prompt(&game))game_try_travel(&game);
 assert(!transition);checks++;
 printf("Travel prompt/HUD/quest checks PASS (%d cases)\n",checks);return 0;
}
