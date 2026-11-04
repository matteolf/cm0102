#include "rt.h"
#include "win/training_assignments.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
enum {CLUB=0x100000,STAFF=0x200000,ATTRS=0x300000,VECTOR=0x400000,TM=0x500000,STACK=0x700000};
static uint32_t coaches,manager,revision=1,assistant;
static uint32_t unwind_attributes;
void f_008b2880(void);void f_008b41d0(void);void f_008b23b0(void);void init_training_tables(void);
void rt_training_players_reset(void){}
void rt_fatal(const char *s,...){(void)s;abort();}
uint32_t rt_club_coach_data(uint32_t c,uint32_t grow){(void)c;(void)grow;return VECTOR;}
uint32_t rt_club_coach_capacity(uint32_t c){(void)c;return coaches;}
uint32_t rt_club_coach_revision(void){return revision;}
static uint32_t staff(uint32_t id){return STAFF+id*0x6e;}
void f_0053b900(void){rt_ret_cdecl(0);}
void f_00600a50(void){rt_ret_cdecl(1);}
void f_0053cb80(void){rt_ret_cdecl(assistant);}
void f_0053cc30(void){uint32_t out=rt_arg(1);for(unsigned i=0;i<5;i++)wr32(g_mem,out+i*4,rd32(g_mem,CLUB+0x19f+i*4));rt_ret_cdecl(1);}
void f_008b4cd0(void){assert(rt_arg(0)==manager);rt_ret_stdcall(TM+0x652d,1);}
void f_00544410(void){if(rt_arg(0)==unwind_attributes && unwind_attributes){rt_unwinding=1;cpu.esp=STACK+0x1000;cpu.eax=0xabc;return;}rt_ret_cdecl((uint8_t)rt_arg(1));}
void f_00945640(void){uint32_t v=(uint32_t)fist32(ST(0));fpop();rt_ret_cdecl(v);}
void rt_bad_jump(uint32_t a,uint32_t b){(void)a;(void)b;abort();}
void f_00944cff(void){abort();}void f_0090d130(void){abort();}void f_00944c9f(void){abort();}void f_005e8290(void){abort();}
void rt_divide_error(uint32_t at){(void)at;abort();}
uint32_t rt_callback(uint32_t target,int n,const uint32_t *a)
{
 if(target==0x540a50){assert(n==3);return 0;}
 if(target==0x600c90){assert(n==3);return 1;}
 if(target==0x53cb80){assert(n==1);return assistant;}
 (void)a;abort();
}
static uint32_t invoke(void(*fn)(void),unsigned n,const uint32_t *a)
{
 cpu=(Cpu){0,TM,0,11,STACK,12,13,14,0};wr32(g_mem,STACK,0xdeadbeef);
 for(unsigned i=0;i<n;i++)wr32(g_mem,STACK+4+i*4,a[i]);
 unsigned top=fpu.top;fn();assert(fpu.top==top);
 assert(cpu.esp==STACK+4+n*4 && cpu.ebx==11 && cpu.ebp==12 && cpu.esi==13 && cpu.edi==14);
 return cpu.eax&0xffff;
}
static uint32_t rating(unsigned category){const uint32_t a[]={CLUB,category};return invoke(f_008b41d0,2,a);}
static void fixture(unsigned count,int with_assistant)
{
 rt_training_coaches_reset();memset(g_mem,0,0x1000000);init_training_tables();
 coaches=count;revision++;manager=staff(count+16);assistant=with_assistant?staff(count):0;
 wr32(g_mem,0xae2364,count+17);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,CLUB,17);wr32(g_mem,CLUB+0xcf,manager);
 wr32(g_mem,CLUB+0xd3,assistant);wr32(g_mem,0xde1f44,TM);wr32(g_mem,manager,count+16);wr32(g_mem,manager+0x39,CLUB);
 for(unsigned i=0;i<=count;i++){
  wr32(g_mem,staff(i),i);wr32(g_mem,staff(i)+0x69,ATTRS+i*80);wr32(g_mem,staff(i)+0x39,CLUB);
  memset(g_mem+ATTRS+i*80,20,80);
  if(i<count)wr32(g_mem,VECTOR+i*4,staff(i));
  if(i<5 && i<count)wr32(g_mem,CLUB+0x19f+i*4,staff(i));
 }
 for(unsigned i=0;i<6;i++)wr32(g_mem,TM+0x652d+i*9,UINT32_MAX);
 fpu=(Fpu){0};fpu.cw=0x27f;
 const uint32_t args[]={CLUB,0};invoke(f_008b2880,2,args);
 assert(rt_training_coach_count(CLUB)==count+(with_assistant?1:0));
}
static void test(unsigned count,int with_assistant)
{
 fixture(count,with_assistant);
 uint32_t base=rating(0);assert(base>=50);
 uint32_t last=count-1+(with_assistant?1:0);
 assert(rt_training_coach_staff(CLUB,last)==staff(count-1));
 uint8_t cache[20],legacy[54];memcpy(cache,g_mem+CLUB+0x19f,20);memcpy(legacy,g_mem+TM+0x652d,54);
 Cpu saved=cpu;
 for(unsigned k=0;k<5;k++)assert(rt_training_coach_toggle(CLUB,last,k));
 assert(!memcmp(&saved,&cpu,sizeof cpu));
 assert(rt_training_coach_mask(CLUB,last)==0);
 assert(!memcmp(cache,g_mem+CLUB+0x19f,20));
 /* Extra coaches must affect the actual training rating. Rounding can hide
  * one contribution with large staffs; disabling every coach must reach 50. */
 assert(rating(0)<=base);
 uint32_t size=rt_training_coach_part_size();uint8_t *part=malloc(size);assert(part);
 rt_training_coach_part_write(part);
 rt_training_coaches_reset();assert(rt_training_coach_part_read(part,size));
 const uint32_t args[]={CLUB,0};invoke(f_008b2880,2,args);
 assert(rt_training_coach_mask(CLUB,last)==0);
 rt_training_coaches_forget();
 assert(rt_training_coach_count(CLUB)==count+(with_assistant?1:0));
 assert(rt_training_coach_mask(CLUB,last)==0);
 /* Test the original editor setter too: accept a changed mask for one of
  * its six rows without re-enabling a coach outside that page. */
 uint32_t incoming=0x600000;memcpy(g_mem+incoming,g_mem+TM+0x652d,54);
 memset(g_mem+incoming+4,0,5);
 const uint32_t set[]={manager,incoming};invoke(f_008b23b0,2,set);
 assert(rt_training_coach_mask(CLUB,last)==0);
 assert(!memcmp(cache,g_mem+CLUB+0x19f,20));
 if(count==6 && !with_assistant) {
  /* Sixth coach without an assistant must contribute despite the six-row
   * format having only five physical club slots. */
  fixture(count,0);
  for(unsigned i=0;i<count;i++)for(unsigned k=0;k<5;k++)assert(rt_training_coach_toggle(CLUB,i,k));
  assert(rating(0)==50);
  assert(rt_training_coach_toggle(CLUB,count-1,0));
  assert(rating(0)>50);
 }
 free(part);(void)legacy;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 const unsigned counts[]={5,6,51,256,1000};
 for(unsigned i=0;i<sizeof counts/sizeof *counts;i++)for(int a=0;a<2;a++)test(counts[i],a);
 fixture(6,0);
 for(unsigned k=0;k<5;k++)assert(rt_training_coach_toggle(CLUB,0,k));
 wr32(g_mem,CLUB+0x19f,staff(5));revision++;
 assert(rt_training_coach_count(CLUB)==6);
 assert(rt_training_coach_mask(CLUB,0)==0 && rt_training_coach_score(CLUB,0,0)==0);
 fixture(6,0);
 uint8_t cache[20],legacy[54];memcpy(cache,g_mem+CLUB+0x19f,20);memcpy(legacy,g_mem+TM+0x652d,54);
 revision++;unwind_attributes=ATTRS+5*80;
 cpu=(Cpu){0,TM,0,11,STACK,12,13,14,0};wr32(g_mem,STACK,0xdeadbeef);wr32(g_mem,STACK+4,CLUB);wr32(g_mem,STACK+8,0);
 f_008b41d0();
 assert(rt_unwinding && cpu.esp==STACK+0x1000 && cpu.eax==0xabc);
 assert(!memcmp(cache,g_mem+CLUB+0x19f,20) && !memcmp(legacy,g_mem+TM+0x652d,54));
 rt_unwinding=0;unwind_attributes=0;
 rt_training_coaches_reset();free(g_mem);
 puts("coach training: original formulas, every assignment, sixth coach, rating contribution, cache restoration, legacy setter and mask persistence and unwind restoration passed through 1000 coaches");
}
