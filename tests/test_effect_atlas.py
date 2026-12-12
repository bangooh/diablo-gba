"""Check production tile placement against a fresh first-fit scan for each image."""
from pathlib import Path
import os
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"
renderer = (src / "gba_mode0.c").read_text()
begin = renderer.index("static UI_FN void effect_plan_commit(")
commit = renderer[begin:renderer.index("\n}", begin) + 2]
program = r"""
#include "effect_tiles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define UI_FN
static struct { int area; } game;
typedef struct { uint16_t keys[48],tiles[48]; unsigned count; } EffectPlan;
static struct { unsigned size,small,large; } spell_effect_geometry[48];
static uint32_t spell_arrow_tiles[16][1],spell_large_tiles[48][1],spell_small_tiles[48][1];
static unsigned writes, occupied[48];
static unsigned effect_tiles_place(const uint32_t *pixels,unsigned slot,unsigned blocks){
    unsigned i=writes++;
    assert(i<48 && slot+blocks<=(game.area?16:48));
    assert(!game.area || slot>=6);
    assert(pixels==(blocks==4?spell_large_tiles[i]:spell_small_tiles[i]));
    for(unsigned j=0;j<blocks;j++){
        assert(!occupied[slot+j]++);
        assert(effect_tile_address(slot+j)==effect_tile_address(slot)+4*j);
    }
    return effect_tile_address(slot);
}
""" + commit + r"""
static void check(unsigned n,uint64_t bits){
    EffectPlan plan={.count=n};
    unsigned expected[48]={0},taken[48]={0},large[48]={0};
    unsigned limit=game.area?16:48,first=game.area?6:0,room=(limit-first-n)/3;
    if(room>(game.area?2:11))room=game.area?2:11;
    for(unsigned i=0;i<n;i++){
        plan.keys[i]=(i<<8)|1;
        spell_effect_geometry[i].large=spell_effect_geometry[i].small=i;
        spell_effect_geometry[i].size=(bits>>i)&1?32:16;
        if(room&&spell_effect_geometry[i].size==32){large[i]=1;room--;}
    }
    for(int big=1;big>=0;big--)for(unsigned i=0;i<n;i++)if((int)large[i]==big){
        unsigned blocks=big?4:1;
        for(unsigned j=first;j+blocks<=limit;j++){
            unsigned k=0;
            while(k<blocks&&!taken[j+k]&&effect_tile_address(j+k)==effect_tile_address(j)+4*k)k++;
            if(k!=blocks)continue;
            for(k=0;k<blocks;k++)taken[j+k]=1;
            expected[i]=effect_tile_address(j)|(big?0x4000:0);
            break;
        }
        assert(expected[i]);
    }
    memset(occupied,0,sizeof occupied);writes=0;
    effect_plan_commit(&plan);
    assert(writes==n);
    for(unsigned i=0;i<n;i++)assert(plan.tiles[i]==expected[i]);
}
int main(void){
    uint64_t bits=0x120979u;
    unsigned cases=0;
    for(game.area=0;game.area<2;game.area++)for(unsigned n=0;n<=(game.area?10:48);n++){
        check(n,0);check(n,~0ull);cases+=2;
        for(unsigned j=0;j<(n<=10?1u<<n:1024);j++){
            bits^=bits<<13;bits^=bits>>7;bits^=bits<<17;
            check(n,n<=10?j:bits);cases++;
        }
    }
    printf("Effect atlas: %u first-fit plans, tile positions and source images match\n",cases);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "atlas"
    subprocess.run([os.environ.get("CC","cc"), "-std=c11", "-O2", "-fsanitize=undefined",
                    "-fno-sanitize-recover=all", "-I", src, "-x", "c", "-", "-o", exe],
                   input=program, text=True, check=True)
    subprocess.run([exe], check=True)
