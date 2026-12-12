/* Shared two-bank archive for Standard Flash and EZ4 SRAM. */
static uint32_t word(unsigned o){uint32_t v=0;for(unsigned i=0;i<4;i++)v|=(uint32_t)read_byte(o+i)<<(8*i);return v;}
static int put_word(unsigned o,uint32_t v){for(unsigned i=0;i<4;i++)if(!program(o+i,(uint8_t)(v>>(8*i))))return 0;return 1;}
static uint32_t checksum(unsigned n){uint32_t h=2166136261u;for(unsigned i=4;i<16;i++)h=(h^read_byte(i))*16777619u;for(unsigned i=0;i<n;i++)h=(h^read_byte(32+i))*16777619u;return h;}
static int valid(unsigned n,unsigned version){return word(0)==MAGIC&&word(4)==version&&word(8)==n&&word(16)==checksum(n);}
static int newest(unsigned n,unsigned v){
 select_bank(0);int a=valid(n,v);uint32_t ga=word(12);select_bank(1);int b=valid(n,v);uint32_t gb=word(12);
 if(!a)return b?1:-1;
 if(!b)return 0;
 return gb-ga&&gb-ga<0x80000000u?1:0;
}
int flash_save_empty(void){
 for(unsigned bank=0;bank<2;bank++){
  select_bank(bank);
  for(unsigned i=0;i<FLASH_BANK_BYTES;i++)if(read_byte(i)!=255){select_bank(0);return 0;}
 }
 select_bank(0);return 1;
}
/* Both cartridge drivers must read and patch the same generation. A bank
 * can have a correct checksum and still contain an unplayable character.
 * Keep the accepted backup as the source until a new commit is sealed. */
uint8_t flash_backup_bank;
static void copy_selected(void *out,unsigned offset,unsigned count){
 for(unsigned i=0;i<count;i++)((uint8_t*)out)[i]=read_byte(FLASH_HEADER_BYTES+offset+i);
}
int flash_save_open(unsigned n,unsigned v,int (*accept)(FlashCopy)){
 flash_last_read=0;flash_backup_bank=0;
 if(n>FLASH_BANK_BYTES-FLASH_HEADER_BYTES)return 0;
 int first=newest(n,v);
 if(first>=0)for(unsigned attempt=0;attempt<2;attempt++){
  unsigned bank=(unsigned)first^attempt;
  select_bank(bank);
  if(attempt&&!valid(n,v))break;
  if(accept(copy_selected)){
   flash_last_read=bank+1;
   if(attempt)flash_backup_bank=(uint8_t)(bank+1);
   select_bank(0);return 1;
  }
 }
 select_bank(0);return 0;
}
static int source_bank(unsigned n,unsigned v){
 if(!flash_backup_bank)return newest(n,v);
 unsigned bank=flash_backup_bank-1;
 select_bank(bank);return valid(n,v)?(int)bank:-1;
}
int flash_save_read_range(void *out,unsigned n,unsigned v,unsigned offset,unsigned count){
 if(n>FLASH_BANK_BYTES-FLASH_HEADER_BYTES||offset>n||count>n-offset)return 0;
 int bank=source_bank(n,v);flash_last_read=(unsigned)(bank+1);
 if(bank<0){select_bank(0);return 0;}
 select_bank((unsigned)bank);copy_selected(out,offset,count);
 select_bank(0);return 1;
}
static int flash_save_patch_core(unsigned n,unsigned v,const FlashPatch *patches,unsigned count,int reset){
 flash_status=1;
 if(n>65504||!supported())goto fail_patch;
 for(unsigned p=0;p<count;p++)if(patches[p].offset>n||patches[p].bytes>n-patches[p].offset)goto fail_patch;
 int source=source_bank(n,v),old=source;
 /* Incremental commits must never invent the missing unchanged floors. */
 if(source<0&&(!reset||flash_backup_bank))goto fail_patch;
 uint32_t generation=1;if(old>=0){select_bank((unsigned)old);generation=word(12)+1;}
 unsigned target=old<0?0:(unsigned)(old^1);select_bank(target);flash_status=2;
 for(unsigned o=0;o<n+32;o+=4096)if(!erase_sector(o))goto fail_patch;
 if(!put_word(4,v)||!put_word(8,n)||!put_word(12,generation))goto fail_patch;
 uint8_t chunk[256];uint32_t hash=2166136261u;
 for(unsigned i=4;i<16;i++)hash=(hash^read_byte(i))*16777619u;
 for(unsigned base=0;base<n;base+=sizeof(chunk)){
  unsigned length=n-base;if(length>sizeof(chunk))length=sizeof(chunk);
  if(source>=0&&!reset){select_bank((unsigned)source);for(unsigned i=0;i<length;i++)chunk[i]=read_byte(32+base+i);}
  else for(unsigned i=0;i<length;i++)chunk[i]=0;
  for(unsigned p=0;p<count;p++)for(unsigned i=0;i<length;i++)if(base+i>=patches[p].offset&&base+i-patches[p].offset<patches[p].bytes)chunk[i]=((const uint8_t*)patches[p].data)[base+i-patches[p].offset];
  select_bank(target);
  for(unsigned i=0;i<length;i++){flash_status=10000+base+i;hash=(hash^chunk[i])*16777619u;if(!program(32+base+i,chunk[i]))goto fail_patch;}
 }
 /* The expected checksum comes from RAM/source, not the newly programmed bank. */
 if(checksum(n)!=hash||!put_word(16,hash)||!put_word(0,MAGIC)||!valid(n,v))goto fail_patch;
 flash_backup_bank=0;flash_status=4;select_bank(0);return 1;
fail_patch:select_bank(0);return 0;
}
