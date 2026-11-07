#include "rt.h"
#include "rt_host.h"
#include "win/shortlist_work.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
enum { CLUB=0x200000, MANAGER=0x300000, RECORDS=0x310000, SLOTS=0x400000, N=20 };
static unsigned calls, seen[100], find_target, spend_all, creating, running=1;
static uint64_t tick_delta=1000;
uint64_t host_unix_time_us(void){static uint64_t t;return t+=tick_delta;}
int season_game_on(void){return running;}
int season_change_is_creating(void){return creating;}
void rt_fatal(const char *fmt,...){(void)fmt;abort();}
static uint32_t slot_of(unsigned id){return SLOTS+id*40*37;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
    assert(fn==0x83a730 && n==1); unsigned id=rd32(g_mem,*a);seen[calls++]=id;
    assert(cpu.ecx==MANAGER);
    shortlist_work_search_begin();
    unsigned allocated=0;
    do{
        uint64_t w=gold_shortlist_window(*a,0,0,1000);
        unsigned begin=(uint32_t)w,end=w>>32;assert(end>=begin && end-begin<=64);
        allocated+=end-begin;if(!end)break;
    }while(spend_all);
    assert(allocated<=1024);
    wr32(g_mem,slot_of(id)+0xf,find_target?123:UINT32_MAX);
    shortlist_work_search_end(*a,slot_of(id));
    cpu.eax=0xbad;return 0;
}
static void reset(void)
{
    calls=0;find_target=spend_all=0;
    for(unsigned id=0;id<N;id++)wr32(g_mem,slot_of(id)+0xf,UINT32_MAX);
    shortlist_work_reset(MANAGER);
}
int main(void)
{
    g_mem=calloc(1,0x1000000);assert(g_mem);
    wr32(g_mem,0xae23b4,CLUB);wr32(g_mem,0xae235c,N);wr32(g_mem,MANAGER+0xdc,RECORDS);
    wr16(g_mem,0xae2c92,2001);wr16(g_mem,0xae2c90,181);
    for(unsigned id=0;id<N;id++){
        wr32(g_mem,CLUB+id*581,id);wr32(g_mem,RECORDS+id*9,slot_of(id));g_mem[RECORDS+id*9+4]=1;
        for(unsigned j=0;j<40;j++){g_mem[slot_of(id)+j*37]=11;wr32(g_mem,slot_of(id)+j*37+0xf,UINT32_MAX);}
        g_mem[slot_of(id)]=0;
    }
    reset();
    uint8_t covered[150]={0};uint64_t w;
    for(unsigned round=0;round<3;round++){
        w=gold_shortlist_window(CLUB,0,0,150);assert((uint32_t)w==0 && (w>>32)==64);
        uint32_t previous=0;
        for(unsigned i=0;i<64;i++){
            unsigned index=gold_shortlist_index(i);assert(index<150 && (!i || index>previous));
            covered[index]=1;previous=index;
        }
    }
    for(unsigned i=0;i<150;i++)assert(covered[i]); /* all strata eventually covered */
    assert(gold_shortlist_window(CLUB,0,0,UINT32_MAX)==((uint64_t)UINT32_MAX<<32));
    reset();unsigned normal=0;
    for(unsigned i=0;i<20;i++){w=gold_shortlist_window(CLUB,0,0,10000);normal+=(uint32_t)(w>>32)-(uint32_t)w;}
    assert(normal==1024); /* ordinary AI cannot consume the worker's reserve */
    cpu.eax=12345;cpu.ecx=333;Cpu saved=cpu;
    shortlist_work_turn();assert(calls==8 && !memcmp(&saved,&cpu,sizeof cpu));
    for(unsigned i=0;i<8;i++)assert(seen[i]==i);
    shortlist_work_turn();assert(calls==8); /* no repeated work within one turn */
    g_mem[0xae2c88]=1;shortlist_work_turn();assert(calls==16);
    for(unsigned i=8;i<16;i++)assert(seen[i]==i);
    g_mem[0xae2c88]=2;shortlist_work_turn();assert(calls==24 && seen[16]==16 && seen[20]==0);
    reset();spend_all=1;shortlist_work_turn();assert(calls==1); /* candidate cap stops this batch */
    reset();tick_delta=200000;shortlist_work_turn();assert(calls==1);tick_delta=1000;
    reset();find_target=1;
    for(unsigned t=0;t<4;t++){g_mem[0xae2c88]=t;shortlist_work_turn();}
    assert(calls==N); /* completed clubs leave the queue */
    wr32(g_mem,slot_of(19)+0xf,UINT32_MAX);shortlist_work_reset(MANAGER);calls=0;
    shortlist_work_turn();assert(calls==1 && seen[0]==19); /* reload rebuilds unfinished work only */
    reset();creating=1;shortlist_work_turn();assert(!calls);creating=0;
    running=0;shortlist_work_turn();assert(!calls);running=1;
    shortlist_work_reset(0);free(g_mem);
    puts("shortlist work: window bounds/rotation, per-turn cap, fairness, CPU preservation, completion and reload recovery passed");
}
