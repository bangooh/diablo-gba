/* A co-op death is 8bpp. Preserve the scene's original death colors by
 * moving the few referenced bank-12 colors to unused bright-only entries.
 * Bank 14 can be a normal Black Knight bank on mixed floor-13 saves.
 * Never borrow slot zero (durability), a live actor bank or a HUD entry.
 * All four lighting maps are built from this protected base mapping. */
THUMB_FN static UI_FN void focus_protect_deaths(uint8_t *map){
 uint16_t *pal=base_palette+256;
 uint16_t used[16]={0};
 for(unsigned i=1;i<256;i++)used[map[i]>>4]|=1u<<(map[i]&15);
 for(unsigned idx=FOCUS_FIRST+1;idx<FOCUS_FIRST+16;idx++){
  if(!(used[FOCUS_BANK]&(1u<<(idx&15))))continue;
  unsigned c=pal[idx],to=0,spare=0,best=~0u;
  for(unsigned j=1;j<256;j++){
   if((j>>4)==FOCUS_BANK || !(j&15) || (j>=59&&j<=62))continue;
   unsigned b=pal[j];int r=(int)(c&31)-(int)(b&31),g=(int)((c>>5)&31)-(int)((b>>5)&31),v=(int)(c>>10)-(int)(b>>10);
   unsigned score=r*r+g*g+v*v;
   if(score<best){best=score;to=j;if(!score)break;}
   if(!spare&&((j>>4)==13||((j>>4)==14&&!monster_guard_shared))&&
      !(used[j>>4]&(1u<<(j&15))))spare=j;
  }
  /* A fully occupied custom palette still gets the nearest fixed color
   * rather than ever indexing the bank that changes during play. */
  if(best&&spare){to=spare;pal[to]=(uint16_t)c;}
  used[to>>4]|=1u<<(to&15);
  for(unsigned i=1;i<256;i++)if(map[i]==idx)map[i]=(uint8_t)to;
 }
}
