/* Exercise the same link_open/close and host/guest dispatch as the cartridge.
 * The transport registers and RFU device are the only fakes in this test. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "link.h"
volatile uint16_t link_test_regs[0x210/2];
static unsigned clock16, radio, running, ready, host_ok, send_ok, calls, kicked;
unsigned audio_game_clock(void){return ++clock16;}
int w_radio_present(void){running=radio;return radio;}
void w_radio_stop(void){running=0;}
int w_radio_host(void){assert(running);return host_ok;}
int w_radio_search(void){assert(running);return host_ok;}
int w_radio_find(void){assert(running);return ready;}
void w_radio_kick(unsigned slot){assert(running);kicked=slot;}
int w_radio_send(const uint16_t *data,unsigned words){
 assert(running);assert(words==8||words==42);assert(data[0]==0x9507);
 calls++;return send_ok;
}
int w_radio_recv(uint16_t *data,unsigned host){
 assert(running);data[host?8:0]=0x9507;return host?8:42;
}
int main(void){
 uint16_t tx[42]={0x9507}, rx[4][8]={{0}}, packet[42]={0};
 for(unsigned pass=0;pass<2;pass++){
  radio=0;link_open();
  assert(!link_state.radio&&link_state.members==1&&!link_state.search);
  assert(link_test_regs[0x128/2]==0x6003&&link_test_regs[0x12a/2]==65535);
  assert(link_host()&&link_state.active&&!link_state.role);
  kicked=0;w_disconnect(1);assert(!kicked);link_close();
  assert(!link_state.active&&!link_state.search);
  link_open();assert(link_search()&&link_state.search&&link_find()==1);
  assert(!w_guest_io(tx,packet)); /* no clock from the other end */
  link_close();
  radio=1;host_ok=0;link_open();
  assert(link_state.radio&&!link_host()&&!link_state.active);
  assert(!link_search()&&!link_state.search);
  host_ok=1;assert(link_host()&&link_state.active);
  send_ok=0;calls=0;memset(rx,0,sizeof rx);
  w_host_io(tx,42,rx);assert(calls==1&&!rx[1][0]);
  send_ok=1;w_host_io(tx,8,rx);assert(calls==2&&rx[1][0]==0x9507);
  for(unsigned slot=1;slot<=3;slot++){w_disconnect(slot);assert(kicked==slot);}
  link_close();assert(!running&&!link_state.active);
  link_open();assert(link_search());ready=0;assert(!link_find());
  ready=2;assert(link_find()==2);
  send_ok=0;assert(!w_guest_io(tx,packet));
  send_ok=1;assert(w_guest_io(tx,packet)==42&&packet[0]==0x9507);
  link_close();assert(!running&&!link_state.search);
 }
 puts("Cable and wireless lobby lifecycle, timeouts and dispatch PASS");
}
