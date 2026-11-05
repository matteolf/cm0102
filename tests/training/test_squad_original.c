#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
static unsigned enabled,owned,n,columns,profiles,refreshes,cells;
static unsigned seen[1000];
void f_00456900(void);
void rt_divide_error(uint32_t at){fprintf(stderr,"division error %x\n",at);abort();}
uint32_t rt_caps_full(uint32_t staff){(void)staff;return 0;}
uint32_t rt_goals_full(uint32_t staff){(void)staff;return 0;}
int options_bool(OptionId id){assert(id==OPT_THREE_COLUMN_SQUADS);return enabled;}
uint32_t rt_alloc_zero(uint32_t bytes){assert(bytes==12);return 0x800000;}
static uint32_t arg(unsigned i){return rd32(g_mem,cpu.esp+4+i*4);}
void fixture_call(uint32_t target,uint32_t cleanup)
{
 uint32_t value=0;
 switch(target){
 case 0x5e5cd0:value=12;break;
 case 0x55fba0:
  columns=arg(4);assert(columns==(enabled?12u:8u));
  for(unsigned i=0;i<columns;i++)assert((rd8(g_mem,arg(5)+i)==(const uint8_t[]){6,5,30,16}[i%4]));
  value=5;break;
 case 0x8b1750:refreshes++;break;
 case 0x600c90:value=owned;break;
 case 0x600a50:break;
 case 0x8972c0:value=255;break;
 case 0x55f990:assert(arg(5)<columns);cells++;break;
 case 0x4849f0:case 0x62c400:break;
 case 0x53dba0:break;
 case 0x53e590:case 0x53ee50:case 0x4cf5a0:case 0x944c9f:case 0x53b900:break;
 case 0x804100:case 0x8040a0:
  assert(arg(0)==5);assert(arg(1)<columns);
  
  cells++;
  if(target==0x8040a0 && arg(9)==0x7d7){
   assert(arg(5)==1 && arg(6)==3); /* original name style and font */
   unsigned i=(arg(10)-0x300000)/128;
   assert(i<n && !seen[i]++);
   assert(arg(1)==(i%(enabled?3:2))*4+2);
   assert(arg(2)==i/(enabled?3:2));profiles++;
  }
  break;
 default:fprintf(stderr,"unexpected fixture call %x (cleanup %u)\n",target,cleanup);abort();
 }
 cpu.eax=value;cpu.esp+=4+cleanup;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 unsigned counts[]={0,1,2,3,4,50,51,52,128,256,1000};
 for(enabled=0;enabled<=1;enabled++)for(owned=0;owned<=1;owned++)for(unsigned t=0;t<sizeof counts/sizeof *counts;t++){
  n=counts[t];columns=profiles=refreshes=cells=0;memset(seen,0,sizeof seen);
  memset(&cpu,0,sizeof cpu);cpu.esp=0x900000;cpu.esi=540;
  memset(g_mem+cpu.esp,0,0x400);
  wr32(g_mem,cpu.esp+0x14,0x80000);wr32(g_mem,cpu.esp+0x24,1);
  wr32(g_mem,cpu.esp+0x3b4,100);wr32(g_mem,cpu.esp+0x3b8,540);
  memcpy(g_mem+cpu.esp+0xa4,(uint8_t[]){6,5,30,16,6,5,30,16},8);
  wr16(g_mem,cpu.esp+0xac,(uint16_t)n);wr32(g_mem,cpu.esp+0xae,n?0x200000:0);
  wr32(g_mem,cpu.esp+0xb6,0); /* original renderer must rewind it */
  for(unsigned i=0;i<n;i++){
   wr32(g_mem,0x200000+i*14,0x280000+i*4);
   wr32(g_mem,0x200006+i*14,i+1<n?0x200000+(i+1)*14:0);
   wr32(g_mem,0x280000+i*4,0x300000+i*128);
   wr32(g_mem,0x300061+i*128,0x400000+i*128);
  }
  f_00456900();
  assert(profiles==n && refreshes==n);
  assert(cells>=n*3);
  for(unsigned i=0;i<n;i++)assert(seen[i]==1);
 }
 free(g_mem);puts("original squad renderer: two/three groups, original font and all player profiles/cells/refreshes through 1000 players passed");
}
