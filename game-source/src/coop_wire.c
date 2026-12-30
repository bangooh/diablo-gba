#include <stddef.h>
/* W5. Host-driven lockstep over either RFU or multiplayer cable.
 * Every request is idempotent: the client replays its last response until
 * a newer sequence arrives. Physical SIO positions are never hero indexes. */
#include "coop.h"
#include "link.h"
#include "audio.h"
#include "w5.h"
#include "coop_codec.h"
#include "generation_context.h"
#define REG(a) (*(volatile uint16_t*)(a))
static unsigned wire_id,wire_members,wire_seq,elapsed,deadline;
#include "link_diag.inc"
enum { POLL=1,KEYS,VALUES,DO,HELLO,OFFER,PULL,PARTY,SNAP,VERIFY,ACCEPT,ABORT,TRAVEL,LEAVE,CLOSE,EVICT,READY,
       SHORT=8,LONG=42,PART=72,PER_SEC=16384,VERSION=0x95d5 };
typedef struct {uint16_t v[42];} Pkt;
typedef struct {uint16_t v[8];} Reply;
typedef struct {
 Reply reply;
 unsigned identity[4],request_hash;
 uint16_t last,nonce,pending_token,last_poll;
 uint8_t slot[4],pending,missing,radio_mask,dirty,reserved,requested,connected;
 uint16_t scan,clock;
} Session;
static Session net;
static unsigned bit(unsigned i){return 1u<<i;}
static void copy(void *d,const void *s,unsigned n){
 for(unsigned i=0;i<n;i++)((uint8_t*)d)[i]=((const uint8_t*)s)[i];
}
static unsigned get32(const uint16_t *v){return v[0]|((unsigned)v[1]<<16);}
static void put32(uint16_t *v,unsigned x){v[0]=x;v[1]=x>>16;}
static unsigned crc(const uint16_t *v,unsigned n){
 // CRC-16/CCITT folded one byte at a time.
 unsigned h=VERSION;const uint8_t *p=(const uint8_t*)v;
 for(unsigned i=0;i<2*n;i++){unsigned z=(h>>8)^p[i];z^=z>>4;h=((h<<8)^(z<<12)^(z<<5)^z)&65535;}
 return h;
}
static void start(unsigned limit){net.clock=audio_game_clock();deadline=limit;elapsed=0;}
static int expired(void){
 uint16_t now=audio_game_clock();elapsed+=(uint16_t)(now-net.clock);net.clock=now;return elapsed>=deadline;
}
static void make_reply(unsigned tag,unsigned seq){
 uint16_t *v=net.reply.v;v[0]=0x5a00|(wire_id<<5)|tag;v[1]=seq;v[7]=crc(v,7);
}
static void answer(unsigned tag){make_reply(tag,net.last);}
static unsigned next_seq(void){wire_seq=(wire_seq+1)&65535;return wire_seq;}
static void seal(Pkt *p,unsigned tag,unsigned n){
 p->v[0]=0x9500|tag;p->v[1]=next_seq();p->v[n-1]=crc(p->v,n-1);
}
static void forget(unsigned id,int reserve){
 if(reserve)net.reserved|=bit(id);else net.reserved&=~bit(id);
 if(net.slot[id]&&net.slot[id]!=net.pending)w_disconnect(net.slot[id]);
 net.slot[id]=0;
}
static void membership(unsigned m){
 wire_members=m;link_state.members=m;link_diag.members=m;
}
unsigned coop_wire_members(void){return wire_members;}
unsigned coop_wire_missing(void){return net.missing;}
void coop_wire_recovery(unsigned enabled){net.connected=enabled;}
int coop_wire_begin(unsigned id,unsigned mask){
 net=(Session){0};wire_id=id;wire_seq=0;
 membership(mask);net.scan=audio_game_clock()-PER_SEC;net.last_poll=net.scan;
 return !id&&mask==1;
}
void coop_wire_park(void){link_close();}
void coop_wire_end(void){link_close();}
// Capture a join request without making it a voting member. An unaffiliated
// console must send a full, checksummed HELLO before the host freezes.
static void observe(unsigned slot,uint16_t *r){
 if(net.pending||wire_members==15||r[0]!=(0x5a00|HELLO)||r[2]!=VERSION||!r[1])return;
 net.pending=slot;net.pending_token=r[1];net.request_hash=get32(r+3);net.requested=r[5]==1;
}
static void poll_radio(void){
 uint16_t t=audio_game_clock();
 if(link_state.radio&&(uint16_t)(t-net.scan)>2300){
  int m=w_radio_scan();if(m>=0)net.radio_mask=m;net.scan=t;
 }
}
// Repeat until all intended logical IDs have replied. Replies are gathered
// separately so one late peer cannot erase an acknowledgement from another.
static unsigned call(Pkt *p,unsigned tag,unsigned n,unsigned mask,Reply *answers,unsigned limit){
 unsigned got=1,pass=0;seal(p,tag,n);start(limit);
 // On a cable the acknowledgement to a long block cannot come until the
 // *next* transfer. Clock a short duplicate probe instead of a second block.
 Pkt probe={0};
 if(n==LONG&&!link_state.radio){
  probe.v[0]=0x9500|POLL;probe.v[1]=wire_seq;probe.v[7]=crc(probe.v,7);
 }
 do{
  uint16_t r[4][8]={{0}};
  if(n==LONG&&!link_state.radio&&(pass++&1))w_host_io(probe.v,SHORT,r);
  else w_host_io(p->v,n,r);
  diag_transfer();
  for(unsigned s=1;s<4;s++){
   uint16_t *q=r[s];if((q[0]&0xff80)!=0x5a00||q[7]!=crc(q,7))continue;
   if((q[0]&31)==HELLO){observe(s,q);continue;}
   unsigned id=(q[0]>>5)&3;
   if(!id||!(mask&bit(id))||q[1]!=wire_seq||(q[0]&31)!=tag)continue;
   if(tag==OFFER&&id==p->v[2]&&(s!=net.pending||q[2]!=net.pending_token))continue;
   if(answers)copy(&answers[id],q,16);
   net.slot[id]=s;got|=bit(id);
  }
  net.missing=mask&~got;
  if((got&mask)==mask)return got;
 }while(!expired());
 return got;
}
static int all(Pkt *p,unsigned tag,unsigned n,unsigned mask,Reply *a,unsigned limit){
 return (call(p,tag,n,mask,a,limit)&mask)==mask;
}
// A waiting guest acknowledges only the offer addressed to its physical slot
// and its per-attempt nonce. In a session older packets are ignored.
static unsigned receive(Pkt *p,unsigned limit,unsigned seeking){
 start(limit);
 do{
  if(seeking&&!(REG(0x04000130)&2))return 0;
  int n=w_guest_io(net.reply.v,p->v);
  if(n!=SHORT&&n!=LONG)continue;
  if((p->v[0]&0xff00)!=0x9500||p->v[n-1]!=crc(p->v,n-1))continue;
  unsigned tag=p->v[0]&255;
  if((tag==SNAP||tag==PARTY||tag==TRAVEL)!=(n==LONG))continue;
  if(tag==POLL)continue;
  if(seeking){
   if(tag!=OFFER||p->v[3]!=net.nonce||p->v[4]!=link_state.slave)continue;
  }else{
   unsigned age=(uint16_t)(p->v[1]-net.last);if(!age||age>=32768)continue;
  }
  net.last=p->v[1];wire_seq=net.last;diag_transfer();
  return tag;
 }while(!expired());
 return 0;
}
static void linger(void){
 Pkt p;start(6000);do{w_guest_io(net.reply.v,p.v);}while(!expired());
}
static int fail(unsigned expected,unsigned actual){return link_diag_fault(LE_CONTROL,expected,actual);}
static int evicted(Pkt *p);
static int w5_incoming(Pkt *p,CharacterState *own);
static int frame(unsigned cmd,unsigned local,uint16_t out[4],unsigned hash,unsigned flag,unsigned *control){
 diag_phase(cmd==KEYS?LP_INPUT_VALUES:LP_REQUEST);
 unsigned input=cmd==KEYS, limit=input?5*PER_SEC:30*PER_SEC;
 Pkt p={0};unsigned any=flag;
 for(unsigned i=0;i<4;i++)out[i]=0;
 if(!wire_id){
  out[0]=local;
  if(wire_members==1){if(control)*control=any;return 1;}
  Reply a[4];p.v[2]=hash;
  unsigned got=call(&p,cmd,SHORT,wire_members,a,limit);
  if(got!=wire_members){
   if(!input)return fail(wire_members,got);
   unsigned lost=wire_members&~got;
   for(unsigned i=1;i<4;i++)if(lost&bit(i))forget(i,1);
   membership(got);net.dirty=1;return 32;
  }
  for(unsigned i=1;i<4;i++)if(wire_members&bit(i)){
   if(a[i].v[4]!=hash)return link_diag_fault(LE_HASH,hash,a[i].v[4]);
   out[i]=a[i].v[2];any|=a[i].v[3];
  }
  for(unsigned i=0;i<4;i++)p.v[2+i]=out[i];p.v[6]=any;
  if(!all(&p,DO,SHORT,wire_members,0,limit)){
   if(!input)return fail(DO,0);
   unsigned gone=net.missing;
   for(unsigned i=1;i<4;i++)if(gone&bit(i))forget(i,1);
   membership(wire_members&~gone);net.dirty=1;
  }
 }else{
  unsigned tag=receive(&p,30*PER_SEC,0);
  if(input&&tag==ABORT){answer(ABORT);return W5_JOIN;}
  if(input&&tag==OFFER)return w5_incoming(&p,0);
  if(input&&tag==EVICT)return evicted(&p);
  if(input&&!tag)return link_diag_fault(LE_RECEIVE_TIMEOUT,KEYS,0);
  if(tag!=cmd)return fail(cmd,tag);
  net.reply.v[2]=local;net.reply.v[3]=flag;net.reply.v[4]=hash;
  answer(cmd);
  if(hash!=p.v[2])return link_diag_fault(LE_HASH,p.v[2],hash);
  tag=receive(&p,30*PER_SEC,0);
  if(input&&tag==EVICT)return evicted(&p);
  if(input&&!tag)return link_diag_fault(LE_RECEIVE_TIMEOUT,DO,0);
  if(tag!=DO||p.v[2+wire_id]!=local)return fail(DO,tag);
  for(unsigned i=0;i<4;i++)out[i]=p.v[2+i];
  any=p.v[6];answer(DO);
  // Return this acknowledgement before rendering or performing flash I/O.
  // The cached reply remains live if this copy is lost.
  if(link_state.radio)w_radio_send(net.reply.v,8);
  else w_guest_io(net.reply.v,p.v);
 }
 if(control)*control=any;
 return 1;
}
int coop_wire_frame(uint16_t v,uint16_t out[4],uint16_t hash){return frame(VALUES,v,out,hash,0,0);}
int coop_wire_commit_frame(uint16_t v,uint16_t out[4],uint16_t hash){return coop_wire_frame(v,out,hash);}
int coop_wire_remove(unsigned mask){
 Pkt p={0};p.v[2]=wire_members&~mask;
 if(!wire_id){
  if(!all(&p,LEAVE,SHORT,wire_members,0,5*PER_SEC))return 0;
  for(unsigned i=1;i<4;i++)if(mask&bit(i))forget(i,0);
 }else{
  if(receive(&p,30*PER_SEC,0)!=LEAVE||p.v[2]!=(wire_members&~mask))return 0;
  answer(LEAVE);if(mask&bit(wire_id))linger();
 }
 net.dirty=1;membership(p.v[2]);return 1;
}
int coop_wire_finish(void){
 Pkt p={0};
 if(wire_id){if(receive(&p,30*PER_SEC,0)!=CLOSE)return 0;answer(CLOSE);linger();return 1;}
 return all(&p,CLOSE,SHORT,wire_members,0,4*PER_SEC);
}
// Per-block compression uses the same bounded encoder as the wired campaign.
// Packet count, raw size, offsets and encoded length are checked on every fragment.
static int txblock(unsigned tag,unsigned index,const void *data,unsigned bytes,unsigned mask){
 if(!bytes||bytes>256)return 0;
 uint8_t packed[256];unsigned z=coop_lz_pack(data,bytes,packed,bytes);
 unsigned len=(z&&z<bytes)?z:bytes;const uint8_t *src=len<bytes?packed:data;
 Pkt p={0};
 for(unsigned at=0;at<len;at+=PART){
  p.v[2]=index;p.v[3]=len;p.v[4]=at;
  copy(p.v+5,src+at,len-at>PART?PART:len-at);
  if(!all(&p,tag,LONG,mask,0,tag==TRAVEL?30*PER_SEC:4*PER_SEC))return 0;
 }
 return 1;
}
static int rxblock(unsigned tag,unsigned index,void *data,unsigned bytes){
 uint8_t buf[256];Pkt p;unsigned len=bytes;
 if(!bytes||bytes>256)return 0;
 for(unsigned at=0;at<len;at+=PART){
  unsigned t=receive(&p,30*PER_SEC,0);
  if(t!=tag||p.v[2]!=index||p.v[4]!=at||!p.v[3]||p.v[3]>bytes||(at&&len!=p.v[3]))return 0;
  len=p.v[3];copy(buf+at,p.v+5,len-at>PART?PART:len-at);answer(tag);
 }
 if(len<bytes)return coop_lz_unpack(buf,len,data,bytes);
 copy(data,buf,len);return 1;
}
int coop_wire_block(void *data,unsigned bytes){
 if(wire_members==1)return 1;
 return wire_id?rxblock(TRAVEL,bytes,data,bytes):txblock(TRAVEL,bytes,data,bytes,wire_members);
}
// Snapshot spans are fixed at build time. No sender-supplied RAM addresses,
// function pointers, rendering caches, local settings or Flash records.
static int snapshot(unsigned id){
 GameGenerationState gen={0};uint8_t explored[200];
 if(!wire_id){game_generation_capture(&gen);game_explore_export(explored);}
 WSpan extra[]={{gen.quest_cells,sizeof(gen)-offsetof(GameGenerationState,quest_cells)},WPART(explored),{0,0}};
 const WSpan *allparts[]={w_core,w_coop,w_ai,w_spells,w_arrows,w_items,extra,0};
 unsigned i=0,at=0,n=0;
 for(unsigned l=0;allparts[l];l++)for(const WSpan *p=allparts[l];p->p;p++)n+=p->n;
 const WSpan *s=allparts[0];
 for(unsigned block=0;n;block++){
  uint8_t buf[256];unsigned bytes=n>256?256:n;
  if(wire_id&&!rxblock(SNAP,block,buf,bytes))return 0;
  for(unsigned j=0;j<bytes;j++){
   uint8_t *ptr=(uint8_t*)s->p+at++;
   if(wire_id)*ptr=buf[j];else buf[j]=*ptr;
   if(at==s->n){at=0;if(!(++s)->p)s=allparts[++i];}
  }
  if(!wire_id&&!txblock(SNAP,block,buf,bytes,1|bit(id)))return 0;
  n-=bytes;
  if(!(block&3)||!n)w5_progress(n?block+1:90);
 }
 if(wire_id){game_generation_apply(&gen);game_explore_import(explored);}
 return 1;
}
static int share_player(CoopPlayer *candidate,unsigned voters){
 for(unsigned at=0;at<sizeof(*candidate);at+=256){
  unsigned n=sizeof(*candidate)-at;if(n>256)n=256;
  void *buf=(uint8_t*)candidate+at;
  if(wire_id?!rxblock(PARTY,at,buf,n):!txblock(PARTY,at,buf,n,voters))return 0;
 }
 return 1;
}
static int evicted(Pkt *p){
 unsigned m=p->v[2];if((m&~wire_members)||!(m&1))return 0;
 if(!(m&bit(wire_id)))return link_diag_fault(LE_DEPARTED,wire_members,m);
 answer(EVICT);membership(m);net.dirty=0;return 16|m;
}
static int publish_loss(void){
 for(unsigned i=0;i<3;i++){
  Pkt p={0};p.v[2]=wire_members;
  unsigned got=call(&p,EVICT,SHORT,wire_members,0,5*PER_SEC);
  if(got==wire_members){net.dirty=0;return 16|got;}
  for(unsigned j=1;j<4;j++)if(net.missing&bit(j))forget(j,1);
  membership(got);
 }
 net.dirty=0;return 16|wire_members;
}
// Non-members wait here. Current players only stage the new character.
// PULL/SNAP travel solely between the host and new console, so established
// guests keep their existing world even when an upload is interrupted.
static int w5_incoming(Pkt *p,CharacterState *own){
 unsigned id=p->v[2],old=p->v[5],resume=p->v[6];
 if(!id||id>3||!(old&1)||(old&~15)||(old&bit(id))||(!own&&old!=wire_members))return 0;
 if(own){wire_id=id;link_state.role=id;membership(old);net.reply.v[2]=net.nonce;}
 answer(OFFER);
 CoopPlayer pending={0};unsigned phase=0;
 if(own&&!resume){
  for(unsigned at=0;at<sizeof(*own);at+=10){
   unsigned tag=receive(p,8*PER_SEC,0);
   if(tag!=PULL||p->v[2]!=at)return 0;
   unsigned n=sizeof(*own)-at;copy(net.reply.v+2,(uint8_t*)own+at,n>10?10:n);answer(PULL);
  }
 }
 // Old guests skip the hero upload and snapshot. Avoid consuming the first
 // PARTY block while waiting for the host's explicit READY marker.
 for(;;){
  unsigned tag=receive(p,15*PER_SEC,0);
  if(tag==READY){answer(READY);break;}
  if(tag==ABORT){answer(ABORT);return own?0:W5_JOIN;}
  if(tag!=PULL)return 0;
 }
 if(!share_player(&pending,0))goto interrupted;
 if(own){
  if(!snapshot(id))return 0;
  if(!w5_ready())return 0;
 }
 for(;;){
  unsigned tag=receive(p,20*PER_SEC,0);
  if(tag==ABORT){answer(ABORT);return own?0:W5_JOIN;}
  if(tag==SNAP&&!own){if(!(p->v[2]&3))audio_update();continue;}
  if(tag==VERIFY){
   if(!own&&!w5_ready())return 0;
   net.reply.v[2]=coop_hash;net.reply.v[3]=coop_hash>>16;
   put32(net.reply.v+4,coop_ticks);net.reply.v[6]=id;
   answer(VERIFY);phase=1;continue;
  }
  if(tag!=ACCEPT||!phase||p->v[2]!=id||p->v[3]!=(old|bit(id)))return 0;
  if(!w5_add_player(id,resume,&pending))return 0;
  membership(old|bit(id));net.connected=1;
  put32(net.reply.v+2,coop_hash);answer(ACCEPT);
  return W5_JOIN;
 }
 interrupted:
 if(!own){answer(ABORT);return W5_JOIN;}
 return 0;
}
int w5_accept(void *own){
 Pkt p;net=(Session){0};wire_id=0;
 net.nonce=(uint16_t)(audio_game_clock()^REG(0x04000006)*317u^0x58ae);if(!net.nonce)net.nonce=1;
 net.reply.v[2]=VERSION;put32(net.reply.v+3,coop_block_crc(own,sizeof(CharacterState),VERSION));
 net.reply.v[5]=link_state.search==2;make_reply(HELLO,net.nonce);
 if(receive(&p,90*PER_SEC,1)!=OFFER)return 0;
 return w5_incoming(&p,own)==W5_JOIN;
}
static int invite(void){
 unsigned id=0,resume=0;
 // SELECT may restore an inactive slot only on a unique save match.
 // Identical, freshly created characters cannot identify different owners.
 if(net.requested)for(unsigned j=1;j<4;j++)if((net.reserved&bit(j))&&net.identity[j]==net.request_hash){
  if(id){id=resume=0;break;}
  id=j;resume=1;
 }
 if(!id)for(unsigned j=1;j<4;j++)if(!((wire_members|net.reserved|coop_cpu_mask)&bit(j))){id=j;break;}
 if(!id)for(unsigned j=1;j<4;j++)if(!((wire_members|net.reserved)&bit(j))){id=j;break;}
 if(!id)for(unsigned j=1;j<4;j++)if(!(wire_members&bit(j))){id=j;break;}
 if(!id){net.pending=0;return W5_JOIN;}
 Pkt p={0};unsigned voters=wire_members|bit(id);
 Reply a[4];CoopPlayer candidate={0};
 p.v[2]=id;p.v[3]=net.pending_token;p.v[4]=net.pending;p.v[5]=wire_members;p.v[6]=resume;
 if(!all(&p,OFFER,SHORT,voters,0,3*PER_SEC))goto cancel;
 w5_progress(0);
 if(!resume){
  for(unsigned at=0;at<sizeof(CharacterState);at+=10){
   p.v[2]=at;
   if(!all(&p,PULL,SHORT,1|bit(id),a,2*PER_SEC))goto cancel;
   unsigned n=sizeof(CharacterState)-at;copy((uint8_t*)&candidate.hero+at,a[id].v+2,n>10?10:n);
  }
  if(coop_block_crc((uint8_t*)&candidate.hero,sizeof(CharacterState),VERSION)!=net.request_hash)goto cancel;
 }else candidate=coop_players[id];
 if(!w5_prepare(id,resume,&candidate))goto cancel;
 if(!all(&p,READY,SHORT,voters,0,4*PER_SEC))goto cancel;
 if(!share_player(&candidate,voters))goto cancel;
 if(!snapshot(id))goto cancel;
 if(!w5_ready()||!all(&p,VERIFY,SHORT,voters,a,10*PER_SEC))goto cancel;
 for(unsigned i=1;i<4;i++)if(voters&bit(i)){
  if(get32(a[i].v+2)!=coop_hash||get32(a[i].v+4)!=coop_ticks||a[i].v[6]!=id)goto cancel;
 }
 // Once committed, never roll back a player who may already be active.
 p.v[2]=id;p.v[3]=voters;
 if(!w5_add_player(id,resume,&candidate))goto cancel;
 net.identity[id]=net.request_hash;net.reserved&=~bit(id);net.pending=0;
 membership(voters);
 unsigned got=call(&p,ACCEPT,SHORT,voters,a,10*PER_SEC);
 for(unsigned i=1;i<4;i++)if((got&bit(i))&&get32(a[i].v+2)!=coop_hash)got&=~bit(i);
 if(got!=voters){
  for(unsigned j=1;j<4;j++)if((voters&~got)&bit(j))forget(j,1);
  membership(got);net.dirty=1;
 }
 return W5_JOIN;
 cancel:
 // The original party is unchanged. Requesters never acquire save rights.
 all(&p,ABORT,SHORT,wire_members,0,3*PER_SEC);
 if(net.pending)w_disconnect(net.pending);
 net.pending=0;return W5_JOIN;
}
int coop_wire_input(uint16_t local,uint16_t values[4],uint16_t hash,unsigned flag,unsigned *control){
 if(!wire_id){
  poll_radio();
  if(net.dirty)return publish_loss();
  if(net.connected&&net.pending&&wire_members!=15&&w5_can_join())return invite();
  uint16_t now=audio_game_clock();
  if(wire_members==1&&(uint16_t)(now-net.last_poll)>=1500){
   net.last_poll=now;
   if(!link_state.radio||net.radio_mask){Pkt p={0};call(&p,POLL,SHORT,1,0,0);}
  }
 }
 int r=frame(KEYS,local,values,hash,flag,control);
 return r==32?publish_loss():r;
}
