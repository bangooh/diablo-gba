#ifndef GAME_OPTIONS_H
#define GAME_OPTIONS_H
#include "audio.h"
#include "game.h"

/* Retain the legacy gamma range solely to validate existing save metadata. */
enum { OPTIONS_GAMMA_LEVELS=20, OPTIONS_VOLUME_TAG=0x534e4400u };
/* The D-pad word stores the rotation in bits0-1 and the minimap layout in
 * bit2 and brightness in bits3-5. Legacy saves default to brightness 3. */
enum { OPTIONS_DPAD_TAG=0x44504100u, OPTIONS_MAP_BIT=4u };
enum { OPTIONS_MAP_RIGHT,OPTIONS_MAP_CENTER,OPTIONS_MAP_COUNT };
static const char *const options_map_labels[]={"Right","Center"};
enum { OPTIONS_DPAD_ORIGINAL,OPTIONS_DPAD_CCW,OPTIONS_DPAD_CW,OPTIONS_DPAD_COUNT };
static const char *const options_dpad_labels[]={"Original","CCW-45degree","CW-45degree"};
static inline unsigned options_dpad_valid(unsigned saved){return (saved&~63u)==OPTIONS_DPAD_TAG&&(saved&3u)<OPTIONS_DPAD_COUNT&&((saved>>3)&7u)<=5;}
static inline unsigned options_dpad_pack(unsigned rotation,unsigned map_layout){return OPTIONS_DPAD_TAG|rotation|(map_layout==OPTIONS_MAP_CENTER?OPTIONS_MAP_BIT:0);}
__attribute__((section(".text.ui"))) static inline unsigned options_dpad_unpack(unsigned saved){return options_dpad_valid(saved)?saved&3u:OPTIONS_DPAD_ORIGINAL;}
__attribute__((section(".text.ui"))) static inline unsigned options_map_unpack(unsigned saved){return options_dpad_valid(saved)&&(saved&OPTIONS_MAP_BIT)?OPTIONS_MAP_CENTER:OPTIONS_MAP_RIGHT;}
/* Bits3-5: 0 means a legacy save, 1..5 are explicit brightness presets.
 * Keep the legacy gamma field neutral and preserve the save structure size. */
static inline unsigned options_display_pack(unsigned rotation,unsigned map_layout,unsigned brightness){
 return options_dpad_pack(rotation,map_layout)|((brightness>=1&&brightness<=5?brightness:3)<<3);
}
__attribute__((section(".text.ui"))) static inline unsigned options_brightness_unpack(unsigned saved){
 unsigned value=(saved>>3)&7u;
 return options_dpad_valid(saved)&&value?value:3;
}
/* Rotate screen directions, including diagonals, before gameplay or local
 * wire encoding. Never run this on UI navigation or packed item commands. */
static __attribute__((section(".text.ui"),noinline)) unsigned options_dpad_keys(unsigned held,unsigned rotation){
 if(rotation==OPTIONS_DPAD_ORIGINAL||rotation>=OPTIONS_DPAD_COUNT)return held;
 int x=!!(held&KEY_RIGHT)-!!(held&KEY_LEFT),y=!!(held&KEY_DOWN)-!!(held&KEY_UP);
 int dx=rotation==OPTIONS_DPAD_CCW?x+y:x-y,dy=rotation==OPTIONS_DPAD_CCW?y-x:y+x;
 return (held&~(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT))|
        (dx>0?KEY_RIGHT:dx<0?KEY_LEFT:0)|(dy>0?KEY_DOWN:dy<0?KEY_UP:0);
}
static inline unsigned options_volume_pack(unsigned music,unsigned effects){
 return OPTIONS_VOLUME_TAG|music|(effects<<4);
}
static __attribute__((section(".text.ui"),noinline)) int options_volume_valid(unsigned saved){
 unsigned music=saved&15u,effects=(saved>>4)&15u;
 return !saved||((saved&~255u)==OPTIONS_VOLUME_TAG&&music<=10&&effects>=1&&effects<=10);
}
static inline unsigned options_music_unpack(unsigned saved){
 if(!saved)return 5;
 return (saved&15u)?saved&15u:1;
}
static inline unsigned options_effects_unpack(unsigned saved){return saved?(saved>>4)&15u:5;}
static __attribute__((section(".text.ui"),noinline)) void options_volume_apply(unsigned saved){
 /* Music zero is the current format's mute value; volume step1 is its UI value. */
 audio_music_enabled=!saved||!!(saved&15u);
 audio_effects_enabled=1;
 audio_set_music_volume(options_music_unpack(saved));
 audio_set_effects_volume(options_effects_unpack(saved));
}
#endif
