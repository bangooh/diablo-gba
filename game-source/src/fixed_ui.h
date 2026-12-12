/* Dedicated UI colors occupy duplicate BG colors only. Terrain redirects the
 * duplicate indices to equal RGB555 entries before publication. No new RAM. */
static const uint8_t fixed_ui_slots[2][8]={{146,166,167,175,191,200,206,207},{171,205,252,253,254,207,175,223}};
static const uint8_t fixed_ui_remap[2][256]={{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,63,147,148,149,150,151,152,153,154,155,156,157,158,159,160,161,162,163,164,165,63,63,168,169,170,171,172,173,174,63,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,63,192,193,194,195,196,197,198,199,63,201,202,203,204,205,63,63,208,209,210,211,212,213,214,215,216,217,218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,233,234,235,236,237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,252,253,254,255},{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146,147,148,149,150,151,152,153,154,155,156,157,158,159,160,161,162,163,164,165,166,167,168,169,170,49,172,173,174,125,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,191,192,193,194,195,196,197,198,199,200,201,202,203,204,63,206,120,208,209,210,211,212,213,214,215,216,217,218,219,220,221,222,125,224,225,226,227,228,229,230,231,232,233,234,235,236,237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,67,102,113,255}};
static const uint16_t fixed_ui_rgb[8]={30|(30<<5)|(30<<10),19|(20<<5)|(24<<10),27|(24<<5)|(15<<10),31|(23<<5)|(23<<10),27|(22<<5)|(13<<10),12|(12<<5)|(12<<10),8|(8<<5)|(8<<10),4|(4<<5)|(4<<10)};
static __attribute__((section(".text.ui"),noinline)) unsigned fixed_ui_index(unsigned color){return fixed_ui_slots[!!game.area][color<8?color:0];}
static __attribute__((section(".text.ui"),noinline)) unsigned fixed_ui_base(unsigned index){
 for(unsigned j=0;j<8;j++)if(index==fixed_ui_slots[!!game.area][j])return fixed_ui_rgb[j];
 return base_palette[index];
}
static __attribute__((section(".text.ui"),noinline)) unsigned fixed_ui_ink(unsigned color){
 unsigned best=~0u,at=0;
 for(unsigned j=0;j<8;j++){unsigned c=fixed_ui_rgb[j];int r=(int)(c&31)-(int)(color&31),g=(int)((c>>5)&31)-(int)((color>>5)&31),b=(int)((c>>10)&31)-(int)((color>>10)&31);unsigned d=r*r+g*g+b*b;if(d<best){best=d;at=j;}}
 return fixed_ui_index(at);
}
static __attribute__((section(".text.ui"),noinline)) void fixed_ui_palette(void){for(unsigned j=0;j<8;j++)R16(0x05000000+fixed_ui_index(j)*2)=brightness_ui_color(fixed_ui_rgb[j]);}
static __attribute__((section(".text.ui"),noinline)) unsigned fixed_ui_terrain(uint8_t *pixels){
 const uint8_t *map=fixed_ui_remap[!!game.area];unsigned changed=0;for(unsigned p=0;p<64;p++){unsigned v=pixels[p],out=map[v];changed|=v!=out;pixels[p]=(uint8_t)out;}return changed;
}
static __attribute__((section(".text.ui"),noinline)) void fixed_ui_font(uint8_t *pixels,unsigned count,unsigned bg){
 uint8_t lut[256];for(unsigned i=0;i<256;i++)lut[i]=(i==bg||!i)?0:fixed_ui_ink(base_palette[i]);
 for(unsigned i=0;i<count;i++)pixels[i]=lut[pixels[i]];
}

static __attribute__((section(".text.ui"),noinline)) void fixed_ui_canvas_palette(void){const uint8_t *remap=fixed_ui_remap[!!game.area];for(unsigned i=0;i<256;i++)if(remap[i]==i)R16(0x05000000+i*2)=brightness_ui_color(base_palette[i]);fixed_ui_palette();}
