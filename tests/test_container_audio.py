"""Exercise container commits and FIFO B dispatch without MPQ data or a ROM."""
import os
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"


def function(file, start):
    code = (src / file).read_text()
    pos = code.index(start)
    return code[pos:code.index("\n}", pos) + 2]


program = r"""
#include <assert.h>
#include <stdio.h>
#include "audio.h"
#include "coop.h"
#include "hazards.h"

/* Pick deterministic results without changing the placement or commit code. */
static Game game;
static PropLoot loot;
static unsigned blocked,has_trap,traps,explosions;
uint32_t campaign_seed,item_sound_events[2];
unsigned coop_active,coop_id,coop_turn,dungeon_level=1;
CoopPlayer coop_players[4];
QuestProgress quest_progress;
#define game_environment_use(...) 0
#define game_late_use(...) 0
#define game_mushroom_use(...) 0
#define game_finale_use(...) 0
#define game_region_floor(...) 0
#define game_king_use(...) 0
#define game_banner_use(...) 0
#define game_quest_extra_use(...) 0
#define game_quest_valor_use(...) 0
#define game_prop_trapped(...) has_trap
#define game_wall_trap_linked(...) 0
#define game_prop_loot(g,i,out) (*(out)=loot)
#define monster_space(...) (!blocked)
#define game_pack_forget(...) ((void)0)
#define game_monster_reset(...) ((void)0)
#define game_monster_hp(...) 10
#define game_activate_nearby(...) ((void)0)
#define game_item_space(...) (!blocked)
#define item_seed(x) (x)
#define item_create(k,seed_arg) ((Item){.kind=(k)})
#define item_sound_kind(it) ((it)->kind)
#define item_generate_magic(...) ((void)0)
#define game_drop_put(...) ((void)0)
#define game_trap_fire(...) (++traps)
#define game_hazard_sound(type) (explosions+=(type))
#define game_trap_hit_cell(...) ((void)0)

/* Stand in for registers, sample data and elapsed time. The actual mixer
 * scheduler decides whether to mix, defer, interrupt or suppress a sound. */
enum { CONTAINER_AUDIO_SARC,CONTAINER_AUDIO_BARREL,CONTAINER_AUDIO_CHEST,CONTAINER_AUDIO_COUNT,
       CONTAINER_EFFECT_BASE=226,ITEM_GRAB_EFFECT=223 };
static struct {unsigned length;} effects[229];
/* Ordinary item bindings from the release item_audio.h. */
static const unsigned item_audio_ids[2][ITEM_COUNT]={
    {[ITEM_GOLD]=26,[ITEM_MANA]=27,[ITEM_SHORT_BOW]=29,[ITEM_DAGGER]=28,[ITEM_SHORT_SWORD]=28},
    {[ITEM_MANA]=34,[ITEM_DAGGER]=35}};
static unsigned active=1,speech_length,effect_id,effect_length,effect_priority,effect_started;
static unsigned item_id,item_started,item_length;
static uint32_t item_pending[2];
static unsigned reg,cow_reply,effect_dma,mixed_until,audio_last_effect,audio_effect_count;
unsigned audio_effects_enabled=1;
#define R16(x) reg
#define R32(x) reg
#define sound_control(x) (x)
#define clock_samples() 0
#define effect_clock(x) (x)
#define effects_feed(x) ((void)0)
#define gold_clock_start(x) ((void)0)
#define gold_clock_stop() ((void)0)
#define audio_speech_start(...) ((void)0)
#define UI_FN
""" + "\n".join([
    function("items.c", "void game_item_sound("),
    function("objects.c", "static int explode_barrels("),
    function("objects.c", "uint8_t container_audio_pending;"),
    function("audio.c", "static void effect_play("),
    function("audio.c", "void audio_update("),
    function("audio.c", "void audio_effect("),
    function("audio.c", "void audio_container("),
    function("audio.c", "void audio_queue_item("),
    function("gba_mode0.c", "static UI_FN void item_sound_update("),
]) + r"""
static void setup(unsigned kind,int monster,unsigned count){
 game=(Game){0};game.props[0]=(Prop){12,12,kind,0};
 game.x=coop_players[0].x=12;game.y=coop_players[0].y=13;
 loot=(PropLoot){.count=count,.monster=monster};
 effect_length=item_length=audio_effect_count=blocked=has_trap=0;
 assert(!container_audio_pending&&!item_pending[0]&&!item_pending[1]);
}
static void check_loot(unsigned count,unsigned a,unsigned b,unsigned c){
 setup(count>2?PROP_CHEST_LARGE:PROP_CHEST_MEDIUM,-1,count);
 loot.items[0]=a;loot.items[1]=b;loot.items[2]=c;
 assert(game_open_prop(&game,0));item_sound_update();
 assert(effect_length&&effect_id==228);
 if(coop_active)assert(!item_length);
 effect_length=0;
 for(unsigned i=0;i<count;i++){
  audio_update();
  assert(item_length&&item_id==item_audio_ids[0][loot.items[i]]);
  item_length=0;
 }
 item_sound_update();audio_update();
 assert(!item_length&&!item_pending[0]&&audio_effect_count==1+count);
}
int main(void){
 for(unsigned i=0;i<229;i++)effects[i].length=100;
 for(coop_active=0;coop_active<=1;coop_active++){
  check_loot(1,ITEM_DAGGER,0,0);
  check_loot(1,ITEM_MANA,0,0);
  /* The medium chest that exposed the missing sword sound emitted 43, 2. */
  check_loot(2,ITEM_DAGGER,ITEM_MANA,0);
  check_loot(2,ITEM_MANA,ITEM_DAGGER,0);
  check_loot(3,ITEM_DAGGER,ITEM_MANA,ITEM_GOLD);
  /* More than one loot source on the same tick can exceed a large chest.
   * Keep the first three item kinds. The fourth must not replace any. */
  setup(PROP_CHEST,-1,0);
  const unsigned burst[]={ITEM_DAGGER,ITEM_MANA,ITEM_GOLD,ITEM_SHORT_BOW};
  for(unsigned n=0;n<4;n++)game_item_sound(&game,burst[n],0,12,12);
  item_sound_update();
  for(unsigned n=0;n<3;n++){
   assert(item_length&&item_id==item_audio_ids[0][burst[n]]);
   item_length=0;audio_update();
  }
  assert(!item_length&&!item_pending[0]&&audio_effect_count==3);
  /* Two blades share an effect. The second must not delay the potion. */
  setup(PROP_CHEST_LARGE,-1,3);
  loot.items[0]=ITEM_DAGGER;loot.items[1]=ITEM_SHORT_SWORD;loot.items[2]=ITEM_MANA;
  assert(game_open_prop(&game,0));item_sound_update();
  effect_length=0;audio_update();assert(item_length&&item_id==28);
  item_length=0;audio_update();assert(item_length&&item_id==27);
  item_length=0;audio_update();assert(!item_length&&audio_effect_count==3);
 }
 coop_active=0;
 /* While the item voice is busy, a later frame must not replace its queue.
  * A local pickup still has priority, without discarding the drops. */
 setup(PROP_CHEST,-1,0);item_id=26;item_length=100;
 game_item_sound(&game,ITEM_DAGGER,0,12,12);item_sound_update();
 game_item_sound(&game,ITEM_MANA,0,12,12);item_sound_update();
 game_item_sound(&game,ITEM_SOUND_GRAB,1,12,12);item_sound_update();
 assert(!audio_effect_count);
 item_length=0;audio_update();assert(item_length&&item_id==ITEM_GRAB_EFFECT);
 item_length=0;audio_update();assert(item_length&&item_id==28);
 item_length=0;audio_update();assert(item_length&&item_id==27);
 item_length=0;audio_update();assert(!item_length&&audio_effect_count==3);
 const unsigned kinds[]={PROP_SARC,PROP_BARREL,PROP_CHEST,PROP_CHEST_MEDIUM,PROP_CHEST_LARGE};
 for(unsigned n=0;n<5;n++)for(unsigned drops=0;drops<=1;drops++)for(coop_active=0;coop_active<=1;coop_active++){
  setup(kinds[n],-1,drops);
  audio_effect(0,1); /* Preceding attack swing. */
  assert(game_open_prop(&game,0));item_sound_update();
  assert(effect_id==226+(n<2?n:2)&&effect_priority==4&&effect_length);
  assert(!!item_length==(drops&&!coop_active)&&!!item_pending[0]==(drops&&coop_active));
  effect_length=0;audio_update();
  assert(!!item_length==drops&&!item_pending[0]);
  assert(!game_open_prop(&game,0));item_sound_update();
  assert(!container_audio_pending&&audio_effect_count==2+drops);
 }
 coop_active=0;
 setup(PROP_SARC,1,0);blocked=1;
 assert(!game_open_prop(&game,0)&&!container_audio_pending&&!game.props[0].state);
 blocked=0;assert(game_open_prop(&game,0));item_sound_update();
 assert(effect_id==226&&game.enemies[0].alive);
 setup(PROP_CHEST_LARGE,-1,3);blocked=1;
 assert(!game_open_prop(&game,0)&&!container_audio_pending&&!game.props[0].state);
 blocked=0;has_trap=1;assert(game_open_prop(&game,0));item_sound_update();
 assert(traps==1&&effect_id==228&&item_length&&audio_effect_count==2);
 setup(PROP_EXPLOSIVE_BARREL,-1,0);
 assert(game_open_prop(&game,0)&&explosions==1&&!container_audio_pending);
 setup(PROP_DOOR_L,-1,0);
 assert(game_open_prop(&game,0)&&!container_audio_pending);
 setup(PROP_BARREL,-1,0);audio_effect(220,6);
 assert(game_open_prop(&game,0));item_sound_update();
 assert(effect_id==220&&audio_effect_count==1);
 setup(PROP_CHEST_MEDIUM,-1,2);audio_effects_enabled=0;
 loot.items[0]=ITEM_DAGGER;loot.items[1]=ITEM_MANA;
 assert(game_open_prop(&game,0));item_sound_update();audio_effects_enabled=1;item_sound_update();
 audio_update();assert(!audio_effect_count&&!container_audio_pending&&!item_pending[0]);
 coop_active=1;setup(PROP_SARC,-1,0);
 game.props[1]=(Prop){13,12,PROP_BARREL,0};
 assert(game_open_prop(&game,0)&&game_open_prop(&game,1));item_sound_update();
 assert(effect_id==226&&audio_effect_count==1&&container_audio_pending);
 item_sound_update();assert(audio_effect_count==1);
 effect_length=0;item_sound_update();
 assert(effect_id==227&&audio_effect_count==2&&!container_audio_pending);
 setup(PROP_CHEST,-1,0);item_length=100;
 assert(game_open_prop(&game,0));item_sound_update();
 assert(!audio_effect_count&&container_audio_pending);
 item_length=0;item_sound_update();
 assert(effect_id==228&&audio_effect_count==1&&!container_audio_pending);
 puts("PASS: 5 containers, simultaneous openings, solo/co-op dagger and potion order, busy voice, traps, priority and mute");
}
"""

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    # A clean source checkout has no generated art or MPQ headers.
    (work / "src").mkdir()
    (work / "generated").mkdir()
    (work / "generated/item_kinds.h").write_text(
        "enum { ITEM_GOLD=0, ITEM_MANA=2, ITEM_SHORT_SWORD=4, ITEM_SHORT_BOW=8, ITEM_DAGGER=43, ITEM_COUNT=105 };\n")
    (work / "generated/monster71_meta.h").write_text(
        "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW };\n"
        "static const unsigned char monster71_ai[242]={0};\n")
    source = work / "check.c"
    source.write_text(program)
    binary = work / "check"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-DGRAPHICS_ASSETS",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    "-I", src, "-I", work / "src", source, "-o", binary], check=True)
    subprocess.run([binary], check=True)
