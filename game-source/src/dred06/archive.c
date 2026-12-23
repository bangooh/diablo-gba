// DGA6 logical payload, two 64 KiB generations. Keep the previously accepted
// bank intact. The sector containing the header is committed as one full page.
#include "de.h"
#define MAGIC 0x36414744u
#define LENGTH 65448
#define INIT 2166136261u
typedef void (*ReadFn)(void*,U,U);
typedef struct {Header h[2];int mask,bank;} View;
static void prepare(Kernel *k){
    for(U i=0;i<KSIZE/4;i++)k->u[i]=kimage[i];
    ACTIVE=k;
}
static void close_io(void){select_bank(0);ACTIVE=0;}
// A discarded sample after B0 is never substituted for the requested bytes.
static NOC void select_read(U b){ select_bank(b); (void)ONE(BUS); }
static void read_range(void*out,U off,U size){ COPY(BUS+32+off,(B*)out,size); }
static NOC int inspect(U bank,U n,U version,Header *h){
    select_read(bank);
    COPY(BUS,(B*)h,sizeof *h);
    if(h->magic!=MAGIC||h->version!=version||h->len!=n)return 0;
    U sum=FNV((B*)h+4,12,INIT);
    return FNV(BUS+32,n,sum)==h->hash;
}
static NOC void scan(View *v,U n,U ver){
    int a=inspect(0,n,ver,&v->h[0]);
    int b=inspect(1,n,ver,&v->h[1]);
    v->mask=a|(b<<1);
    U diff=v->h[1].gen-v->h[0].gen;
    int r=!a?(b?1:-1):(b&&diff&&diff<0x80000000u);
    if(BACKUP){int f=BACKUP-1;r=(v->mask & (1<<f))?f:-1;}
    v->bank=r;
}
int flash_save_empty(void){
    Kernel k;prepare(&k);
    int ok=1;
    for(U b=0;b<2;b++){
        select_read(b);
        for(U i=0;i<65536;i++)if(ONE(BUS+i)!=255){ok=0;goto out;}
    }
out:close_io();return ok;
}
int flash_save_open(U n,U ver,int(*accept)(ReadFn)){
    Kernel k;View v;int ok=0;
    LAST=0;BACKUP=0;if(n>65504)return 0;
    prepare(&k);scan(&v,n,ver);
    if(v.bank>=0)for(U i=0;i<2;i++){
        U b=v.bank^i;
        if(!(v.mask&(1<<b)))break;
        select_read(b);
        if(accept(read_range)){
            LAST=b+1;if(i)BACKUP=b+1;
            ok=1;break;
        }
    }
    close_io();return ok;
}
int flash_save_read_range(void *out,U n,U ver,U off,U size){
    Kernel k;View v;
    if(n>65504||off>n||size>n-off)return 0;
    prepare(&k);scan(&v,n,ver);LAST=v.bank+1;
    if(v.bank>=0){select_read(v.bank);read_range(out,off,size);}
    close_io();return v.bank>=0;
}
typedef struct { const Patch* patches; U count,n,ver;int reset; } Request;
// Sector 0 holds the entire v131 SaveMeta. Each generated floor has a
// 3168-byte record and may straddle two sectors. On a first visit the
// game supplies the whole record. Keep the destination's unused sectors,
// even if the two banks were originally initialized with different bytes.
static NOC U __attribute__((section(".extra"),long_call)) live_sectors(const Request *r){
    const Patch *a=r->patches;
    if(!r->count || a->off || a->bytes!=2088)return ~0u;
    if((__UINTPTR_TYPE__)a->ptr&3)return ~0u;
    U mask=((const U *)a->ptr)[0x374/4];
    if(mask>>20)return ~0u;
    U live=1;
    for(U base=32+2088;mask;base+=3168,mask>>=1){
        if(mask&1)live|=(1u<<(base>>12))|(1u<<((base+3167)>>12));
    }
    // Include every explicit patch independently of the floor mask.
    for(U j=1;j<r->count;j++){
        U base=a[j].off+32, end=base+a[j].bytes;
        for(U sec=base>>12;sec*4096<end;sec++)live|=1u<<sec;
    }
    return live;
}
static NOC U whole(U b){
    select_read(b);return FNV(BUS,65536,INIT);
}
static NOC int same_page(U b,U offset,const B *p,U used){
    for(U i=0;i<2;i++){
        select_read(b);
        if(COMPARE(BUS+offset,p,used))return 0;
    }
    return 1;
}
static NOC int write_archive(const Request *r,Work *w){
    View v,q;Header h;
    const U n=LENGTH;
    // Never downgrade to an older view if an earlier full scan saw
    // another valid bank. A changed mask or header invalidates the pair.
    scan(&v,n,r->ver);
    int valid=v.mask;
    for(U pass=1;;pass++){
        scan(&q,n,r->ver);
        valid|=q.mask;
        U why=910;
        if(v.mask==valid && q.mask==valid && v.bank==q.bank){
            if(!COMPARE((V*)&v.h,(B*)&q.h,sizeof v.h))break;
            why=911;
        }
        if(pass==4){STATUS=why;return 0;}
        COPY((V*)&q,(B*)&v,sizeof v);
    }
    int old=v.bank,copy=old>=0&&!r->reset;
    if(old<0&&(!r->reset||BACKUP)){STATUS=912;return 0;}
    U target=(old==0);
    U peer=whole(target^1);
    const U live=live_sectors(r);
    // Walk once in logical order to hash, retain no full-bank mirror.
    // Rebuild the header sector last, verifying it matches its first pass.
    Page *p=&w->page;
    U boundary=4096,word0=0,hash=INIT,oldsum=INIT,firstsum=INIT;
    if(copy)oldsum=FNV((B*)&v.h[old]+4,12,INIT);
    for(U step=0;step<=16;step++){
        U sec=step&15;
        U base=sec*4096;
        // A continuous read covers the remaining unpatched source bytes.
        // Keep the full original checksum, without selecting the same bank
        // once for each unused page.
        if(!(live>>sec)){
            if(copy){
                select_read(old);
                oldsum=FNV(BUS+base,LENGTH+32-base,oldsum);
            }
            step=15;
            continue;
        }
        if(copy){
            select_read(old);
            COPY(BUS+base,p->b,4096);
        }else{
            for(U i=0;i<1024;i++)p->words[i]=0;
        }
        U first=sec?0:32, end=sec==15?n+32-base:4096;
        if(copy&&step<16)oldsum=FNV(p->b+first,end-first,oldsum);
        if(!(live&(1u<<sec))){
            // Internal holes still participate in the expected checksum.
            select_read(target);
            hash=FNV(BUS+base,end,hash);
            continue;
        }
        if(!sec){
            p->h.magic=MAGIC;p->h.version=r->ver;p->h.len=n;
            p->h.gen=old<0?1:v.h[old].gen+1;
            p->words[5]=p->words[6]=p->words[7]=~0u;
            word0=FNV(p->b+4,12,INIT);
            if(!step)hash=word0;
        }
        for(U i=end;i<4096;i++)p->b[i]=255;
        for(U j=0;j<r->count;j++){
            const Patch *a=r->patches+j;
            U lo=a->off+32,hi=lo+a->bytes;
            U pos=lo>base?lo:base;
            if(hi>base+4096)hi=base+4096;
            for(;pos<hi;pos++)p->b[pos-base]=a->ptr[pos-lo];
        }
        if(step<16)hash=FNV(p->b+first,end-first,hash);
        if(!step){firstsum=hash;continue;}
        if(sec){
            boundary=base+end;
            if(same_page(target,base,p->b,end))continue;
        }else{
            if(copy&&oldsum!=v.h[old].hash){STATUS=913;return 0;}
            if(FNV(p->b+32,4064,word0)!=firstsum){STATUS=914;return 0;}
            // Require two consecutive matching passes. Both must match
            // the expected active bytes. A miss breaks the pair. Re-read
            // only, never erase a second time for a checksum mismatch.
            U good=0;
            for(U attempt=0;;attempt++){
                select_read(target);
                (void)ONE(BUS+4095); // Prime the byte immediately before the first body page.
                if(FNV(BUS+4096,boundary-4096,firstsum)==hash){
                    U seen=FNV(BUS+boundary,n+32-boundary,hash);
                    if(good && seen==p->h.hash)break;
                    p->h.hash=seen;
                    good=1;
                }else good=0;
                if(attempt==4){STATUS=good?925:922;return 0;}
            }
            hash=p->h.hash;
            if(whole(target^1)!=peer){STATUS=923;return 0;}
        }
        if(!store_sector(target*16+sec,p->b))return 0;
    }
    // Recover from a single failed final read only if two further reads
    // independently validate the entire intended generation and checksum.
    for(U i=0;i<3;i++){
        if(!inspect(target,n,r->ver,&h)||h.hash!=hash||h.gen!=p->h.gen){
            if(i){STATUS=915;return 0;}
        }else if(!i)break;
    }
    if(whole(target^1)!=peer){STATUS=924;return 0;}
    BACKUP=0;STATUS=4;return 1;
}
static NOC int save_large(const Request *r){
    Work w;Saved s;int ok=0;
    prepare(&w.code);
    if(start_io(&s)){
        ok=write_archive(r,&w);
        select_bank(0);
        end_io(&s);
    }
    ACTIVE=0;return ok;
}
int flash_save_patch(U n,U ver,const Patch *patches,U count,int reset){
    U stack;
    __asm__ volatile("mov %0, sp":"=r"(stack));
    if(stack<0x03007100u||stack>0x03007d00u){STATUS=901;return 0;}
    STATUS=903;
    if(n!=LENGTH||ver!=131)return 0;
    for(U i=0;i<count;i++)
        if(patches[i].off>n||patches[i].bytes>n-patches[i].off)return 0;
    Request r={patches,count,n,ver,reset};return save_large(&r);
}
