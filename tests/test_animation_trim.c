#include <assert.h>
#include <stdio.h>
#include "animation_trim.h"
int main(void){
 for(unsigned count=1;count<=64;count++)for(unsigned min=6;min<=16;min++){
  unsigned previous=0,changes=0;
  for(unsigned tick=0;tick<count*9;tick++){
   unsigned original=tick/9,shown=animation_trim_frame(original,count,min);
   assert(shown<count);
   assert(shown>=previous);
   if(shown!=previous)changes++;
   if(count<min||!PERF_ANIMATION_TRIM)assert(shown==original);
   previous=shown;
  }
  assert(animation_trim_frame(0,count,min)==0);
  assert(previous==count-1);
  assert(animation_trim_frame(count+9,count,min)==count-1);
  if(PERF_ANIMATION_TRIM&&count>=min)assert(changes==(count+1)/2-1);
 }
 for(unsigned count=1;count<=64;count++)for(unsigned impact=0;impact<count;impact++){
  unsigned previous=0;
  for(unsigned f=0;f<count;f++){
   unsigned shown=monster_attack_trim_frame(f,count,impact);
   assert(shown<count&&shown>=previous);
   if(f<impact)assert(shown<impact);
   else assert(shown>=impact);
   if(f==0||f==impact||f==count-1||count<16||!PERF_MONSTER_ATTACK_TRIM)assert(shown==f);
   previous=shown;
  }
 }
 assert(animation_trim_frame(0,0,6)==0);
 puts("Animation trim: bounds, monotonic sequence, endpoints and pose count PASS");
}
