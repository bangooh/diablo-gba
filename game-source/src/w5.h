#pragma once
#include <stdint.h>
typedef struct { void *p; unsigned n; } WSpan;
#define WPART(v) {(void*)&(v),sizeof(v)}
#define WLIST(name,...) const WSpan w_##name[]={__VA_ARGS__,{0,0}}
extern const WSpan w_core[],w_arrows[],w_ai[],w_spells[],w_items[],w_coop[];
int w5_accept(void *own);
int w5_add_player(unsigned id,unsigned resume,void *hero);
int w5_ready(void);
void w5_progress(unsigned n);
void w5_cpu_clear(unsigned id);
enum { W5_JOIN=64 };
int w5_prepare(unsigned id,unsigned resume,void *c);
int w5_can_join(void);
