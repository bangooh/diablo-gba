#ifndef ACTOR_FRAMES_H
#define ACTOR_FRAMES_H
#include <stdint.h>
/* Shared by SPR2/SPR4 validation and the staged DMA budget. Count populated
 * tile bits without a data-dependent loop over a nearly full mask. */
#if defined(__arm__) || defined(__thumb__)
__attribute__((target("thumb")))
#endif
static inline __attribute__((always_inline)) unsigned actor_tile_count(uint32_t bits){
 bits-=(bits>>1)&0x55555555u;
 bits=(bits&0x33333333u)+((bits>>2)&0x33333333u);
 bits=(bits+(bits>>4))&0x0f0f0f0fu;
 return (bits*0x01010101u)>>24;
}
/* dst and scratch are 4-byte aligned; scratch is a separate 2048-byte
 * renderer workspace, not a persistent frame cache. */
unsigned actor_frame(const uint8_t *clip,unsigned index,void *dst,unsigned capacity,
                     void *scratch,const uint8_t *pool);
unsigned actor_frame_external(const uint8_t *clip,unsigned index,void *dst,unsigned capacity,void *scratch,const uint8_t *pool,const uint8_t *external_pool);
/* Decode once and return the validated SPR2/SPR4 occupancy masks when available.
 * For other formats, leave the caller's full-frame masks intact. */
unsigned actor_frame_with_tiles(const uint8_t *clip,unsigned index,void *dst,unsigned capacity,void *scratch,const uint8_t *pool,const uint8_t *external_pool,uint32_t tiles[2]);
/* Validated SPR2/SPR4 tile presence, before expanding its sparse record. Other
 * formats return zero; callers retain their ordinary full-frame path. */
unsigned actor_frame_tiles(const uint8_t *clip,unsigned index,uint32_t tiles[2]);
#endif
