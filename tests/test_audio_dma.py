"""Exercise the real FIFO B scheduler, timer handoff and PCM mixer without assets."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

src = Path(__file__).resolve().parents[1] / "game-source/src"
sys.path.insert(0, str(src.parent / "tools"))
from pack_audio_gains import EFFECTS_PERMILLE, effects_scale, render, scale
from pack_audio_hq import quantize

for vol in EFFECTS_PERMILLE:
    row = [effects_scale(v, vol) for v in range(-256, 256)]
    assert min(row) >= -128 and max(row) <= 127 and row == sorted(row)
    if vol <= 1000:
        assert row == [scale(v, vol) for v in range(-256, 256)]
for v in range(-256, 256):
    levels = [abs(effects_scale(v, vol)) for vol in EFFECTS_PERMILLE]
    assert levels == sorted(levels)
assert 96 < effects_scale(80, 2000) < 127
assert quantize([0.4, 0.4, 0, 0, 0.4]) == bytes([0, 1, 0, 0, 0])
assert quantize([-128, 0, 127]) == bytes([128, 0, 127])
try:
    quantize([129])
except ValueError:
    pass
else:
    raise AssertionError("Out-of-range PCM must not wrap")
code = (src / "audio.c").read_text()


def function(signature):
    start = code.index(signature)
    return code[start:code.index("\n}", start) + 2]


program = r"""
#include <assert.h>
#include <stdio.h>
#include "audio.h"
#define THUMB_FN
#define R16(a) regs16[((a)&1023)/2]
#define R32(a) (*reg32(a))
#define GREETING_AUDIO_REPEAT 1
#define CONTAINER_EFFECT_BASE 226u
#define CONTAINER_AUDIO_COUNT 3u
#define audio_speech_start(...) ((void)0)
static uint16_t regs16[512];
static uint32_t regs32[256],fifo[8];
static unsigned writes,now,reads;
static uint32_t *reg32(unsigned addr){
 if(addr!=0x040000a4)return &regs32[(addr&1023)/4];
 assert(writes<8);return &fifo[writes++];
}
static unsigned clock_samples(void){reads++;return now;}
/*GAIN_TABLE*/
static uint8_t item[160],combat[160],gold[6432];
const uint8_t asset_audio_item_flipswor_8k[]={1},asset_audio_item_invsword_8k[]={2},asset_audio_item_invshiel_8k[]={3};
static const struct {const uint8_t *data;unsigned length;} effects[229]={
 [0]={combat,113},[25]={combat,113},[26]={gold,4940},[27]={item,109},
 [28]={item,109},[35]={item,109},[40]={item,109}};
unsigned audio_music_enabled=1,audio_music_volume=5,audio_effects_enabled=1,audio_effects_volume;
static unsigned active,coop_active,cow_reply,effect_dma,effect_priority,effect_started,effect_length;
static unsigned effect_id,item_id,item_started,item_length,mixed_until,item_pending[2],hero_error_next;
static unsigned audio_last_effect,audio_effect_count,speech_length,speech_started,speech_decoded;
static struct {int16_t predictor;uint8_t index;} speech_decoder;
static const struct {const uint8_t *data;} *speech_clip;
static struct {uint32_t started;uint16_t base,active;} gold_clock;
""" + "\n".join([
    function("static unsigned sound_control("),
    function("static __attribute__((section(\".iwram.coop\"),noinline)) void effects_pcm_words("),
    function("static __attribute__((always_inline)) inline void ima_step("),
    code[code.index('#include "audio_gold.inc"'):code.index("/* BIOS IRQ trampoline")],
    function("void audio_stop("),
    function("static void effect_play("),
    function("void audio_update("),
    function("void audio_effect("),
    function("void audio_set_effects_volume("),
]) + r"""
static int clip(int s){return s>127?127:s< -128?-128:s;}
static int scale(int s,int vol){return effects_gain[vol-1][256+s];}
static int sample(unsigned i){return (int8_t)(fifo[i/4]>>(8*(i%4)));}
static void reset(void){
 audio_stop();active=1;coop_active=0;audio_effects_volume=5;writes=0;now=UINT32_MAX-31;
 R16(0x04000100)=65530;R16(0x04000102)=0x83;R16(0x04000208)=1;
}
static void play(unsigned id){item_pending[0]=id+1;audio_update();assert(item_id==id);}
static void check_dma(const uint8_t *source,unsigned voice,int fast){
 assert(effect_dma==voice&&R32(0x040000d0)==0xb6400004&&!(R16(0x04000200)&32));
 assert(R32(0x040000c8)==(uint32_t)(uintptr_t)source&&R32(0x040000cc)==0x040000a4);
 assert(!!gold_clock.active==fast&&!(R16(0x04000082)&0x4000)==fast);
 assert(R16(0x04000102)==(fast?0x80:0x83)&&R16(0x04000208)==1);
 if(fast)assert(R16(0x04000100)==65536-2097);
}
static void check_item(unsigned id,const uint8_t *pcm){
 reset();play(id);check_dma(pcm,2,1);
 now+=108;audio_update();check_dma(pcm,2,1);
 assert(audio_game_clock()==(uint16_t)(65530+(108u*2731>>10)));
 now++;audio_update(); /* 32-bit clock wrapped while DMA was active. */
 assert(!item_length&&!effect_dma&&!gold_clock.active&&!R32(0x040000d0));
 assert(R16(0x04000102)==0x83&&!R16(0x04000100)&&(R16(0x04000082)&0x4000));
}
/* Compare every packed word to an independent signed sum, including short
 * tails and late service. A covered running block needs no clock re-anchor. */
