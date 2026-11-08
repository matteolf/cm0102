#include "rt.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {CLUB=0x20000,MANAGER=0x30000,SCOUTS=0x40000,LISTS=0x50000,SM=0x60000,STACK=0x80000};
static unsigned setters;
void f_007f7270(void);
void rt_divide_error(uint32_t at){(void)at;abort();}
void f_007f6cd0(void)
{unsigned i=rt_arg(0)&255;if(cpu.ecx!=SM || i>=10 || rt_arg(1)!=MANAGER){fprintf(stderr,"scout get self=%x list=%u manager=%x esp=%x\n",cpu.ecx,i,rt_arg(1),cpu.esp);abort();}rt_ret_stdcall(LISTS+i*0x300,2);}
void f_007ae950(void){rt_ret_stdcall(rd32(g_mem,cpu.ecx+0x40),0);}
void f_007ae8a0(void){setters++;wr32(g_mem,cpu.ecx+0x40,rt_arg(0));rt_ret_stdcall(1,1);}
void f_0053cd60(void)
{assert(rt_arg(0)==CLUB);for(unsigned i=0;i<7;i++)wr32(g_mem,rt_arg(1)+i*4,rd32(g_mem,CLUB+0x1b3+i*4));rt_ret_cdecl(7);}
void f_008043c0(void){abort();}
void f_00944cff(void){abort();}
void f_0090d130(void){abort();}
void f_00944c9f(void){abort();}
void f_005e8290(void){abort();}
static void sync_lists(void)
{
 cpu=(Cpu){0};cpu.ecx=SM;cpu.esp=STACK;wr32(g_mem,STACK,0xdeadbeef);wr32(g_mem,STACK+4,MANAGER);
 f_007f7270();assert(cpu.esp==STACK+8 && cpu.eax==1);
}
static void present(unsigned count)
{
 for(unsigned i=0;i<count;i++){
  unsigned n=0;for(unsigned j=0;j<10;j++)n+=rd32(g_mem,LISTS+j*0x300+0x40)==SCOUTS+i*110;
  assert(n==1);
 }
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae2364,20);wr32(g_mem,MANAGER,4);wr32(g_mem,MANAGER+0x39,CLUB);
 for(unsigned i=0;i<7;i++){
  uint32_t s=SCOUTS+i*110;wr32(g_mem,s+0x39,CLUB);g_mem[s+0x3d]=9;wr32(g_mem,CLUB+0x1b3+i*4,s);
 }
 for(unsigned i=0;i<10;i++)g_mem[LISTS+i*0x300+0xa]=i>=3?4:(uint8_t)i;
 sync_lists();present(7);assert(setters==7);sync_lists();present(7);assert(setters==7);
 uint32_t old=SCOUTS+6*110,new_s=SCOUTS+7*110;
 wr32(g_mem,old+0x39,0);wr32(g_mem,new_s+0x39,CLUB);g_mem[new_s+0x3d]=9;wr32(g_mem,CLUB+0x1b3+6*4,new_s);
 sync_lists();present(6);
 unsigned found=0;for(unsigned j=0;j<10;j++){uint32_t s=rd32(g_mem,LISTS+j*0x300+0x40);assert(s!=old);found+=s==new_s;}assert(found==1);
 wr32(g_mem,MANAGER+0x39,0);sync_lists();for(unsigned j=0;j<10;j++)assert(!rd32(g_mem,LISTS+j*0x300+0x40));
 free(g_mem);puts("scout assignments: all seven, stable resync, departing scout, replacement and manager departure passed");
}
