#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <stdio.h>
#include <mgba/core/log.h>
static void quiet(struct mLogger*a,int b,enum mLogLevel c,const char*d,va_list e){(void)a;(void)b;(void)c;(void)d;(void)e;}
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc<3)return 2;
 struct mLogger log={.log=quiet};mLogSetDefaultLogger(&log);
 struct mCore *c=mCoreFind(argv[1]);if(!c||!c->init(c))return 3;
 color_t *pixels=calloc(256*256,sizeof(color_t));c->setVideoBuffer(c,pixels,256);
 mCoreConfigInit(&c->config,"animation-test");
 mCoreConfigSetDefaultValue(&c->config,"idleOptimization","detect");
 mCoreLoadConfig(c);
 if(!mCoreLoadFile(c,argv[1]))return 4;c->reset(c);
 unsigned addr=strtoul(argv[2],0,0),f;
 for(f=0;f<12000;f++){c->runFrame(c);if(c->busRead32(c,addr)==99)break;}
 if(argc>3){FILE *o=fopen(argv[3],"wb");fprintf(o,"P6\n240 160\n255\n");for(int y=0;y<160;y++)for(int x=0;x<240;x++){unsigned v=pixels[y*256+x];fputc(v&255,o);fputc((v>>8)&255,o);fputc((v>>16)&255,o);}fclose(o);}
 printf("{\"video_frames\":%u,\"values\":[",f);
 for(unsigned i=0;i<8;i++)printf("%s%u",i?",":"",c->busRead32(c,addr+4*i));puts("]}");
 c->deinit(c);free(pixels);return f==12000?5:0;
}
