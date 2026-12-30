// No SIO interrupt handler, DMA channel or timer is allocated by this adapter.
#include "rfu/LinkRawWireless.hpp"
using R=LinkRawWireless;
inline void *operator new(__SIZE_TYPE__,void*p)noexcept{return p;}
alignas(R) static unsigned char storage[sizeof(R)];
static bool live,connecting;
static unsigned char clientSlot;

static R &rf(){return *reinterpret_cast<R*>(storage);}
static constexpr unsigned GAME=0x5d95;
extern "C" {
void w_radio_stop(){
 if(live){rf().deactivate();rf().~R();live=false;}
}
int w_radio_present(){
 clientSlot=0;
 w_radio_stop();
 new(storage) R{};live=true;
 if(rf().activate(false))return 1;
 rf().~R();live=false;return 0;
}
int w_radio_host(){
 return live&&rf().setup(4)&&rf().broadcast("DIABLO W5","PARTY",GAME)&&rf().startHost();
}
int w_radio_search(){
 connecting=false;
 return live&&rf().setup(5)&&rf().broadcastReadStart();
}
int w_radio_find(){
 if(!live)return -1;
 if(!connecting){
  R::BroadcastReadPollResponse r{};
  if(!rf().broadcastReadPoll(r))return -1;
  for(unsigned i=0;i<r.serversSize;i++){
   const auto &s=r.servers[i];
   if(s.gameId!=GAME||s.nextClientNumber>=3)continue;
   unsigned k=0;while(k<9&&s.gameName[k]=="DIABLO W5"[k])++k;
   if(k!=9||s.gameName[k])continue;
   if(!rf().broadcastReadEnd()||!rf().connect(s.id))return -1;
   connecting=true;break;
  }
  return 0;
 }
 R::ConnectionStatus s{};
 if(!rf().keepConnecting(s))return -1;
 if(s.phase==R::ConnectionPhase::STILL_CONNECTING)return 0;
 if(s.phase!=R::ConnectionPhase::SUCCESS||s.assignedClientNumber>=3||!rf().finishConnection())return -1;
 clientSlot=rf().currentPlayerId();
 return clientSlot;
}
int w_radio_scan(){
 R::PollConnectionsResponse r{};
 if(!live||!rf().pollConnections(r))return -1;
 unsigned m=0;
 for(unsigned i=0;i<r.connectedClientsSize;i++)if(r.connectedClients[i].clientNumber<3)m|=2u<<r.connectedClients[i].clientNumber;
 return m;
}
void w_radio_kick(unsigned n){
 if(live&&n>0&&n<4)rf().disconnectClient(n==1,n==2,n==3,false);
}
int w_radio_send(const unsigned short *data,unsigned words){
 if(!live||(words!=8&&words!=42))return 0;
 // A failed 0x24 or 0x26 clears the library's currentPlayerId to zero.
 // Never encode a client response with the host header. Re-read the
 // adapter's live session without logging out or accepting a new slot.
 if(clientSlot&&(rf().getState()!=R::State::CONNECTED||rf().currentPlayerId()!=clientSlot)){
  if(!rf().restoreExistingConnection()||rf().getState()!=R::State::CONNECTED||
     rf().currentPlayerId()!=clientSlot)return 0;
 }
 unsigned v[21];
 for(unsigned i=0;i<words/2;i++)v[i]=data[2*i]|(unsigned(data[2*i+1])<<16);
 return rf().sendData(v,words/2);
}
// Decode each RFU slot separately. A client never consumes another client's payload.
int w_radio_recv(unsigned short *out,unsigned host){
 R::ReceiveDataResponse r{};
 if(!live||!rf().receiveData(r))return 0;
 unsigned p=0,got=0;
 for(unsigned j=0;j<5;j++){
  unsigned n=r.sentBytes[j];
  if(n%4||p+n/4>r.dataSize)return 0;
  if((host&&j&&j<4&&n==16)||(!host&&!j&&(n==16||n==84))){
   auto *d=out+(host?j*8:0);
   for(unsigned i=0;i<n/4;i++){unsigned v=r.data[p+i];d[i*2]=v;d[i*2+1]=v>>16;}
   got=host?1:n/2;
  }
  p+=n/4;
 }
 return got;
}
}
