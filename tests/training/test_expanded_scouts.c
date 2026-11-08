#include "win.h"
#include "options.h"
#include "scout_assignments.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {CLUBS=0x100000,STAFF=0x200000,SM=0x300000,STACK=0x400000,ORIGINAL=0x500004,MEMORY=0x2000000};
static uint32_t heap=0x800000,opened,closed,legacy_sync;
static int expanded=1;
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=(n+15)&~15u;assert(heap<MEMORY);memset(g_mem+p,0,n);return p;}
void rt_free(uint32_t p){assert(p>=0x500000 && p<MEMORY);}
void rt_fatal(const char *fmt,...){(void)fmt;abort();}
int options_bool(OptionId id){assert(id==OPT_EXPANDED_SCOUTS);return expanded;}
static uint32_t person(unsigned i){return STAFF+i*110;}
static uint32_t manager(unsigned i){return person(184+i);}
void f_007f7270(void);void f_007f6cd0(void);void f_008131c0(void);void f_007f7bb0(void);
void o_007f7270(void){legacy_sync++;rt_ret_stdcall(1,1);}
void o_007f7bb0(void){rt_ret_stdcall(1,1);}
void o_008131c0(void){closed++;rt_ret_cdecl(0);}
void o_007f6cd0(void)
{
 unsigned i=rt_arg(0)&255;uint32_t m=rt_arg(1);if(!m)m=manager(0);
 assert(i<10);rt_ret_stdcall(rd32(g_mem,SM)+((rd32(g_mem,m)-184)*10+i)*0x2b0,2);
}
static uint32_t query(unsigned m,unsigned i)
{
 Cpu save=cpu;cpu.esp=STACK;wr32(g_mem,STACK,RT_RETURN_ADDR);cpu.ecx=SM;
 wr32(g_mem,STACK+4,i);wr32(g_mem,STACK+8,manager(m));f_007f6cd0();uint32_t r=cpu.eax;cpu=save;return r;
}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 uint32_t p=cpu.ecx;
 switch(fn){
 case 0x540a50:return 0;
 case 0x600c90:return a[0]==CLUBS;
 case 0x7ae390:assert(n==0);memset(g_mem+p,0,0x2b0);wr32(g_mem,p+0x180,UINT32_MAX);return p;
 case 0x7ae570:assert(n==1);wr32(g_mem,p,rd32(g_mem,a[0]));return 1;
 case 0x7ae640:assert(n==1 && a[0]<127);g_mem[p+4]=(uint8_t)a[0];return 1;
 case 0x7ae6e0:assert(n==1);g_mem[p+0xa]=(uint8_t)a[0];return 1;
 case 0x7ae950:{uint32_t id=rd32(g_mem,p+0x180);return id<200?person(id):0;}
 case 0x7ae8a0:assert(n==1);wr32(g_mem,p+0x180,a[0]?rd32(g_mem,a[0]):UINT32_MAX);return 1;
 case 0x8043c0:return 1;
 case 0x808540:assert(n==1 && a[0]==9);opened=query(0,9);return 1;
 default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
}
static void sync_manager(unsigned m)
{
 cpu=(Cpu){0};cpu.esp=STACK;cpu.ecx=SM;wr32(g_mem,STACK,RT_RETURN_ADDR);wr32(g_mem,STACK+4,manager(m));
 f_007f7270();assert(cpu.esp==STACK+8 && cpu.eax==1);
}
static void verify(unsigned m,unsigned count)
{
 unsigned hits[124]={0};
 for(unsigned i=3;i<rt_scout_list_count(manager(m));i++){
  uint32_t p=query(m,i),id=rd32(g_mem,p+0x180);
  if(id<count)hits[id]++;
 }
 for(unsigned i=0;i<count;i++)assert(hits[i]==1);
}
int main(void)
{
 g_mem=calloc(1,MEMORY);assert(g_mem);
 wr32(g_mem,0xae23b4,CLUBS);wr32(g_mem,0xae235c,4);wr32(g_mem,0xae2350,1);
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,200);wr32(g_mem,0xb74448,SM);wr32(g_mem,0xb74c26,manager(0));
 wr32(g_mem,SM,ORIGINAL);wr32(g_mem,SM+8,160);wr32(g_mem,ORIGINAL-4,160);
 for(unsigned i=0;i<4;i++)wr32(g_mem,CLUBS+i*0x245,i);
 for(unsigned i=0;i<200;i++)wr32(g_mem,person(i),i);
 wr32(g_mem,manager(0)+0x39,CLUBS);wr32(g_mem,manager(1)+0x39,CLUBS+0x245);
 for(unsigned i=0;i<160;i++){uint32_t p=ORIGINAL+i*0x2b0;wr32(g_mem,p+0x180,UINT32_MAX);g_mem[p+0xa]=i%10>=3?4:0;}
 for(unsigned i=0;i<7;i++){wr32(g_mem,person(i)+0x39,CLUBS);g_mem[person(i)+0x3d]=9;wr32(g_mem,CLUBS+0x1b3+i*4,person(i));}
 sync_manager(0);assert(legacy_sync==1 && rd32(g_mem,SM+8)==160);
 for(unsigned i=7;i<124;i++){wr32(g_mem,person(i)+0x39,CLUBS);g_mem[person(i)+0x3d]=9;}
 rt_club_scout_reset();sync_manager(0);assert(rd32(g_mem,SM+8)==2032);assert(rt_scout_list_count(manager(0))==127);verify(0,124);
 uint32_t seventh=query(0,9),eighth=query(0,10);assert(seventh!=eighth && g_mem[eighth+4]==10);
 Cpu saved=cpu;assert(scout_assignment_open(CLUBS,7));assert(!memcmp(&saved,&cpu,sizeof cpu));assert(opened==eighth && query(0,9)==eighth);
 g_mem[eighth+0x120]=77;
 cpu.esp=STACK;wr32(g_mem,STACK,RT_RETURN_ADDR);f_008131c0();assert(closed==1 && query(0,9)==seventh && g_mem[eighth+4]==10);
 assert(g_mem[eighth+0x120]==77); /* changed criteria retained independently */
 uint32_t standard=rd32(g_mem,SM),bytes=2032*0x2b0;
 uint32_t loaded=rt_alloc_zero(bytes+4)+4;wr32(g_mem,loaded-4,2032);memcpy(g_mem+loaded,g_mem+standard,bytes);wr32(g_mem,SM,loaded);
 g_mem[query(0,10)+4]=9;cpu.ecx=SM;cpu.esp=STACK;wr32(g_mem,STACK,RT_RETURN_ADDR);wr32(g_mem,STACK+4,1);f_007f7bb0();
 assert(g_mem[query(0,10)+4]==10 && g_mem[query(0,10)+0x120]==77);verify(0,124);
 /* Departures remove stale assignments; another manager owns separate searches. */
 for(unsigned i=64;i<124;i++)wr32(g_mem,person(i)+0x39,CLUBS+0x245);
 memset(g_mem+CLUBS+0x1b3,0,28);rt_club_scout_reset();sync_manager(0);sync_manager(1);
 verify(0,64);assert(rd32(g_mem,query(1,3)+0x180)>=64);
 assert(query(0,10)!=query(1,10));
 assert(!scout_assignment_open(CLUBS+0x245,0));
 rt_club_scout_reset();free(g_mem);puts("expanded scouts: 124 assignments, legacy tables, independent criteria, editor banking, relocated reload, departures and manager isolation passed");
}
