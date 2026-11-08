#include "rt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
static unsigned accepted, searches, creating, invoke_fill;
static int allow_search=1;
int shortlist_work_may_search(uint32_t club){(void)club;return allow_search;}
static uint32_t return_site=0x83babc;
void f_0083f3a0(void);
int gold_shortlist_person_dormant(uint32_t person);
int season_change_is_creating(void){return creating;}
void shortlist_work_reset(uint32_t owner){(void)owner;}
int shortlist_work_defer(uint32_t owner,uint32_t club){(void)owner;(void)club;return 1;}
void shortlist_work_search_begin(void){}
void shortlist_work_search_end(uint32_t club,uint32_t slot){(void)club;(void)slot;}
void o_0083f3a0(void){++searches;rt_ret_stdcall(0,3);}

uint64_t host_unix_time_us(void) { static uint64_t t; return t+=1000; }
void o_00844300(void) { ++accepted; rt_ret_stdcall(0xabcd0001,2); }
void o_00839a80(void) { rt_ret_stdcall(123,1); }
void o_0083a1b0(void) {
    if(invoke_fill){
        Cpu outer=cpu;cpu.esp-=16;
        wr32(g_mem,cpu.esp,return_site);wr32(g_mem,cpu.esp+4,0x700000);
        wr32(g_mem,cpu.esp+8,0x600000);wr32(g_mem,cpu.esp+12,0);
        f_0083f3a0();assert(cpu.esp==outer.esp);cpu=outer;
    }
    rt_ret_cdecl(456);
}
void f_00844300(void), f_00839a80(void), f_0083a1b0(void);
static void candidate(uint32_t person, unsigned role) {
    cpu.esp=0x300000; wr32(g_mem,cpu.esp,0xfeedface);
    wr32(g_mem,cpu.esp+4,person); wr32(g_mem,cpu.esp+8,role);
    f_00844300(); assert(cpu.esp==0x30000c);
}
int main(void) {
    g_mem=calloc(1,0x1000000); assert(g_mem);
    uint32_t p=0x200000; wr32(g_mem,0xae23bc,p); wr32(g_mem,0xae2364,1);
    wr16(g_mem,0xae2c92,2001); wr16(g_mem,0xae2c90,181);
    g_mem[p+0x5f]=6; g_mem[p+0x6d]=0xbd; wr32(g_mem,p+0x69,0x400000);
    assert(gold_shortlist_person_dormant(p));
    for(unsigned role=0;role<16;role++) {candidate(p,role);assert(!accepted && !cpu.eax);}
    g_mem[p+0x5f]=1; assert(!gold_shortlist_person_dormant(p)); candidate(p,15); assert(accepted==1 && cpu.eax==0xabcd0001);
    g_mem[p+0x5f]=2; g_mem[p+0x6d]=0; wr32(g_mem,p+0x61,0x500000);
    wr16(g_mem,p+0x12,1980); candidate(p,0); assert(accepted==2 && cpu.eax==0xabcd0001);
    wr16(g_mem,p+0x12,1995); candidate(p,0); assert(accepted==2 && !cpu.eax);
    cpu.esp=0x300000; f_00839a80(); assert(cpu.eax==123 && cpu.esp==0x300008);
    cpu.esp=0x300000; f_0083a1b0(); assert(cpu.eax==456 && cpu.esp==0x300004);
    creating=invoke_fill=1;cpu.esp=0x300000;f_0083a1b0();
    assert(!searches && rd32(g_mem,0x70000f)==UINT32_MAX);
    creating=0;cpu.esp=0x300000;f_0083a1b0();assert(searches==1);
    creating=1;return_site=0x123456;cpu.esp=0x300000;f_0083a1b0();assert(searches==2);
    creating=0;allow_search=0;wr32(g_mem,0x70000f,42);cpu.esp=0x300000;
    f_0083a1b0();assert(searches==2 && rd32(g_mem,0x70000f)==42);
    free(g_mem); puts("shortlist: dormant exclusion in all roles, real staff, adult/child players and wrapper ABI passed");
}
