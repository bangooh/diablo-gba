"""Check the bounded effect scan and fire wall image keys against the full scan."""
from pathlib import Path
import os
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"
effects = (src / "spell_effects.inc").read_text()
renderer = (src / "gba_mode0.c").read_text()

# Compile the actual view and image routines without linking the generated art.
state = effects[:effects.index("static EFFECT_FN void apocalypse_queue(")]
views = effects[effects.index("unsigned game_spell_effects_active("):effects.index("static void effects_reset(")]
start = renderer.index("static UI_FN unsigned spell_image(")
image = renderer[start:renderer.index("\n", start)]
start = renderer.index("static UI_FN unsigned persistent_image(")
persistent_image = renderer[start:renderer.index("\n}", start) + 2]
program = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct Game Game;
typedef struct HeroProgress HeroProgress;
#include "spells.h"
#define UI_FN
enum { MAP_W=80, MAP_H=80, MAX_ENEMIES=112, DUNGEON_ORIGIN=1280 };
static const int8_t dx8[8]={1,0,-1,-1,-1,0,1,1},dy8[8]={1,1,1,0,-1,-1,-1,0};
static uint8_t effect_mask;
static const uint8_t spell_effect_class[SPELL_MAX+1]={[SPELL_FIREWALL]=2,[SPELL_NOVA]=1};
static struct { unsigned frames; } spell_effect_geometry[3]={{1},{7},{11}};
""" + "\n".join([state, views, image, persistent_image]) + r"""
static unsigned old_image(unsigned index,unsigned spell,unsigned clock){
    unsigned growth=spell==SPELL_FIREWALL?game_spell_firewall_stage(index):0;
    if(growth)return (22<<8)|growth;
    unsigned frame=0,cls=game_spell_effect_pose(index,clock,&frame);
    return cls?(cls<<8)|(frame+1):spell_image(spell_effect_class[spell],clock);
}
static unsigned check_scans(void){
    unsigned scans=0;
    static const unsigned spells[]={0,SPELL_STONE,SPELL_GOLEM,SPELL_FLASH,SPELL_FIREBALL,
                                    SPELL_RESURRECT,SPELL_GUARDIAN,SPELL_FIREWALL};
    for(unsigned i=0;i<PERSISTENT_SLOTS;i++)
        persistent[i]=(PersistentSpell){.spell=spells[i%8],.ticks=7,.x=i,.y=2*i,.reserved=8,.delay=3};
    /* Include stale masks and holes in both pools, including a live last slot. */
    for(unsigned waves=0;waves<16;waves++){
        unsigned end=PERSISTENT_SLOTS;
        for(unsigned i=0;i<NOVA_SLOTS;i++){
            nova_waves[i]=(NovaWave){.x=40,.y=40,.age=(waves>>i)&1?1+2*i:0};
            if(nova_waves[i].age)end=PERSISTENT_SLOTS+16*(i+1);
        }
        for(unsigned active=0;active<16;active++){
            for(unsigned i=0;i<APOCALYPSE_VIEWS;i++)
                apocalypse.active[i]=((active>>i)&1)?1+i*MAP_W:0;
            for(unsigned live=0;live<2;live++)for(unsigned mask=0;mask<128;mask++){
                apocalypse.ticks=live?1+mask%15:0;
                effect_mask=mask;
                unsigned limit=game_spell_effect_view_limit();
                assert(limit==((mask&126)?(live?SPELL_EFFECT_VIEWS:end):0));
                for(unsigned phase=0;phase<3;phase++){
                    for(unsigned i=0;i<SPELL_EFFECT_VIEWS;i++){
                        int x,y;
                        unsigned spell=(mask&126)?game_spell_effect_view_phase(i,phase,&x,&y):0;
                        if(!spell)continue;
                        assert(i<limit);
                        assert(persistent_image(i,spell,mask)==old_image(i,spell,mask));
                    }
                    scans++;
                }
            }
        }
    }
    return scans;
}
static unsigned check_walls(void){
    static const unsigned clocks[]={0,1,2,3,4,29,30,32,33,34,255,65536,UINT32_MAX};
    unsigned keys=0;
    for(unsigned i=0;i<PERSISTENT_SLOTS;i++)for(unsigned level=0;level<=15;level++){
        /* Cover creation, the transition to mature frames, fade, and zero. */
        for(unsigned ticks=0;ticks<=(10+level)*16+1;ticks++){
            persistent[i]=(PersistentSpell){.spell=SPELL_FIREWALL,.level=level,.ticks=ticks};
            for(unsigned j=0;j<sizeof clocks/sizeof clocks[0];j++){
                unsigned clock=clocks[j];
                assert(persistent_image(i,SPELL_FIREWALL,clock)==old_image(i,SPELL_FIREWALL,clock));
                keys++;
            }
        }
    }
    return keys;
}
int main(void){
    unsigned scans=check_scans(),keys=check_walls();
    printf("Effect bounds: %u full scans and %u fire wall keys match\n",scans,keys);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "effect_limit"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-fsanitize=undefined",
                    "-fno-sanitize-recover=all", "-I", src, "-x", "c", "-", "-o", exe],
                   input=program, text=True, check=True)
    subprocess.run([exe], check=True)
