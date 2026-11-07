#include "rt.h"
#include "rt_host.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
static uint8_t transport[0x200000];
static size_t pos,size;
static uint32_t heap=0x800000,read_searches,write_searches;
void f_007f7bb0(void);void f_007f8020(void);
static uint32_t alloc(uint32_t n){uint32_t p=heap;heap+=(n+15)&~15u;assert(heap<0x1000000);memset(g_mem+p,0,n);return p;}
void f_00944cf1(void){rt_ret_cdecl(alloc(rt_arg(0)));}
void f_00944e46(void){rt_ret_cdecl(alloc(rt_arg(0)));}
void f_009463af(void){assert(rt_arg(1)==0x2b0);rt_ret_stdcall(0,5);}
void f_009326e0(void){rt_ret_cdecl(1);}
void f_00932b00(void){rt_ret_cdecl(1);}
void f_00944c9f(void){rt_ret_cdecl(0);}
void f_00932e10(void)
{
 uint32_t p=rt_arg(0),unit=rt_arg(1),n=rt_arg(2);size_t bytes=(size_t)unit*n;
 assert(pos+bytes<=sizeof transport);memcpy(transport+pos,g_mem+p,bytes);pos+=bytes;if(pos>size)size=pos;rt_ret_cdecl(n);
}
void f_00932c30(void)
{
 uint32_t p=rt_arg(0),unit=rt_arg(1),n=rt_arg(2);size_t bytes=(size_t)unit*n;
 assert(pos+bytes<=size);memcpy(g_mem+p,transport+pos,bytes);pos+=bytes;rt_ret_cdecl(n);
}
void f_007b2360(void){assert(pos+0x2b0<=sizeof transport);memcpy(transport+pos,g_mem+cpu.ecx,0x2b0);pos+=0x2b0;size=pos;write_searches++;rt_ret_stdcall(1,1);}
void f_007b17e0(void){assert(pos+0x2b0<=size);memcpy(g_mem+cpu.ecx,transport+pos,0x2b0);pos+=0x2b0;read_searches++;rt_ret_stdcall(1,1);}
void f_00944cff(void){abort();}void f_0090d130(void){abort();}void f_005e8290(void){abort();}
void f_005a8f60(void){abort();}void f_005cc7d0(void){abort();}void f_00945934(void){abort();}
static uint32_t invoke(void(*fn)(void),uint32_t self)
{
 cpu=(Cpu){0};cpu.ecx=self;cpu.esp=0x700000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,1);
 fn();assert(cpu.esp==0x700008);return cpu.eax;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 const unsigned counts[]={160,2032};
 for(unsigned k=0;k<2;k++){
  unsigned n=counts[k];heap=0x800000;size=pos=read_searches=write_searches=0;
  uint32_t source=0x10000,target=0x20000,table=0x200004;
  memset(g_mem+source,0,0x200);memset(g_mem+target,0,0x200);
  wr32(g_mem,source,table);wr32(g_mem,source+8,n);wr32(g_mem,table-4,n);
  for(unsigned i=0;i<n;i++){memset(g_mem+table+i*0x2b0,0,0x2b0);wr32(g_mem,table+i*0x2b0,i);g_mem[table+i*0x2b0+0x120]=(uint8_t)(i*7);}
  for(unsigned i=0;i<16;i++)g_mem[source+0x4c+i]=(uint8_t)(i%10);
  assert(invoke(f_007f8020,source));assert(write_searches==n);
  pos=0;assert(invoke(f_007f7bb0,target));assert(read_searches==n && pos==size);
  uint32_t loaded=rd32(g_mem,target);assert(rd32(g_mem,target+8)==n && rd32(g_mem,loaded-4)==n);
  assert(!memcmp(g_mem+table,g_mem+loaded,n*0x2b0));assert(!memcmp(g_mem+source+0x4c,g_mem+target+0x4c,16));
 }
 free(g_mem);puts("native scout manager archive: legacy 160 and expanded 2032 records round-trip with count, allocation cookie, every search and selected lists intact");
}
