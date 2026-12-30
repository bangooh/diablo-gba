// DRED09. Read leaves, bank commands and byte-program bursts in IWRAM.
// Interrupts remain available during the timer-driven completion wait.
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
static inline void send(V *p,U data,U op){
    H saved=IME;
    IME=0;
    SEND(p,data,op);
    IME=saved;
}
void select_bank(U b){send(BUS,b,0xb0);}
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
// A byte-program poll may have matched even when the fast compare does not.
// Compare the ENTIRE 4096-byte sector against the original page using two
// different RAM leaves. Never splice bytes or accept an incomplete pass.
// Publish both raw header samples and the two mismatch counts on failure.
static NOC int crosscheck(V *dest,const B *buf){
    B chunk[32];
    U h1=0,h2=0,bad1=0,bad2=0;
    for(U i=0;i<4096;i++){
        U x=ONE(dest+i);
        if(i<4)h1=(h1<<8)|x;
        bad1+=(x!=buf[i]);
    }
    for(U i=0;i<4096;i+=sizeof chunk){
        COPY(dest+i,chunk,sizeof chunk);
        for(U j=0;j<sizeof chunk;j++){
            if(i+j<4)h2=(h2<<8)|chunk[j];
            bad2+=(chunk[j]!=buf[i+j]);
        }
    }
    dred09_samples[0]=h1;dred09_samples[1]=h2;
    dred09_samples[2]=bad1|(bad2<<16);
    return !(bad1|bad2);
}
static NOC int recheck(U s,const B *buf,U first){
    V *dest=BUS+((s&15)<<12);
    if(!(s&15) && crosscheck(dest,buf))return 1;
    // Never treat the original mismatch as success. Require two complete
    // matching passes at one recovery stage, with no writes between.
    for(U n=0;n<4;n++){
        if(n==1)delay_id();
        // One last return to array reads if the first three checks failed.
        if(n==3){issue(0xf0);delay_id();}
        if(n>=2){select_bank(s>>4); (void)ONE(dest);}
        U m=COMPARE(dest,buf,4096);
        if(!m&&!COMPARE(dest,buf,4096) && ((s&15)||crosscheck(dest,buf)))return 1;
    }
    if(!(s&15) && crosscheck(dest,buf))return 1;
    STATUS=1400000000u+s*10000000+(4096-(first>>8))*1000+(first&255);
    return 0;
}
static NOC int write_once(U s,const B *buf,U head_last){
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
    /* DRED08: keep the sequential path unless verification of the header
     * actually failed at byte zero. Then erase that same target sector and
     * program its magic byte last. Never rewrite the accepted peer. */
    for(U n=0;n<4096;n++){
        U i=(n+head_last)&4095u;
        send(dest+i,buf[i],0xa0);
        if(await_value(dest+i,buf[i],10,&value)){
            STATUS=1000000000u+s*10000000+i*1000+value;return 0;
        }
    }
    if(!(s&15)){
        /* No intervening bank command: the last program poll already ran
         * in the target bank. Allow settling, then verify twice in place.
         * The archive checks independently reselect the bank and rehash. */
        delay_id();
        (void)ONE(dest+1);
    }else select_bank(bank);
    U mismatch=COMPARE(dest,buf,4096);
    if(!mismatch && !(s&15))mismatch=COMPARE(dest,buf,4096);
    if(!mismatch)return 1;
    return recheck(s,buf,mismatch);
}
int store_sector(U s,const B *buf){
    dred09_samples[2]=0;
    U head_last=0;
    for(U i=0;i<4;i++){
        if(write_once(s,buf,head_last))return 1;
        if(!(s&15) && STATUS-1400000000u-s*10000000u<=255u)head_last=1;
    }
    return 0;
}
