#ifndef LIGHTNING_TRAIL_H
#define LIGHTNING_TRAIL_H

/* Exact offsets for the existing four-sample lightning trail. The major
 * screen axis advances ten pixels per sample. Only the minor axis needs a
 * division; its quotient/remainder recurrence preserves signed C truncation.
 * count is in [1,4], vx/vy are the stored int16_t bolt velocities. */
THUMB_FN static UI_FN void lightning_trail_offsets(int vx,int vy,unsigned count,int offsets[4][2]){
 offsets[0][0]=offsets[0][1]=0;
 if(count<=1)return;
 int dx=(vx-vy)*16,dy=(vx+vy)*8;
 unsigned ax=(unsigned)(dx<0?-dx:dx),ay=(unsigned)(dy<0?-dy:dy);
 unsigned major=ax>=ay?0:1,norm=major?ay:ax,minor=major?ax:ay;
 if(!norm)norm=1;
 unsigned step=minor*10,quotient=step/norm,remainder=step-quotient*norm;
 unsigned offset=0,error=0;
 for(unsigned n=1;n<count;n++){
  offset+=quotient;error+=remainder;
  if(error>=norm){error-=norm;offset++;}
  int x=(int)(major?offset:n*10),y=(int)(major?n*10:offset);
  /* A zero vector must retain the old zero offsets. */
  offsets[n][0]=dx<0?-x:dx?x:0;
  offsets[n][1]=dy<0?-y:dy?y:0;
 }
}

#endif
