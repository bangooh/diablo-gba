#include "flash.h"
volatile unsigned flash_status,flash_device,flash_last_read;
#if !defined(FLASH_HOST_TEST) && !defined(FLASH_EMULATOR_TEST)
extern const uint16_t flash_ram_begin[],flash_ram_end[];
typedef unsigned (*FlashRamProgram)(unsigned,unsigned,unsigned,unsigned);
static FlashRamProgram ram_program;
#endif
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
#ifdef FLASH_EMULATOR_TEST
extern uint8_t flash_bus_read(unsigned);
extern void flash_bus_write(unsigned,uint8_t);
#define READ(n) flash_bus_read(n)
#define WRITE(n,v) flash_bus_write(n,v)
#else
#define FLASH ((volatile uint8_t*)0x0e000000)
#define READ(n) FLASH[n]
#define WRITE(n,v) (FLASH[n]=(v))
#endif
__attribute__((used,section(".save_signature"),aligned(4))) const char flash_signature[]="FLASH1M_V103";
static void command(uint8_t c){WRITE(0x5555,0xaa);WRITE(0x2aaa,0x55);WRITE(0x5555,c);}
static void select_bank(unsigned n){command(0xb0);WRITE(0,(uint8_t)n);}
static uint8_t read_byte(unsigned n){return READ(n);}
/* Bounded waits prevent a missing/unsupported save device hanging the game. */
static int wait_byte(unsigned n,uint8_t v){for(unsigned i=0;i<4000000;i++)if(READ(n)==v)return 1;command(0xf0);return 0;}
static int erase_sector(unsigned n){command(0x80);WRITE(0x5555,0xaa);WRITE(0x2aaa,0x55);WRITE(n,0x30);return wait_byte(n,255);}
/* Delta VBA-M erases backing bytes to zero. Skip FF only when already FF;
 * otherwise issue an ordinary program command and verify, as for other bytes. */
static int program(unsigned n,uint8_t v){
 if(v==255&&read_byte(n)==255)return 1;
#ifdef FLASH_EMULATOR_TEST
 command(0xa0);WRITE(n,v);return wait_byte(n,v);
#else
 /* Test A: execute the byte command and polling from RAM with IRQs masked. */
 volatile uint16_t *ime=(volatile uint16_t*)0x04000208;unsigned old=*ime;*ime=0;
 unsigned ok=ram_program(0x0e000000+n,v,4000000,0);*ime=(uint16_t)old;
 if(ok)return 1;
 command(0xf0);return 0;
#endif
}
static int supported(void){
 command(0x90);unsigned manufacturer=READ(0),device=READ(1);flash_device=manufacturer|(device<<8);command(0xf0);
 return (manufacturer==0xc2&&device==0x09)||(manufacturer==0x62&&device==0x13);
}
#endif
#include "flash_archive.inc"

int flash_save_patch(unsigned n,unsigned v,const FlashPatch *patches,unsigned count,int reset){
#if !defined(FLASH_HOST_TEST) && !defined(FLASH_EMULATOR_TEST)
 /* Keep the relocatable Thumb leaf alive on the stack throughout the save. */
 uint16_t code[64];unsigned size=((unsigned)flash_ram_end-(unsigned)flash_ram_begin)/2;
 if(size>64){flash_status=1;return 0;}
 for(unsigned i=0;i<size;i++)code[i]=flash_ram_begin[i];
 __asm__ volatile("" ::: "memory");ram_program=(FlashRamProgram)((unsigned)code|1);
 int result=flash_save_patch_core(n,v,patches,count,reset);ram_program=0;return result;
#else
 return flash_save_patch_core(n,v,patches,count,reset);
#endif
}
