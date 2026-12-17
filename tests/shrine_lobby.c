#include <assert.h>
#include <stdio.h>
#include "link.h"
static void send_packet(LinkState *a,LinkState *b,int old){
 uint16_t p[LINK_WORDS];
 for(int i=0;i<LINK_WORDS;i++)p[i]=link_next_word(a);
 if(old){p[4]=0xd108;p[9]=link_crc(p);}
 for(int i=0;i<LINK_WORDS;i++)link_receive(b,a->role,p[i]);
}
int main(void){
 for(unsigned n=2;n<=4;n++){
  LinkState s[4];
  for(unsigned i=0;i<n;i++)link_reset(s+i,i);
  for(unsigned i=1;i<n;i++)send_packet(s+i,s,1);
  assert(!s->connected && !s->packets && s->errors==n-1 && s->members==1);
  for(unsigned i=1;i<n;i++)send_packet(s+i,s,0);
  assert(s->connected && s->members==(1u<<n)-1 && !link_can_start_cpu(s));
  s->launch=1;
  for(unsigned i=1;i<n;i++){
   send_packet(s,s+i,0);
   assert(s[i].connected && s[i].launch && s[i].members==s->members);
   send_packet(s+i,s,0);
  }
  assert(s->launch_acks==s->members-1);
  for(int t=0;t<LINK_TIMEOUT;t++)for(unsigned i=0;i<n;i++)link_frame(s+i,0);
  for(unsigned i=0;i<n;i++)assert(!s[i].connected && !s[i].launch && link_can_start_cpu(s+i));
  printf("%uP D108 rejection, D109 roster, launch ACKs, timeout, CPU eligibility PASS\n",n);
 }
}
