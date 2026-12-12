#include "flash.h"
volatile unsigned flash_status,flash_device,flash_last_read;
#define MAGIC 0x36414744u
#ifdef FLASH_HOST_TEST
uint8_t flash_test_bytes[FLASH_BYTES];int flash_test_budget=-1;
static unsigned selected;
static void select_bank(unsigned n){selected=n;}
static uint8_t read_byte(unsigned n){return flash_test_bytes[selected*65536+n];}
static int allow(void){if(flash_test_budget<0)return 1;if(!flash_test_budget)return 0;--flash_test_budget;return 1;}
static int erase_sector(unsigned n){if(!allow())return 0;for(unsigned i=0;i<4096;i++)flash_test_bytes[selected*65536+n+i]=255;return 1;}
static int program(unsigned n,uint8_t v){if(!allow())return 0;flash_test_bytes[selected*65536+n]&=v;return read_byte(n)==v;}
static int supported(void){return 1;}
#else
#include "ez4_sram.h"
/* Keep the 128 KiB allocation marker for the EZ-IV loader. The routines
 * below already access SRAM; no SDK save-function patch is required. */
__attribute__((used,section(".save_signature"),aligned(4))) const char flash_signature[]="FLASH1M_V103";
static void select_bank(unsigned n){ez4_bank(n);}
static uint8_t read_byte(unsigned n){return ez4_read(n);}
static int erase_sector(unsigned n){
 for(unsigned i=0;i<4096;i++)ez4_write(n+i,255);
 for(unsigned i=0;i<4096;i++)if(ez4_read(n+i)!=255)return 0;
 return 1;
}
static int program(unsigned n,uint8_t v){ez4_write(n,v);return ez4_read(n)==v;}
/* This is a cartridge-specific build, not automatic hardware detection.
 * 0x455A is a backend tag, never a claimed physical Flash manufacturer ID. */
static int supported(void){
 /* Header byte 31 is unused and outside the committed checksum. Probe only
  * this byte, restore both values, and refuse to erase if banks alias. */
 select_bank(0);uint8_t a=read_byte(31);
 select_bank(1);uint8_t b=read_byte(31);
 select_bank(0);ez4_write(31,0x5a);
 select_bank(1);ez4_write(31,0xa5);
 select_bank(0);int ok=read_byte(31)==0x5a;
 select_bank(1);ok=ok&&read_byte(31)==0xa5;
 select_bank(0);ez4_write(31,a);
 select_bank(1);ez4_write(31,b);select_bank(0);
 flash_device=0x455A;return ok;
}
#endif
#include "flash_archive.inc"
int flash_save_patch(unsigned n,unsigned v,const FlashPatch *patches,unsigned count,int reset){
 return flash_save_patch_core(n,v,patches,count,reset);
}
