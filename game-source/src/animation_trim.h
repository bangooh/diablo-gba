#ifndef ANIMATION_TRIM_H
#define ANIMATION_TRIM_H
/* Presentation-only experiment: retain original clocks and asset strides.
 * Keep both endpoints; pair intermediate poses to improve sprite-cache reuse.
 * This does not remove assets from the ROM. */
#ifndef PERF_ANIMATION_TRIM
#define PERF_ANIMATION_TRIM 1
#endif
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
