#ifndef PROJECTILE_WALK_CACHE_H
#define PROJECTILE_WALK_CACHE_H

/* Tick-local collision memoization, never gameplay/save state. Only map and
 * prop geometry affect game_walkable. Clear after damage callbacks, which may
 * open quest gates or otherwise mutate geometry. Tags include both axes;
 * direct-map collisions only replace entries, never produce approximate hits. */
#ifndef PERF_PROJECTILE_WALK_CACHE
#define PERF_PROJECTILE_WALK_CACHE 1
#endif
typedef struct { uint16_t cells[16]; } ProjectileWalkCache;
_Static_assert(MAP_W*MAP_H<32767,"walk cache cell tag fits");
static inline void projectile_walk_clear(ProjectileWalkCache *cache){
 for(unsigned i=0;i<16;i++)cache->cells[i]=0;
}
static inline int projectile_walkable(ProjectileWalkCache *cache,const Game *g,int x,int y){
 if(!PERF_PROJECTILE_WALK_CACHE||g->area||(unsigned)x>=MAP_W||(unsigned)y>=MAP_H)return game_walkable(g,x,y);
 unsigned cell=(unsigned)y*MAP_W+(unsigned)x+1,slot=((unsigned)x*3u+(unsigned)y)&15;
 unsigned entry=cache->cells[slot];
 if((entry&32767)==cell)return entry>>15;
 unsigned walk=!!game_walkable(g,x,y);
 cache->cells[slot]=(uint16_t)(cell|(walk<<15));return (int)walk;
}
#endif
