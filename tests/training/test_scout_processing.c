#include "rt.h"
#include "rt_host.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
enum {STAFF=0x10000,SM=0x20000,SEARCH=0x100000,VISITED=0x700000,STACK=0x800000};
static unsigned lists=10,next_random,days[127],matches[127];
uint32_t rt_scout_list_count(uint32_t manager){assert(manager==STAFF);return lists;}
void f_007f8750(void);void f_007f8c00(void);
void f_0054c5b0(void){uint32_t p=rt_arg(0);memset(g_mem+p,0,8);rt_ret_stdcall(p,2);}
void f_0054a110(void){memset(g_mem+cpu.ecx,0,8);rt_ret_stdcall(cpu.ecx,0);}
void f_0068d020(void){memset(g_mem+cpu.ecx,0,16);rt_ret_stdcall(cpu.ecx,0);}
void f_0068d040(void){rt_ret_stdcall(0,0);}
void f_007f9890(void){rt_ret_stdcall(1,1);}
void f_00945333(void){rt_ret_cdecl(0);}
void f_00945501(void){assert(rt_arg(0)==lists && rt_arg(1)==4);memset(g_mem+VISITED,0,lists*4);wr32(g_mem,VISITED+lists*4,0xdeadbeef);rt_ret_cdecl(VISITED);}
void f_009452ca(void){assert(rt_arg(0)==VISITED && rd32(g_mem,VISITED+lists*4)==0xdeadbeef);rt_ret_cdecl(0);}
void f_0090cfc0(void){assert(rt_arg(0)==lists);rt_ret_cdecl(next_random++%lists);}
void f_007f6cd0(void){unsigned i=rt_arg(0)&255;assert(cpu.ecx==SM && i<lists && rt_arg(1)==STAFF);rt_ret_stdcall(SEARCH+i*0x2b0,2);}
void f_007b3e20(void){unsigned i=(cpu.ecx-SEARCH)/0x2b0;assert(i<lists);days[i]++;rt_ret_stdcall(1,0);}
void f_007b5be0(void){unsigned i=(cpu.ecx-SEARCH)/0x2b0;assert(i<lists);matches[i]++;rt_ret_stdcall(1,3);}
void f_007ae9c0(void){rt_ret_stdcall(1,5);}
void f_004cf5a0(void){abort();}void f_004cf5f0(void){abort();}void f_005acbe0(void){abort();}
void f_00600a50(void){abort();}void f_0062c400(void){abort();}void f_0068d0d0(void){abort();}
void f_007b62a0(void){abort();}void f_007b7490(void){abort();}
static void invoke(void(*fn)(void),unsigned n)
{
 cpu=(Cpu){0};cpu.ecx=SM;cpu.esp=STACK;wr32(g_mem,STACK,RT_RETURN_ADDR);wr32(g_mem,STACK+4,0x50000);wr32(g_mem,STACK+8,0x60000);
 fn();assert(cpu.esp==STACK+4+n*4);
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae2364,16);wr32(g_mem,0xae23bc,STAFF);
 g_mem[STAFF+0x5f]=1;g_mem[0xae2c88]=2;
 for(unsigned c=0;c<2;c++){
  lists=c?127:10;next_random=0;memset(days,0,sizeof days);memset(matches,0,sizeof matches);
  invoke(f_007f8750,0);invoke(f_007f8c00,2);
  for(unsigned i=0;i<127;i++)assert(days[i]==(i<lists) && matches[i]==(i<lists));
 }
 free(g_mem);puts("native scout processing: every search visited once in daily and match passes at 10 and 127, with full visitation allocation and no overwrite");
}
