#include "link.h"
#include "audio.h"
LinkState link_state;
#ifdef LINK_HOST_TEST
extern volatile uint16_t link_test_regs[0x210/2];
#define IO(a) link_test_regs[(a)/2]
#else
#define IO(a) (*(volatile uint16_t*)(0x04000000u+(a)))
#endif
#define SIO IO(0x128)
#define TX IO(0x12a)
#define INTFLAG IO(0x202)
#define RCNT IO(0x134)
static uint16_t radio_time;
static void space_radio(void){
 // Bound adapter traffic when the other GBA is loading a scene or rendering.
 while((uint16_t)(audio_game_clock()-radio_time)<24){}
 radio_time=audio_game_clock();
}
static void cable(void){RCNT=0;SIO=0x6003;INTFLAG=128;TX=0xffff;}
void link_open(void){
 link_state=(LinkState){.members=1};
 link_state.radio=w_radio_present();
 if(!link_state.radio){cable();link_state.slave=!!(SIO&4);}
}
void link_close(void){
 w_radio_stop();
 cable();link_state.active=0;link_state.search=0;
}
int link_host(void){
 if(link_state.radio&&!w_radio_host())return 0;
 link_state.active=1;link_state.role=0;return 1;
}
int link_search(void){
 if(link_state.radio&&!w_radio_search())return 0;
 link_state.search=1;return 1;
}
int link_find(void){return link_state.radio?w_radio_find():1;}
void w_disconnect(unsigned slot){if(link_state.radio)w_radio_kick(slot);}

// The serial interrupt remains masked. Wait for a completed transfer before
// reading the four slots. CRC and sequence tags reject partial transfers.
static int send_word(unsigned value,uint16_t rx[4][8],unsigned index){
 unsigned t=audio_game_clock();
 while((SIO&0x88)!=8||!(RCNT&1)){if((uint16_t)(audio_game_clock()-t)>42)return 0;}
 TX=value;INTFLAG=128;SIO=0x6083;
 while((SIO&128)||!(INTFLAG&128)){
  if((uint16_t)(audio_game_clock()-t)>60){cable();return 0;}
 }
 if(index<8)for(unsigned i=1;i<4;i++)rx[i][index]=IO(0x120+2*i);
 INTFLAG=128;t=audio_game_clock();
 while((uint16_t)(audio_game_clock()-t)<5){}
 return 1;
}
void w_host_io(const uint16_t *tx,unsigned n,uint16_t rx[4][8]){
 if(link_state.radio){
  space_radio();
  if(!w_radio_send(tx,n))return;
  w_radio_recv(&rx[0][0],1);
  return;
 }
 // A separate size word lets all three guests prime their return slot.
 if(!send_word(0xb500|n,rx,8))return;
 for(unsigned i=0;i<n;i++)if(!send_word(tx[i],rx,i)){
  for(unsigned j=1;j<4;j++)rx[j][0]=0;
  return;
 }
}
static int read_word(unsigned span){
 unsigned t=audio_game_clock();
 while(!(INTFLAG&128)||(SIO&128))if((uint16_t)(audio_game_clock()-t)>span)return -1;
 int word=IO(0x120);INTFLAG=128;
 if((SIO>>4)&3)link_state.slave=(SIO>>4)&3;
 return word;
}
int w_guest_io(const uint16_t *reply,uint16_t *rx){
 if(link_state.radio){
  space_radio();
  if(!w_radio_send(reply,8))return 0;
  return w_radio_recv(rx,0);
 }
 int header=read_word(92);
 if(header!=0xb508&&header!=0xb52a)return 0;
 unsigned n=header&255;
 for(unsigned i=0;i<n;i++){
  TX=i<8?reply[i]:0xffff;
  int word=read_word(48);if(word<0)return 0;
  rx[i]=word;
 }
 return n;
}
