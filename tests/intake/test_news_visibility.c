#include "win.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum{STAFF=0x10000,ITEM=0x20000,LIST=0x30000,STACK=0x100000,STORE=0x40000,MANAGER=0x50000};
int intake_news_unavailable(uint32_t item);
static unsigned delivered,marked,freed;static uint32_t heap=0x60000;
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;return p;}
void f_00785d40(void);void f_00786960(void);void f_00786fe0(void);void f_00787780(void);
static void frame(void){cpu.esp=STACK;wr32(g_mem,STACK,0);}
static void args(unsigned n,const uint32_t *a){frame();for(unsigned i=0;i<n;i++)wr32(g_mem,STACK+4+i*4,a[i]);}
void o_00785d40(void){delivered++;rt_ret_stdcall(1,3);}
void o_00786960(void){uint32_t out=rt_arg(1);memcpy(g_mem+LIST,g_mem+ITEM,3*0xdf);wr32(g_mem,out,3);rt_ret_stdcall(LIST,3);}
void o_00786fe0(void){rt_ret_stdcall(3-marked,2);}
void o_00787780(void){rt_ret_stdcall(1,1);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x787140){
  assert(n==3&&a[0]==MANAGER&&a[1]==100&&a[2]==0);
  /* Model the real ID lookup and idempotent read flag, not the wrapper's offsets. */
  for(unsigned i=0;i<3;i++){uint32_t item=ITEM+i*0xdf;if(rd32(g_mem,item+0xd6)==a[1]&&!rd32(g_mem,item+0xda)){wr32(g_mem,item+0xda,1);marked++;}}
  return 1;
 }
 if(fn==0x944c94){freed++;return 0;}
 if(fn==0x786960){Cpu saved=cpu;cpu.esp=STACK+0x100;wr32(g_mem,cpu.esp,0);for(unsigned i=0;i<3;i++)wr32(g_mem,cpu.esp+4+i*4,a[i]);f_00786960();uint32_t r=cpu.eax;cpu=saved;return r;}
 abort();
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,10);wr16(g_mem,0xae2c92,2002);wr16(g_mem,0xae2c90,30);
 for(unsigned i=0;i<3;i++){uint32_t s=STAFF+i*110;wr32(g_mem,s,i);wr32(g_mem,s+0x61,0x70000+i*70);wr16(g_mem,s+0x12,i==0?2000:1980);g_mem[s+0x5f]=i==0?6:2;uint32_t item=ITEM+i*0xdf;wr32(g_mem,item,i==1?33:2000);wr32(g_mem,item+5,i);wr32(g_mem,item+0xd6,100+i);wr32(g_mem,item+0xda,0);}
 uint8_t before[330];memcpy(before,g_mem+STAFF,sizeof before);
 args(3,(uint32_t[]){ITEM,MANAGER,0});f_00785d40();assert(!delivered);
 args(3,(uint32_t[]){ITEM+2*0xdf,MANAGER,0});f_00785d40();assert(delivered==1);
 /* Recovery stage 0/1 is independent of staff identity in slot 2. */
 for(unsigned stage=0;stage<2;stage++){
  wr32(g_mem,ITEM,2001);wr32(g_mem,ITEM+5,stage);wr32(g_mem,ITEM+0x0d,2);
  assert(!intake_news_unavailable(ITEM));args(3,(uint32_t[]){ITEM,MANAGER,0});f_00785d40();assert(delivered==2+stage*2);
  wr32(g_mem,ITEM+5,1-stage);wr32(g_mem,ITEM+0x0d,0);assert(intake_news_unavailable(ITEM));
  args(3,(uint32_t[]){ITEM,MANAGER,0});f_00785d40();assert(delivered==2+stage*2);
  wr32(g_mem,ITEM+0x0d,2);args(3,(uint32_t[]){ITEM,MANAGER,0});f_00785d40();assert(delivered==3+stage*2);
 }
 wr32(g_mem,ITEM+0x0d,99);assert(intake_news_unavailable(ITEM));
 wr32(g_mem,ITEM,2000);wr32(g_mem,ITEM+5,0);
 args(3,(uint32_t[]){MANAGER,0x80000,0});cpu.ecx=STORE;f_00786960();assert(rd32(g_mem,0x80000)==2&&rd32(g_mem,LIST)==33&&rd32(g_mem,LIST+0xdf)==2000&&marked==1);
 assert(rd32(g_mem,ITEM+0xda)==1&&!rd32(g_mem,ITEM+0xdf+0xda)&&!rd32(g_mem,ITEM+2*0xdf+0xda));
 args(2,(uint32_t[]){MANAGER,0});cpu.ecx=STORE;f_00786fe0();assert(cpu.eax==2&&freed==1);
 args(2,(uint32_t[]){MANAGER,0});cpu.ecx=STORE;f_00786fe0();assert(cpu.eax==2&&freed==1);
 args(3,(uint32_t[]){MANAGER,0x80000,0});cpu.ecx=STORE;f_00786960();assert(marked==1&&rd32(g_mem,0x80000)==2);
 assert(!memcmp(before,g_mem+STAFF,sizeof before));free(g_mem);puts("intake injury news: hidden delivery blocked, old inbox compacted/read, valid/unrelated news retained, unread count and player data preserved");
}
