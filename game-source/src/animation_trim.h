#ifndef ANIMATION_TRIM_H
#define ANIMATION_TRIM_H
/* Presentation-only experiment: retain original clocks and asset strides.
 * Keep both endpoints; pair intermediate poses to improve sprite-cache reuse.
 * This does not remove assets from the ROM. */
#ifndef PERF_ANIMATION_TRIM
#define PERF_ANIMATION_TRIM 1
#endif
#ifndef PERF_MONSTER_ATTACK_TRIM
#define PERF_MONSTER_ATTACK_TRIM 1
#endif
/* Split pairs at the impact boundary: never show impact early or carry a
 * wind-up pose across it. Preserve the original first and final poses. */
static inline unsigned monster_attack_trim_frame(unsigned frame,unsigned count,unsigned impact){
#if PERF_MONSTER_ATTACK_TRIM
 if(count>=16&&impact<count&&frame<count){
  if(frame==count-1)return frame;
  if(frame<impact)return frame&~1u;
  return impact+((frame-impact)&~1u);
 }
#else
 (void)count;(void)impact;
#endif
 return frame;
}
static inline unsigned animation_trim_frame(unsigned frame,unsigned count,unsigned minimum){
 if(!count)return 0;
 if(frame>=count)frame=count-1;
#if PERF_ANIMATION_TRIM
 if(count>=minimum){
  unsigned paired=frame&~1u;
  return paired>=((count-1)&~1u)?count-1:paired;
 }
#else
 (void)minimum;
#endif
 return frame;
}
#endif
