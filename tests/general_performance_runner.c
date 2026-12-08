#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <stdio.h>
#include <stdlib.h>
static void quiet(struct mLogger*a,int b,enum mLogLevel c,const char*d,va_list e){(void)a;(void)b;(void)c;(void)d;(void)e;}
int main(int argc,char**argv){
 if(argc!=6)return 2;
 unsigned ctl=strtoul(argv[2],0,0),counter=strtoul(argv[3],0,0),profile=strtoul(argv[4],0,0),scene=atoi(argv[5]);
 struct mLogger log={.log=quiet};mLogSetDefaultLogger(&log);
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 3;
 color_t*pixels=calloc(256*256,sizeof(color_t));c->setVideoBuffer(c,pixels,256);
 mCoreConfigInit(&c->config,"general-perf");mCoreConfigSetDefaultValue(&c->config,"idleOptimization","detect");mCoreLoadConfig(c);
 if(!mCoreLoadFile(c,argv[1]))return 4;c->reset(c);
 for(unsigned boot=0;boot<6000;boot++){c->runFrame(c);if(c->busRead32(c,ctl+4)==123)break;}c->busWrite32(c,ctl,scene);
 unsigned load;for(load=0;load<6000;load++){c->runFrame(c);if(c->busRead32(c,ctl+4)==1)break;}
 if(load==6000){printf("{\"error\":\"load timeout\",\"scene\":%u}\n",scene);return 5;}
 unsigned prev=0,start=0,changes=0,last=0,maxgap=0,hist[100]={0},sum=0,peak=0,positions=0,oldpos=0,casts=0;
 for(unsigned f=0;f<1920;f++){
  unsigned key=0;
  if(scene==2||(scene>=3&&scene<=6)){unsigned keys[]={16,128,32,64};key=keys[(f/120)%4];}
  if(scene==7)key=1;
  c->setKeys(c,key);c->runFrame(c);
  unsigned cur=c->busRead32(c,counter)>>1,pos=c->busRead32(c,ctl+16);
  if(f==119){start=prev=cur;last=f;oldpos=pos;casts=c->busRead32(c,ctl+20);}
  if(f<120)continue;
  if(pos!=oldpos){positions++;oldpos=pos;}
  if(cur!=prev){unsigned gap=f-last;if(gap>maxgap)maxgap=gap;hist[gap<100?gap:99]++;last=f;changes++;prev=cur;unsigned cost=c->busRead16(c,profile);sum+=cost;if(cost>peak)peak=cost;}
 }
 printf("{\"scene\":%u,\"load_frames\":%u,\"commits\":%u,\"samples\":%u,\"max_gap\":%u,\"draw_ticks_sum\":%u,\"draw_ticks_peak\":%u,\"position_changes\":%u,\"casts\":%u,\"state\":%u,\"placed\":%u,\"hist\":[",scene,load,prev-start,changes,maxgap,sum,peak,positions,c->busRead32(c,ctl+20)-casts,c->busRead32(c,ctl+24),c->busRead32(c,ctl+28));
 for(unsigned i=0;i<100;i++)printf("%s%u",i?",":"",hist[i]);puts("]}");
 char path[1024];snprintf(path,sizeof(path),"%s-scene%u.ppm",argv[1],scene);FILE*out=fopen(path,"wb");
 if(out){fprintf(out,"P6\n240 160\n255\n");for(unsigned y=0;y<160;y++)for(unsigned x=0;x<240;x++){unsigned v=pixels[y*256+x];fputc(v&255,out);fputc((v>>8)&255,out);fputc((v>>16)&255,out);}fclose(out);}
 c->deinit(c);free(pixels);return 0;
}
