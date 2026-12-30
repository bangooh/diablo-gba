/* Per-console display only. No serialized field, peer input or game object.
 * Dungeon bank 12 is a bright-only bank. Banks 4/6/11 are already occupied by
 * the remote hero classes and transformation. A target changes the OAM bank,
 * never the shared 4bpp image or the cache's source-bank identity. */
enum { FOCUS_BANK=12, FOCUS_FIRST=16*FOCUS_BANK };
static struct {
 uint16_t output[16];
 uint16_t resident;
 uint8_t actor,pending;
} focus __attribute__((aligned(4)));
_Static_assert(MONSTER_TYPES<65535 && MAX_ENEMIES<255,"focus index range");
static void dma(const void *src,void *dst,unsigned bytes);

/* Keep the source palette for option changes, menu restoration and red-back.
 * Slot zero of a 4bpp bank is used by the 8bpp durability HUD. */
THUMB_FN static UI_FN unsigned focus_bank(unsigned actor,unsigned normal){
 const unsigned kind=game.enemies[actor-1].kind;
 if(kind>=MONSTER_TYPES)return normal;
 if(focus.resident!=kind+1){
  uint16_t raw[32] __attribute__((aligned(4)));
  if(lz_decode(monster_art[kind].palette,raw,sizeof(raw))!=sizeof(raw))return normal;
  uint16_t *dst=base_palette+256+FOCUS_FIRST;
  for(unsigned i=1;i<16;i++)dst[i]=raw[16+i];
  for(unsigned i=0;i<16;i++)focus.output[i]=brightness_color(dst[i],brightness_level);
  focus.resident=kind+1;focus.pending=1;
 }
 return FOCUS_BANK;
}
