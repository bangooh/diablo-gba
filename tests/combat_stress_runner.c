#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static void quiet(struct mLogger*a,int b,enum mLogLevel c,const char*d,va_list e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static void screenshot(const char *rom,unsigned scene,const char *tag,const color_t *pixels){
 char path[1200];snprintf(path,sizeof path,"%s-scene%u-%s.ppm",rom,scene,tag);
 FILE *out=fopen(path,"wb");if(!out)return;
 fprintf(out,"P6\n240 160\n255\n");
 for(unsigned y=0;y<160;y++)for(unsigned x=0;x<240;x++){
  unsigned v=pixels[y*256+x];fputc(v&255,out);fputc((v>>8)&255,out);fputc((v>>16)&255,out);
 }fclose(out);
}
/* The optional fixed-step build waits after each commit. Hold the completed
 * scene through a full scanout, then stream only the visible 240 pixels/row.
 * The Python harness compares both runs byte for byte, separately from FPS. */
static int capture_frames(struct mCore *c,unsigned ctl,const color_t *pixels,unsigned count){
 c->busWrite32(c,ctl+4,0);
 for(unsigned i=0;i<count;i++){
  unsigned wait=0;
  while(c->busRead32(c,ctl+4)!=3){
   if(++wait>120)return 8;
   c->runFrame(c);
  }
  c->runFrame(c);
  for(unsigned y=0;y<160;y++)
   if(fwrite(pixels+y*256,sizeof(color_t),240,stdout)!=240)return 9;
  c->busWrite32(c,ctl+4,0);
 }
 return 0;
}
int main(int argc,char**argv){
 if(argc!=6&&argc!=7)return 2;
 unsigned ctl=strtoul(argv[2],0,0),counter=strtoul(argv[3],0,0),profile=strtoul(argv[4],0,0),scene=atoi(argv[5]);
 struct mLogger log={.log=quiet};mLogSetDefaultLogger(&log);
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 3;
 color_t*pixels=calloc(256*256,sizeof(color_t));c->setVideoBuffer(c,pixels,256);
 mCoreConfigInit(&c->config,"general-perf");mCoreConfigSetDefaultValue(&c->config,"idleOptimization","detect");mCoreLoadConfig(c);
 if(!mCoreLoadFile(c,argv[1]))return 4;c->reset(c);
 for(unsigned boot=0;boot<6000;boot++){c->runFrame(c);if(c->busRead32(c,ctl+4)==123)break;}c->busWrite32(c,ctl,scene);
 unsigned load;for(load=0;load<6000;load++){c->runFrame(c);if(c->busRead32(c,ctl+4)==2){fprintf(stderr,"No valid 24-monster fixture placement\n");return 6;}if(c->busRead32(c,ctl+4)==1)break;}
 if(load==6000){printf("{\"error\":\"load timeout\",\"scene\":%u}\n",scene);return 5;}
 if(argc==7){
  int rc=capture_frames(c,ctl,pixels,(unsigned)atoi(argv[6]));
  c->deinit(c);free(pixels);return rc;
 }
 for(unsigned i=0;i<256;i++)c->busWrite8(c,0x03006000+i,0xa5);
 color_t *peak_pixels=calloc(256*256,sizeof(color_t));
 uint64_t active_sum=0,live_sum=0,actor_sum=0,effect_sum=0,arrow_sum=0,bolt_sum=0;
 unsigned active_peak=0,live_min=255,live_max=0,actors_peak=0,effects_peak=0,arrows_peak=0,bolts_peak=0,effect_frames=0,projectile_frames=0,peak_scene_score=0;
 unsigned prev=0,start=0,changes=0,last=0,maxgap=0,hist[100]={0},sum=0,peak=0,positions=0,oldpos=0,casts=0;
 for(unsigned f=0;f<1920;f++){
  unsigned key=0;
  if(scene==2||(scene>=3&&scene<=6)||scene==14){unsigned keys[]={16,128,32,64};key=keys[(f/120)%4];}
  if(scene==7)key=1;
  c->setKeys(c,key);c->runFrame(c);
  unsigned cur=c->busRead32(c,counter)>>1,pos=c->busRead32(c,ctl+16);
  if(f==119){start=prev=cur;last=f;oldpos=pos;casts=c->busRead32(c,ctl+20)&65535;}
  if(f<120)continue;
  if(scene>=10){
   unsigned state=c->busRead32(c,ctl+28),activity=c->busRead32(c,ctl+20);
   unsigned live=(state>>8)&255,actors=(state>>16)&255,effects=state>>24,arrows=(activity>>16)&255,bolts=activity>>24;
   unsigned active=c->busRead32(c,ctl+24)>>24;active_sum+=active;if(active>active_peak)active_peak=active;
   live_sum+=live;actor_sum+=actors;effect_sum+=effects;arrow_sum+=arrows;bolt_sum+=bolts;
   if(live<live_min)live_min=live;if(live>live_max)live_max=live;
   if(actors>actors_peak)actors_peak=actors;if(effects>effects_peak)effects_peak=effects;
   if(arrows>arrows_peak)arrows_peak=arrows;if(bolts>bolts_peak)bolts_peak=bolts;
   effect_frames+=effects!=0;projectile_frames+=(arrows+bolts)!=0;
   unsigned score=effects*256+actors;
   if(score>peak_scene_score){peak_scene_score=score;memcpy(peak_pixels,pixels,256*256*sizeof(color_t));}
  }
  if(pos!=oldpos){positions++;oldpos=pos;}
  if(cur!=prev){unsigned gap=f-last;if(gap>maxgap)maxgap=gap;hist[gap<100?gap:99]++;last=f;changes++;prev=cur;unsigned cost=c->busRead16(c,profile);sum+=cost;if(cost>peak)peak=cost;}
 }
 printf("{\"scene\":%u,\"load_frames\":%u,\"commits\":%u,\"samples\":%u,\"max_gap\":%u,\"draw_ticks_sum\":%u,\"draw_ticks_peak\":%u,\"position_changes\":%u,\"casts\":%u,\"state\":%u,\"placed\":%u,\"hist\":[",scene,load,prev-start,changes,maxgap,sum,peak,positions,((c->busRead32(c,ctl+20)&65535)-casts)&65535,c->busRead32(c,ctl+24),(c->busRead32(c,ctl+28)&255));
 for(unsigned i=0;i<100;i++)printf("%s%u",i?",":"",hist[i]);printf("],\"telemetry\":{\"enabled\":%s,\"active_mean\":%.3f,\"active_peak\":%u,\"alive_min\":%u,\"alive_max\":%u,\"alive_mean\":%.3f,\"actor_oam_mean\":%.3f,\"actor_oam_peak\":%u,\"effect_oam_mean\":%.3f,\"effect_oam_peak\":%u,\"arrows_mean\":%.3f,\"arrows_peak\":%u,\"bolts_mean\":%.3f,\"bolts_peak\":%u,\"effect_video_frames\":%u,\"projectile_video_frames\":%u}}\n",scene>=10?"true":"false",active_sum/1800.0,active_peak,scene>=10?live_min:0,live_max,live_sum/1800.0,actor_sum/1800.0,actors_peak,effect_sum/1800.0,effects_peak,arrow_sum/1800.0,arrows_peak,bolt_sum/1800.0,bolts_peak,effect_frames,projectile_frames);
 unsigned guard_bad=0;for(unsigned i=0;i<256;i++)guard_bad+=c->busRead8(c,0x03006000+i)!=0xa5;
 fprintf(stderr,"stack_guard_changed=%u scene=%u\n",guard_bad,scene);
 if(guard_bad)return 7;
 screenshot(argv[1],scene,"final",pixels);
 if(scene>=10&&peak_scene_score)screenshot(argv[1],scene,"peak-effects",peak_pixels);
 free(peak_pixels);
 c->deinit(c);free(pixels);return 0;
}
