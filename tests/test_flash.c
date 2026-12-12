/* Budget faults model power loss between erase/program operations. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "flash.h"
static unsigned char snapshot[FLASH_BYTES],old[96],next[96],out[96];
/* A second, checksum-valid bank can still fail character or floor checks.
 * A recovered commit must retain the *older* bank's unchanged floors. */
static int accept_archive(FlashCopy copy){
 unsigned char hero,floor;
 copy(&hero,0,1);copy(&floor,70,1);
 return hero>=64&&floor<80;
}
static void recovery(void){
 for(unsigned rejected=0;rejected<2;rejected++){
  memset(flash_test_bytes,255,FLASH_BYTES);
  unsigned char a[96]={65},b[96]={65};a[70]=22;a[71]=7;b[71]=42;
  if(rejected)b[70]=80;else b[0]=1;
  FlashPatch p={0,sizeof(a),a};
  assert(flash_save_patch(96,131,&p,1,1));
  if(rejected)assert(flash_save_patch(96,131,&p,1,0));
  assert(flash_save_open(96,131,accept_archive));
  unsigned good=flash_last_read;
  p.data=b;assert(flash_save_patch(96,131,&p,1,0));
  memcpy(snapshot,flash_test_bytes,FLASH_BYTES);
  assert(flash_save_open(96,131,accept_archive)&&flash_backup_bank==good);
  assert(!memcmp(snapshot,flash_test_bytes,FLASH_BYTES));
  assert(flash_save_read_range(out,96,131,0,96)&&!memcmp(out,a,96));
  unsigned char hp=64; p=(FlashPatch){0,1,&hp};
  flash_test_budget=12;
  assert(!flash_save_patch(96,131,&p,1,0));
  assert(!memcmp(flash_test_bytes+(good-1)*FLASH_BANK_BYTES,
                 snapshot+(good-1)*FLASH_BANK_BYTES,FLASH_BANK_BYTES));
  flash_test_budget=-1;
  assert(flash_save_patch(96,131,&p,1,0));
  assert(flash_save_open(96,131,accept_archive)&&!flash_backup_bank);
  assert(flash_last_read!=good);
  a[0]=64;
  assert(flash_save_read_range(out,96,131,0,96)&&!memcmp(out,a,96));
  p=(FlashPatch){0,sizeof(b),b};
  assert(flash_save_patch(96,131,&p,1,0));
  assert(flash_save_patch(96,131,&p,1,0));
  memcpy(snapshot,flash_test_bytes,FLASH_BYTES);
  assert(!flash_save_open(96,131,accept_archive)&&!flash_last_read&&!flash_backup_bank);
  assert(!memcmp(snapshot,flash_test_bytes,FLASH_BYTES));
 }
}
static void check(const unsigned char *expected){
 assert(flash_save_read_range(out,sizeof(out),131,0,sizeof(out)));
 assert(!memcmp(out,expected,sizeof(out)));
}
static void cuts(int initial){
 memcpy(snapshot,flash_test_bytes,sizeof(snapshot));
 FlashPatch p={0,sizeof(next),next};
 int succeeded=0;
 for(int budget=0;budget<200;budget++){
  memcpy(flash_test_bytes,snapshot,sizeof(snapshot));flash_test_budget=budget;
  int ok=flash_save_patch(sizeof(next),131,&p,1,initial);
  flash_test_budget=-1;
  if(ok){check(next);succeeded=1;break;}
  if(initial)assert(!flash_save_read_range(out,sizeof(out),131,0,sizeof(out)));
  else check(old);
 }
 assert(succeeded);
}
int main(void){
 for(unsigned i=0;i<sizeof(old);i++){old[i]=(unsigned char)(i*7);next[i]=(unsigned char)(255-i);}
 memset(flash_test_bytes,255,FLASH_BYTES);assert(flash_save_empty());
 assert(!flash_save_patch(sizeof(old),131,0,0,0));cuts(1);
 FlashPatch p={0,sizeof(old),old};
 assert(flash_save_patch(sizeof(old),131,&p,1,0));check(old);
 cuts(0); /* Reuses a previously committed target bank. */
 unsigned bank=flash_last_read-1;flash_test_bytes[bank*FLASH_BANK_BYTES+32]^=1;
 check(old); /* Corrupt newest bank must fall back to the older commit. */
 assert(!flash_save_read_range(out,sizeof(out),132,0,sizeof(out)));
 assert(!flash_save_read_range(out,sizeof(out),131,95,2));
 memcpy(snapshot,flash_test_bytes,FLASH_BYTES);
 p=(FlashPatch){95,2,next};assert(!flash_save_patch(96,131,&p,1,0));
 assert(!memcmp(snapshot,flash_test_bytes,FLASH_BYTES));
 /* Maximum archive size crosses all sectors and both banks. */
 assert(flash_save_patch(65504,200,0,0,1));
 p=(FlashPatch){65503,1,next};assert(flash_save_patch(65504,200,&p,1,0));
 assert(flash_save_read_range(out,65504,200,65503,1)&&out[0]==next[0]);
 recovery();
 puts("PASS: flash interruptions, bounds, full bank, semantic fallback and retry");
}
