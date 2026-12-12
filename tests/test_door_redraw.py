"""Check door redraw coverage, stale ring aliases and overlay fallbacks without art."""
from pathlib import Path
import os
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"
dirty = (src / "prop_dirty.inc").read_text()
overlay = (src / "world_doors.inc").read_text()
program = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "render_coords.h"
#define THUMB_FN
#define UI_FN
enum { DUNGEON_ORIGIN=1280, PROP_DOOR_L=6, PROP_DOOR_R=7,
       PROP_L2_DOOR_L=48, PROP_L2_DOOR_R=49, PROP_L3_DOOR_L=50, PROP_L3_DOOR_R=51,
       PROP_L1DOORS_BASE=20, PROP_L2DOORS_BASE=97, PROP_L3DOORS_BASE=101, MAX_PROPS=1 };
typedef struct {uint8_t x,y,kind,state;} Prop;
typedef struct {Prop props[MAX_PROPS];} Game;
typedef struct {uint8_t occludes[542];} WorldArt;
static unsigned dungeon_level;
static unsigned world_door_region(void){return dungeon_level;}
static WorldArt art;
static const WorldArt *game_world_art(unsigned level){(void)level;return &art;}
static int ring_x[651],ring_y[651],hit[651],rect[4];
static void terrain_invalidate(unsigned i){hit[i]++;}
static void prop_mask_rect(int x,int y,int w,int h){rect[0]=x;rect[1]=y;rect[2]=w;rect[3]=h;}
""" + dirty[dirty.index("THUMB_FN static UI_FN int door_redraw("):dirty.index("static UI_FN void prop_frame_changed(")] + overlay[overlay.index("unsigned game_world_door_overlay("):overlay.index("void game_world_doors_overlay(")] + r"""
int main(void){
 const int kinds[]={6,7,48,49,50,51},frames[]={20,21,97,98,101,102};
 const unsigned closed[]={0,0,537,539,530,533},opened[]={0,0,12,16,537,540};
 for(int j=0;j<6;j++)for(int open=0;open<=1;open++){
  Game g={.props={{10,15,kinds[j],open}}};Prop *p=g.props;
  dungeon_level=j/2+1;
  if(j>=2){
   uint16_t tiles[6400]={0};uint8_t depth[6400]={0};int cell=p->y*80+p->x;
   unsigned next=open?opened[j]:closed[j];art.occludes[next]=1;
   tiles[cell]=open?closed[j]:opened[j];
   assert(game_world_door_overlay(&g,0,tiles,depth)==dungeon_level);
   assert(tiles[cell]==next&&depth[cell]==1);
   assert(!game_world_door_overlay(&g,0,tiles,depth));
   tiles[cell]=71;assert(!game_world_door_overlay(&g,0,tiles,depth)&&tiles[cell]==71);
   if(j<4){
    tiles[cell]=540+j-2;assert(!game_world_door_overlay(&g,0,tiles,depth)&&tiles[cell]==next);
   }
  }
  int old=frames[j]+2*!open,next=frames[j]+2*open;
  int left=150-(j==1?4:2),width=j<2?6:4,height=j<2?9:j<4?6:7,top=34-height;
  for(int offset=-16;offset<20;offset++){
   for(int x=left+offset;x<left+offset+31;x++)for(int y=top+offset;y<top+offset+21;y++){
    unsigned slot=render_slot(x,y);hit[slot]=0;ring_x[slot]=x;ring_y[slot]=y;
   }
   assert(!door_redraw(p,dungeon_level,255,next));
   assert(!door_redraw(p,dungeon_level,old,next+1));
   assert(door_redraw(p,dungeon_level,old,next));
   assert(rect[0]==8*left&&rect[1]==8*top&&rect[2]==8*width&&rect[3]==8*height);
   for(int x=left+offset;x<left+offset+31;x++)for(int y=top+offset;y<top+offset+21;y++){
    unsigned slot=render_slot(x,y);int inside=x>=left&&x<left+width&&y>=top&&y<34;
    assert(hit[slot]==inside&&ring_y[slot]==(inside?RING_INVALID:y));
   }
  }
 }
 puts("Door redraw: 6 orientations, both directions, 36 ring offsets and overlay fallbacks PASS");
}
"""
with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "test.c"
    binary = source.with_suffix("")
    source.write_text(program)
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Werror",
                    "-O2", "-I", src, source, "-o", binary], check=True)
    subprocess.run([binary], check=True)
