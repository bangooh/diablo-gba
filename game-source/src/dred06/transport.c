// Independent FLASH1M sector transport. Only reads from the 8-bit save bus
// are in IWRAM. Command issue and the timer wrapper run from ROM.
#include "de.h"
#define IME IO(0x208)
#define IE IO(0x200)
#define IF IO(0x202)
#define WAIT IO(0x204)
#define T2 IO(0x108)
#define T2CTL IO(0x10a)
#define VECTOR M32(0x03007ffc)
static inline void unlock(void){ BUS[0x5555]=0xaa;BUS[0x2aaa]=0x55; }
static NOC void issue(B c){ unlock(); BUS[0x5555]=c; }
void select_bank(U b){issue(0xb0);BUS[0]=b;}
static NOC void delay_id(void){for(volatile H i=20000;i;--i){}}
static inline void poll_leaf(void){
    // Refresh the reader after the erase command and before the byte loop.
    *(volatile U*)&ACTIVE->u[0]=*(const volatile U*)kimage;
}
int start_io(Saved *s){
    U state=((U(*)(void))(ACTIVE->b+160))();
    if((state&128)||(T2CTL&128)||(IE&32)||(IF&32)){ STATUS=902;return 0; }
    s->wait=WAIT; WAIT=s->wait|3;
    poll_leaf();
    issue(0x90);delay_id();
    U id=(U)ONE(BUS+1)<<8;id|=ONE(BUS);
    issue(0xf0);BUS[0x5555]=0xf0;delay_id();
    DEVICE=id;
    if(id!=0x1362&&id!=0x09c2){STATUS=100000+id;WAIT=s->wait;return 0;}
    s->ime=IME;IME=0;
    s->ie=IE;s->ctl=T2CTL;s->reload=T2;s->vector=VECTOR;
    CHAIN=s->vector;VECTOR=(U)ACTIVE->b+IRQR;
    IME=s->ime;
    return 1;
}
void end_io(Saved *s){
    IME=0;
    T2CTL=0;T2=s->reload;T2CTL=s->ctl;IF=32;
    IE=s->ie;VECTOR=s->vector;WAIT=s->wait;IME=s->ime;
}
// Always perform a final read on DQ5 or timeout. Return the last sample separately.
static NOC U await_value(V *p,B want,U limit,B *last){
    H saved=IME;IME=0;T2CTL=0;IE|=32;
    TICKS=limit;T2=65469;T2CTL=0xc2;IF=32;IME=1;
    U guard=limit*4096;U err=0;
    B seen;
    while((seen=ONE(p))!=want){
        if((seen&32)||!TICKS||!--guard){
            U why=(seen&32)?1:2;
            seen=ONE(p);
            if(seen!=want){BUS[0x5555]=0xf0;err=why;}
            break;
        }
    }
    IME=0;T2=0;T2CTL=0;IE&=~32;IF=32;IME=saved;
    // If the byte status failed, F0 has already returned to array mode.
    // Confirm twice from the same address before deciding to erase again.
    if(err && limit==10){
        delay_id();
        if(ONE(p)==want && ONE(p)==want)err=0;
    }
    *last=seen;
    return err;
}
// Keep the same page-level recovery and exact mismatch address.
// Retire the RED1-only last-page sampling trace to fit the scan checks.
static NOC int recheck(U s,const B *buf,U first){
    V *dest=BUS+((s&15)<<12);
    // Never treat the original mismatch as success. Require two complete
    // matching passes at one recovery stage, with no writes between.
    for(U n=0;n<4;n++){
        if(n==1)delay_id();
        // One last return to array reads if the first three checks failed.
        if(n==3){issue(0xf0);delay_id();}
        if(n>=2){select_bank(s>>4); (void)ONE(dest);}
        U m=COMPARE(dest,buf,4096);
        if(!m&&!COMPARE(dest,buf,4096))return 1;
    }
    STATUS=1400000000u+s*10000000+(4096-(first>>8))*1000+(first&255);
    return 0;
}
static NOC int write_once(U s,const B *buf){
    B value;
    U bank=s>>4;
    V *dest=BUS+((s&15)<<12);
    select_bank(bank);
    for(U inner=0;;inner++){
        issue(0x80);unlock();dest[0]=0x30;
        poll_leaf();
        U e=await_value(dest,255,2000,&value);
        if(!e)break;
        if(inner){STATUS=2000000+e*100000+s*1000+value;return 0;}
    }
    select_bank(bank);
    poll_leaf();
    for(U i=0;i<4096;i++){
        issue(0xa0);dest[i]=buf[i];
        if(await_value(dest+i,buf[i],10,&value)){
            STATUS=1000000000u+s*10000000+i*1000+value;return 0;
        }
    }
    select_bank(bank);
    U mismatch=COMPARE(dest,buf,4096);
    if(!mismatch)return 1;
    return recheck(s,buf,mismatch);
}
int store_sector(U s,const B *buf){
    for(U i=0;i<4;i++)if(write_once(s,buf))return 1;
    return 0;
}
