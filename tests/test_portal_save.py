"""Host check for the coordinates staged by solo travel and portal retry."""
import os
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"


def section(file, start, stop):
    text = (src / file).read_text()
    first = text.index(start)
    return text[first:text.index(stop, first)]


program = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "game.h"
#include "motion.h"
#include "shop.h"
#include "flash.h"
#include "prop_archive.h"
#define UI_FN
#define abs_i abs
#define loading_begin(...) ((void)0)
#define audio_stop() ((void)0)
#define town_drops_apply(...) ((void)0)
#define game_quest_init(...) ((void)0)
#define save_metadata() (save_buffer.quests=quest_progress)
#define save_prepare_shops(...) 1
#define game_monster_hp_archive(kind,hp) 255
#define game_monster_hp_unarchive(kind,code) 0
#define game_monster_hp(...) 0
#define game_explore_export(...) ((void)0)
#define game_explore_import(...) ((void)0)
#define game_explore_reset() ((void)0)
#define game_get_character(g,h) ((h)->hp=(g)->hp)
#define game_apply_character(g,h) ((g)->hp=(h)->hp)
#define game_unique_restore(...) ((void)0)
#define game_quest_town(...) ((void)0)
#define game_shortcut_mask() 7
#define game_shortcut_spawn(g) ((g)->x=17,(g)->y=19)
#define coop_request_region(...) 1
static unsigned region_error,region_shortcut,raw_base[4],occupied;
static uint64_t load_buffer[2048],town_map[20000];
unsigned dungeon_level=4,coop_active,coop_campaign_active;
uint32_t coop_campaign_epoch;
SmithStock town_smith,town_other[VENDOR_COUNT-1];
PremiumRows town_premium;
QuestProgress quest_progress;
int game_walkable(const Game *g,int x,int y){
 return g->area||((unsigned)x<MAP_W&&(unsigned)y<MAP_H&&g->map[y][x]);
}
static void floor_generate(Game *s,unsigned level){
 *s=(Game){.x=12,.y=14};s->map[14][12]=2;
 if(level<=4){s->x+=2;s->y+=2;}
 s->map[25][32]=1;s->map[24][32]=occupied!=2;
}
""" + section("menu.inc", "#define SAVE_VERSION", "static UI_FN uint32_t saved_history") + section(
    "menu.inc", '#include "floor_validate.inc"', "static UI_FN int save_metadata_valid"
) + r"""
static int save_metadata_valid(const SaveMeta *m){
 return m->hero.hp>0&&m->location.reserved>=1&&m->location.reserved<=SAVE_FLOORS;
}
""" + section("menu.inc", "static UI_FN int save_accept", "static UI_FN void floor_generate") + section(
    "menu.inc", "static UI_FN int archive_write", "static UI_FN int save_write"
) + section("menu.inc", "static UI_FN void save_player_position", "static UI_FN int save_prepare_shops") + section(
    "menu.inc", "static UI_FN int region_prepare_metadata", "static UI_FN void menu_clear"
) + section(
    "spells.c", "static struct {uint8_t floor,x,y;} portal", "static const int8_t dx8"
) + section("spells.c", "void game_spell_portal_consume", "unsigned game_spell_frames") + r"""
static void check(const Game *g,int area,int x,int y){
 memset(&save_buffer,0,sizeof(save_buffer));assert(save_read());
 SaveMeta committed;memcpy(&committed,&save_buffer,sizeof(committed));
 assert(g->area==area&&g->x==x&&g->y==y);
 assert(committed.location.area==area&&committed.location.reserved==dungeon_level);
 assert(committed.location.x==x&&committed.location.y==y);
 int px=((area?1536:DUNGEON_ORIGIN)+(x-y)*16)*256;
 int py=((area?128:72)+(x+y)*8)*256;
 Motion m=committed.player;
 assert(m.x==px&&m.sx==px&&m.tx==px&&m.y==py&&m.sy==py&&m.ty==py);
}
int main(void){
 memset(flash_test_bytes,255,FLASH_BYTES);
 Game g={.hp=1};assert(game_region_town(&g,1));assert(game_region_floor(&g,4));
 assert(game_region_floor(&g,5));check(&g,0,12,14);
 for(occupied=0;occupied<2;occupied++){
  portal[0].floor=5;portal[0].x=g.x=32;portal[0].y=g.y=25;
  if(occupied)g.enemies[0]=(Enemy){.x=32,.y=25,.hp=20,.alive=2};
  unsigned before=coop_campaign_epoch;
  assert(game_spell_portal_use(&g));check(&g,1,58,41);
  assert(coop_campaign_epoch==before+1&&portal[0].floor==5);
  flash_test_budget=30;assert(game_spell_portal_use(&g));check(&g,1,58,41);
  assert(coop_campaign_epoch==before+1&&portal[0].floor==5);
  flash_test_budget=-1;assert(game_spell_portal_use(&g));check(&g,0,32,25-occupied);
  assert(coop_campaign_epoch==before+2&&!portal[0].floor);
 }
 portal[0].floor=5;portal[0].x=g.x=32;portal[0].y=g.y=25;
 assert(game_spell_portal_use(&g));unsigned before=coop_campaign_epoch;
 assert(game_spell_portal_use(&g));check(&g,1,58,41);
 assert(region_error&&coop_campaign_epoch==before&&portal[0].floor==5);
 assert(!game_region_portal(&g,5,MAP_W,0)&&!game_region_portal(&g,5,0,-1));
 assert(game_region_floor(&g,4));check(&g,0,14,16);
 assert(game_region_floor(&g,5));check(&g,0,12,14);
 assert(game_region_shortcut(&g,5));check(&g,1,49,22);
 assert(game_region_shortcut(&g,5));check(&g,0,17,19);
 assert(game_region_town(&g,0));check(&g,1,25,31);
 assert(game_region_town(&g,1));check(&g,1,75,68);
 /* A failed metadata guard must precede every flash write, even on travel. */
 static uint8_t image_before[FLASH_BYTES];memcpy(image_before,flash_test_bytes,sizeof(image_before));
 unsigned generation=coop_campaign_epoch;
 g.hp=0;
 assert(!game_region_floor(&g,5)&&region_error&&g.area&&coop_campaign_epoch==generation);
 assert(!memcmp(image_before,flash_test_bytes,sizeof(image_before)));
 assert(save_read());
 save_buffer.outgoing.enemies[0].position[0]=MAP_W;
 assert(!archive_write(5,0,0));
 save_buffer.floor.enemies[0].position[0]=MAP_W;
 assert(!archive_write(0,5,0));
 assert(!memcmp(image_before,flash_test_bytes,sizeof(image_before)));
 puts("PASS: portal location and motion, retry, occupied tiles, stairs and shortcuts");
}
"""

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / "src").mkdir()
    (work / "generated").mkdir()
    (work / "generated/item_kinds.h").write_text("enum { ITEM_COUNT=200 };\n")
    (work / "generated/monster71_meta.h").write_text(
        "enum { MONSTER_AI_BAT, MONSTER_AI_SNAKE, MONSTER_AI_SKELBOW, MONSTER_AI_GOATBOW };\n"
        "static const unsigned char monster71_ai[242]={0};\n")
    (work / "check.c").write_text(program)
    subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-O2", "-DGRAPHICS_ASSETS",
                    "-DFLASH_HOST_TEST", "-fno-strict-aliasing", "-Wno-attributes", "-I", src, "-I", work / "src",
                    work / "check.c", src / "flash.c", "-o", work / "check"], check=True)
    subprocess.run([work / "check"], check=True)
