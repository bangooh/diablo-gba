// DGA6 logical payload, two 64 KiB generations. Keep the previously accepted
// bank intact. The sector containing the header is committed as one full page.
#include "de.h"
#define MAGIC 0x36414744u
#define LENGTH 65448
#define INIT 2166136261u
// DRED07. Keep the logical v131 game layout. Only the on-media checksum
// convention changes. Never reinterpret a failed v131 checksum as v132.
enum { LEGACY=131, SPARSE=132, META=2088, SLOTS=20, FLOOR=3168,
       MASK_AT=32+0x374, BODY=32+META, END=32+LENGTH, ALL=(1u<<SLOTS)-1 };
_Static_assert(BODY+SLOTS*FLOOR==END,"archive layout");
typedef void (*ReadFn)(void*,U,U);
typedef struct {Header h[2];U floors[2];int mask,bank;} View;
static void prepare(Kernel *k){
    for(U i=0;i<KSIZE/4;i++)k->u[i]=kimage[i];
    ACTIVE=k;
}
static void close_io(void){select_bank(0);ACTIVE=0;}
// A discarded sample after B0 is never substituted for the requested bytes.
static NOC void select_read(U b){ select_bank(b); (void)ONE(BUS); }
static void read_range(void*out,U off,U size){ COPY(BUS+32+off,(B*)out,size); }
// A fragment is the exact intersection of one record with [lo,hi).
// All addresses are bank offsets. src and dst, when used, begin at lo.
// A floor may straddle sectors or share one with an ungenerated floor.
enum { HASH_ONLY, COPY_HASH, CHECK_BYTES };
static NOC U fragments(U mask,U lo,U hi,const V *src,B *dst,U mode,U sum){
    U begin=32,end=BODY;
    for(U bits=(mask<<1)|1;bits&&begin<hi;bits>>=1,begin=end,end+=FLOOR){
        if(!(bits&1)||end<=lo)continue;
        U a=lo>begin?lo:begin, z=hi<end?hi:end;
        if(z<=a)continue;
        const V *p=src+(a-lo);
        if(mode==CHECK_BYTES){
            if(COMPARE((V*)p,dst+(a-lo),z-a))return 1;
            continue;
        }
        if(mode==COPY_HASH){
            B *q=dst+(a-lo);
            COPY((V*)p,q,z-a);
            p=q;
        }
        sum=FNV(p,z-a,sum);
    }
    return sum;
}
static NOC int inspect(U bank,U n,U version,Header *h,U *mask){
    select_read(bank);
    COPY(BUS,(B*)h,sizeof *h);
    *mask=0;
    if(h->magic!=MAGIC||version!=LEGACY||n!=LENGTH||h->len!=n||
       (h->version!=LEGACY&&h->version!=SPARSE))return 0;
    // Hash the same mask sample that defines coverage. Reject invalid high bits.
    U bits;
    COPY(BUS+MASK_AT,(B*)&bits,4);
    if(bits&~ALL)return 0;
    U sum=FNV((B*)h+4,12,INIT);
    sum=FNV(BUS+32,MASK_AT-32,sum);
    sum=FNV((B*)&bits,4,sum);
    sum=FNV(BUS+MASK_AT+4,BODY-(MASK_AT+4),sum);
    if(h->version==LEGACY)sum=FNV(BUS+BODY,END-BODY,sum);
    else sum=fragments(bits,BODY,END,BUS+BODY,0,HASH_ONLY,sum);
    if(sum!=h->hash)return 0;
    *mask=bits;
    return 1;
}
static NOC void scan(View *v,U n,U ver){
    int a=inspect(0,n,ver,&v->h[0],&v->floors[0]);
    int b=inspect(1,n,ver,&v->h[1],&v->floors[1]);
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
// Game writes a complete SaveMeta and zero, one, or two complete floor records.
// Never synthesize missing visits from stale bytes on the destination bank.
static NOC int plan(const Request *r,U prior,U *mask,U *pages){
    const Patch *p=r->patches;
    if(!p||!r->count||r->count>3||p->off||p->bytes!=META||!p->ptr||
       ((__UINTPTR_TYPE__)p->ptr&3))return 0;
    U bits=((const U*)p->ptr)[0x374/4],patched=0,live=1;
    if((bits&~ALL)||(prior&~bits))return 0;
    for(U j=1;j<r->count;j++){
        if(!p[j].ptr||p[j].bytes!=FLOOR)return 0;
        U f=0;
        while(f<SLOTS && META+FLOOR*f!=p[j].off)f++;
        if(f==SLOTS||!(bits&(1u<<f)))return 0;
        patched|=1u<<f;
    }
    if(bits&~(prior|patched))return 0;
    for(U f=0;f<SLOTS;f++)if(bits&(1u<<f)){
        U a=BODY+f*FLOOR;
        live|=(1u<<(a>>12))|(1u<<((a+FLOOR-1)>>12));
    }
    *mask=bits;*pages=live;
    return 1;
}
// Protect the previously accepted generation at both commit barriers.
// With no accepted archive, the peer has no payload to validate. Retain
// the stable header comparison, without looking at unowned flash contents.
static NOC int peer_ok(const View *v,U b){
    if(v->bank<0){
        select_read(b);
        return !COMPARE(BUS,(const B*)&v->h[b],sizeof(Header));
    }
    Header h;U floors;
    return inspect(b,LENGTH,LEGACY,&h,&floors)&&floors==v->floors[b]&&
           !COMPARE((V*)&h,(const B*)&v->h[b],sizeof h);
}
static NOC int same_page(U b,U base,B *p,U mask){
    for(U i=0;i<2;i++){
        select_read(b);
        if(fragments(mask,base,base+4096,BUS+base,p,CHECK_BYTES,0))return 0;
    }
    return 1;
}
// Check all live body fragments, including partial first/last pages. With
// no generated floors there is no body to read. Sector zero is checked
// against RAM immediately before issue, and physically verified on write.
static NOC int ready(U target,U mask,U firstsum,U expected){
    if(!mask)return firstsum==expected;
    U good=0;
    for(U attempt=0;attempt<5;attempt++){
        select_read(target);
        U got=fragments(mask,4096,END,BUS+4096,0,HASH_ONLY,firstsum);
        if(got!=expected)good=0;
        else if(++good==2)return 1;
    }
    return 0;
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
            if(!COMPARE((V*)&v.h,(B*)&q.h,sizeof v.h)&&
               !COMPARE((V*)v.floors,(B*)q.floors,sizeof v.floors))break;
            why=911;
        }
        if(pass==4){STATUS=why;return 0;}
        COPY((V*)&q,(B*)&v,sizeof v);
    }
    int old=v.bank,copy=old>=0&&!r->reset;
    if(old<0&&(!r->reset||BACKUP)){STATUS=912;return 0;}
    U target=(old==0);
    U prior=copy?v.floors[old]:0,mask,live;
    if(!plan(r,prior,&mask,&live)){STATUS=926;return 0;}
    // v131 is revalidated over its original full scope during migration.
    U srcmask=copy&&v.h[old].version==LEGACY?ALL:prior;
    U oldsum=copy?FNV((B*)&v.h[old]+4,12,INIT):INIT;
    U hash=INIT,firstsum=INIT;
    Page *p=&w->page;
    for(U step=0;step<=16;step++){
        U sec=step&15,base=sec*4096;
        int active=!!(live&(1u<<sec));
        if(!active&&srcmask!=ALL)continue;
        for(U i=0;i<1024;i++)p->words[i]=0;
        if(copy){
            select_read(old);
            U got=fragments(srcmask,base,base+4096,BUS+base,p->b,COPY_HASH,oldsum);
            if(step<16)oldsum=got;
        }
        if(!active)continue;
        if(!sec){
            p->h.magic=MAGIC;p->h.version=SPARSE;p->h.len=n;
            p->h.gen=old<0?1:v.h[old].gen+1;
            p->words[5]=p->words[6]=p->words[7]=~0u;
        }
        if(sec==15)for(U i=END-base;i<4096;i++)p->b[i]=255;
        for(U j=0;j<r->count;j++){
            const Patch *a=r->patches+j;
            U lo=a->off+32,hi=lo+a->bytes;
            U pos=lo>base?lo:base;
            if(hi>base+4096)hi=base+4096;
            for(;pos<hi;pos++)p->b[pos-base]=a->ptr[pos-lo];
        }
        if(sec){
            hash=fragments(mask,base,base+4096,p->b,0,HASH_ONLY,hash);
            if(same_page(target,base,p->b,mask))continue;
        }else{
            U seed=FNV(p->b+4,12,INIT);
            U head=fragments(mask,0,4096,p->b,0,HASH_ONLY,seed);
            if(p->words[MASK_AT/4]!=mask){STATUS=914;return 0;}
            if(!step){firstsum=hash=head;continue;}
            if(copy&&oldsum!=v.h[old].hash){STATUS=913;return 0;}
            if(head!=firstsum){STATUS=914;return 0;}
            if(!ready(target,mask,firstsum,hash)){STATUS=922;return 0;}
            p->h.hash=hash;
            if(!peer_ok(&v,target^1)){STATUS=923;return 0;}
        }
        if(!store_sector(target*16+sec,p->b))return 0;
    }
    for(U i=0;i<3;i++){
        U got;
        if(!inspect(target,n,r->ver,&h,&got)||got!=mask||h.version!=SPARSE||
           h.hash!=hash||h.gen!=p->h.gen){
            if(i){STATUS=915;return 0;}
        }else if(!i)break;
    }
    if(!peer_ok(&v,target^1)){STATUS=924;return 0;}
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
    // Reserve 5 KiB above the linker's 24 KiB FAST region for the save path.
    if(stack<0x03007400u||stack>0x03007d00u){STATUS=901;return 0;}
    STATUS=903;
    if(n!=LENGTH||ver!=LEGACY||!patches||!count||count>3)return 0;
    for(U i=0;i<count;i++)
        if(patches[i].off>n||patches[i].bytes>n-patches[i].off)return 0;
    Request r={patches,count,n,ver,reset};return save_large(&r);
}