static void check_refill(unsigned depth,unsigned tail,unsigned voices,unsigned volume){
 reset();effect_id=25;item_id=28;effect_started=now-13;item_started=now-17;
 audio_effects_volume=volume;effect_length=voices&1?(tail?36:113):0;
 item_length=voices&2?(tail?39:109):0;mixed_until=now+depth;
 R16(0x04000200)|=32;reads=0;effects_feed(now);
 unsigned first=depth>32?0:depth,count=(32-first)&~3u;
 assert(writes*4==count&&mixed_until==now+first+count);
 if(!tail&&depth>=8&&depth<=28&&voices==3&&volume==5)assert(!reads);
 for(unsigned i=0;i<count;i++){
  unsigned k=first+i;
  int v=13+k<effect_length?(int8_t)combat[13+k]:0;
  if(17+k<item_length)v+=(int8_t)item[17+k];
  assert(sample(i)==scale(v,volume));
 }
}
int main(void){

 for(unsigned i=0;i<160;i++){combat[i]=i*79+121;item[i]=i*61+123;gold[i]=i;}
 check_item(28,asset_audio_item_flipswor_8k);
 check_item(35,asset_audio_item_invsword_8k);
 check_item(40,asset_audio_item_invshiel_8k);
 reset();play(27);check_dma(item,2,0);
 reset();play(28);now+=11;audio_set_effects_volume(4);
 assert(!effect_dma&&!gold_clock.active&&writes==8&&(R16(0x04000200)&32));
 for(int i=0;i<32;i++)assert(sample(i)==scale((int8_t)item[11+i],4));
 reset();audio_set_effects_volume(4);play(28);assert(writes==8&&!effect_dma&&!gold_clock.active);
 reset();play(28);item_pending[0]=27;now+=109;audio_update();check_dma(gold,2,1);
 assert(item_id==26&&gold_clock.started==now);
 reset();play(28);now+=13;audio_effect(25,1);
 assert(!effect_dma&&!gold_clock.active&&writes==8&&mixed_until==now+32);
 for(int i=0;i<32;i++)assert(sample(i)==clip((int8_t)item[13+i]+(int8_t)combat[i]));
 reset();play(26);check_dma(gold,2,1);now+=96;audio_effect(25,1);
 assert(!effect_dma&&gold_clock.active&&writes==8&&mixed_until==157);
 assert(sample(0)==clip(125+(int8_t)combat[0]));
 reset();coop_active=1;play(28);check_dma(item,2,0);
 for(unsigned co=0;co<2;co++){
  reset();coop_active=co;play(26);check_dma(gold,2,1);
  now+=4940;audio_update();assert(!item_length&&!gold_clock.active);
 }
 reset();coop_active=1;play(26);now++;audio_effect(25,5);check_dma(gold,2,1);
 audio_effect(25,6);check_dma(combat,1,0);assert(!item_length);
 now+=113;audio_update();assert(!effect_length&&!effect_dma&&!R32(0x040000d0));
 for(unsigned v=1;v<=10;v++)for(unsigned mask=1;mask<=3;mask++)
  for(unsigned d=0;d<=34;d++)for(unsigned tail=0;tail<=1;tail++)
   check_refill(d==34?UINT32_MAX:d,tail,mask,v);
 puts("PASS: item DMA, gain and combat fallback, gold, co-op, wrap and 2100 PCM FIFO cases");
}
"""

program = program.replace("/*GAIN_TABLE*/", render().split("#include <stdint.h>")[-1])
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "audio-dma"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-I", str(src),
                    "-x", "c", "-", "-o", str(exe)], input=program, text=True, check=True)
    subprocess.run([str(exe)], check=True)
