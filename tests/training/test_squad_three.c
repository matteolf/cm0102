#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static unsigned n,current,shown,refreshes,presses,areas;
#ifdef SQUAD_THREE_ORIGINAL_LIST
void f_0068d2e0(void);
void f_0068d1b0(void);
#endif
static unsigned seen[1200];
uint32_t win_press_count(void){return presses;}
int options_bool(OptionId id){assert(id==OPT_THREE_COLUMN_SQUADS);return 1;}
uint32_t rt_alloc_zero(uint32_t bytes){assert(bytes==144);return 0x900000;}
void rt_fatal(const char *s,...){(void)s;abort();}
static uint32_t person(unsigned i){return 0x100000+i*110;}
uint32_t rt_callback(uint32_t target,int nargs,const uint32_t *a)
{
 if(target==0x7ff010){assert(nargs==1);return a[0]?0:0x80000;}
 if(target==0x68d2e0 || target==0x68d1b0){
  assert(!nargs);
  uint32_t result;
#ifdef SQUAD_THREE_ORIGINAL_LIST
  Cpu saved=cpu;cpu.esp=0x880000;
  if(target==0x68d2e0)f_0068d2e0();else f_0068d1b0();
  assert(cpu.esp==0x880004);result=cpu.eax;cpu=saved;
#else
  /* Packed LLIST layout, as read by the original 0x68d2e0 / 0x68d1b0.
   * Peek does NOT rewind or advance; take advances the cursor at +0xa. */
  uint32_t node=rd32(g_mem,cpu.ecx+0xa);
  result=node?rd32(g_mem,node):0;
  if(node && target==0x68d1b0)wr32(g_mem,cpu.ecx+0xa,rd32(g_mem,node+6));
#endif
  if(result && target==0x68d1b0)current=(rd32(g_mem,result)-person(0))/110;
  return result;
 }
 if(target==0x8b1750){assert(nargs==2 && a[0]==person(current));refreshes++;return 0;}
 if(target==0x600c90){return 1;}
 if(target==0x8972c0){return 255;}
 if(target==0x53dba0){assert(nargs==4);snprintf(win_str(a[1]),a[2],"Player %u",(a[0]-person(0))/110);return 1;}
 if(target==0x55fba0){assert(nargs==11);if(a[4]==2)assert(a[0]==110+(areas%4)*226);return areas++;}
 if(target==0x8040a0){
  assert(nargs==11);
  if(a[9]==0x7d7){unsigned id=(a[10]-person(0))/110;assert(id<n && !seen[id]++);shown++;}
  return 0;
 }
 if(target==0x804100){assert(nargs==9);return 0;}
 fprintf(stderr,"unexpected callback %x\n",target);abort();
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xb74c4c,0x10000);
 const unsigned counts[]={0,1,50,51,52,128,256,1000};
 for(unsigned t=0;t<sizeof counts/sizeof *counts;t++){
  n=counts[t];shown=refreshes=areas=0;memset(seen,0,sizeof seen);
  wr16(g_mem,0x40000,(uint16_t)n);
  wr32(g_mem,0x40002,n?0x400000:0);
  for(unsigned i=0;i<n;i++){
   wr32(g_mem,person(i)+0x61,0x300000+i*80);
   wr32(g_mem,0x500000+i*4,person(i));
   wr32(g_mem,0x400000+i*14,0x500000+i*4);
   wr32(g_mem,0x400000+i*14+6,i+1<n?0x400000+(i+1)*14:0);
  }
  wr32(g_mem,0x50000,0x7d73);wr32(g_mem,0x50040,0);presses++;squad_three_input(0x50000);
  unsigned pages=n?(n+50)/51:1;
  for(unsigned p=0;p<pages;p++){
   /* Simulate an uninitialised or exhausted cursor from the roster query. */
   wr32(g_mem,0x4000a,p%2 && n?0x400000+(n-1)*14:0);
   Cpu before=cpu;rt_squad_three_build(0x40000,100,540);assert(!memcmp(&before,&cpu,sizeof cpu));
   if(p+1<pages){wr32(g_mem,0x50040,p+1);presses++;assert(squad_three_input(0x50000)==1);assert(squad_three_input(0x50000)==2);}
  }
  assert(shown==n && refreshes==n*pages);
  for(unsigned i=0;i<n;i++)assert(seen[i]==1);
 }
 free(g_mem);puts("three-column squads: packed-list rewind, original-list order, all profiles once across pages, every player's refresh and held-click protection passed through 1000 players");
}
