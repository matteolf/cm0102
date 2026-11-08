#include "rt.h"
#include "../../src/recomp_rt/win/club_teams.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
enum {CLUB=0x100000,RELATED=0x101000,STAFF=0x200000,PLAYERS=0x300000,
      ROSTER=0x400000,MANAGER=0x500000,ASSIGN=0x600000,EDITOR=0x700000,
      SCHEDULE=0x710000,LIST=0x720000,STACK=0x800000};
static uint32_t heap=0x900000,nmembers, listed, sort_count, committed, flushed;
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=(n+15)&~15u;assert(heap<0xf00000);memset(g_mem+p,0,n);return p;}
void rt_free(uint32_t p){assert(p>=0x900000 && p<heap);}
void rt_fatal(const char *s,...){(void)s;abort();}
uint32_t rt_club_roster_data(uint32_t c,uint32_t grow){(void)grow;return c==CLUB?ROSTER:ROSTER+20000;}
uint32_t rt_club_roster_capacity(uint32_t c){return c==CLUB?nmembers:0;}
uint32_t rt_callback(uint32_t p,int n,const uint32_t *a){(void)p;(void)n;(void)a;abort();}
void o_008b3410(void){abort();} void o_008b9740(void){abort();}
void f_008b5000(void);void f_008b0b40(void);void f_008b0dc0(void);void f_008b2250(void);
void f_0068d080(void){listed=0;rt_ret_stdcall(0,0);}
void f_0068d0d0(void){assert(cpu.ecx==LIST && rt_arg(1)==5);listed++;rt_ret_stdcall(1,2);}
void f_0062c400(void){rt_ret_stdcall(2,1);}
void f_00945333(void){sort_count=rt_arg(1);assert(rt_arg(2)==5);rt_ret_cdecl(0);}
void f_008b3930(void){rt_ret_stdcall(SCHEDULE+0x100,2);}
void f_008b23b0(void){rt_ret_stdcall(1,2);}
void f_008b1750(void){flushed++;rt_ret_stdcall(1,2);}
void f_008b39f0(void){committed++;rt_ret_stdcall(SCHEDULE,1);}
void f_008b4f60(void){rt_ret_stdcall(1,0);}
void f_0062c660(void){rt_ret_stdcall(1,2);}
void f_008b42d0(void){rt_ret_stdcall(1,1);}
void rt_bad_jump(uint32_t a,uint32_t b){(void)a;(void)b;abort();}
uint32_t rt_starter_option(uint32_t f){(void)f;return 0;}
void f_005e8290(void){abort();}void f_0090d130(void){abort();}void f_00944c9f(void){abort();}void f_00944cff(void){abort();}
static uint32_t invoke(void(*fn)(void),uint32_t self,unsigned n,const uint32_t *a)
{
 cpu=(Cpu){0,self,0,11,STACK,12,13,14,0};wr32(g_mem,STACK,0xdeadbeef);
 for(unsigned i=0;i<n;i++)wr32(g_mem,STACK+4+i*4,a[i]);
 fn();assert(cpu.ebx==11&&cpu.ebp==12&&cpu.esi==13&&cpu.edi==14);
 assert(cpu.esp==STACK+4+n*4);return cpu.eax;
}
static uint32_t staff(uint32_t i){return STAFF+i*0x6e;}
static void test(uint32_t n)
{
 rt_training_players_reset();nmembers=n;listed=sort_count=committed=flushed=0;
 memset(g_mem+EDITOR,0,0x900);memset(g_mem+ASSIGN,0,30000);
 wr32(g_mem,0xae2364,n+10);wr32(g_mem,MANAGER+0x651d,ASSIGN);
 wr32(g_mem,0xde1f44,MANAGER);wr32(g_mem,EDITOR+0x806,CLUB);wr32(g_mem,CLUB+0xcf,staff(n+1));
 for(uint32_t i=0;i<n;i++){
  wr32(g_mem,ROSTER+i*4,staff(i));wr32(g_mem,staff(i),i);
  wr32(g_mem,staff(i)+0x61,PLAYERS+i*80);wr32(g_mem,PLAYERS+i*80,i);
  wr32(g_mem,staff(i)+0x39,CLUB);wr8(g_mem,ASSIGN+i*6,i%10);
  if(i<50){wr32(g_mem,EDITOR+i*5,staff(i));wr8(g_mem,EDITOR+i*5+4,i%10);}
 }
 /* A sentinel marks the schedule that used to neighbour the 50-player table. */
 memset(g_mem+EDITOR+0xfa,0x6b,1550);
 rt_training_players_import(EDITOR,MANAGER,CLUB,RELATED);
 assert(rt_training_players_count(EDITOR)==(n>50?n:50));
 uint32_t args[]={LIST,EDITOR,0x12345678};
 wr32(g_mem,SCHEDULE,3);wr8(g_mem,SCHEDULE+0x15,1);
 assert(invoke(f_008b5000,SCHEDULE,3,args)==n/10+(n%10>3));
 assert(listed==n/10+(n%10>3) && sort_count==(n>50?n:50));
 wr8(g_mem,SCHEDULE+0x15,0xff);args[2]=0;
 assert(invoke(f_008b5000,SCHEDULE,3,args)==n && listed==n);
 for(uint32_t i=0;i<n;i++){
  uint32_t change[]={staff(i),6};invoke(f_008b0dc0,EDITOR,2,change);
 }
 assert(rd32(g_mem,EDITOR+0x802)==1);
 for(unsigned i=0;i<1550;i++)assert(rd8(g_mem,EDITOR+0xfa+i)==0x6b);
 invoke(f_008b0b40,EDITOR,0,NULL);
 assert(committed==n);
 for(uint32_t i=0;i<n;i++)assert(rd8(g_mem,ASSIGN+i*6)==6);
 /* Reopen: canonical assignments must reconstruct the full editor. */
 rt_training_players_import(EDITOR,MANAGER,CLUB,0);
 wr32(g_mem,SCHEDULE,6);wr8(g_mem,SCHEDULE+0x15,1);
 assert(invoke(f_008b5000,SCHEDULE,3,args)==n);
 rt_training_players_reset();
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 for(unsigned i=0;i<7;i++){const unsigned counts[]={50,51,127,128,255,256,1000};test(counts[i]);}
 /* An Under editor must filter even when the club has fewer than fifty
  * players; committing it cannot change the first-team assignments. */
 test(12);wr32(g_mem,CLUB,7);
 for(unsigned i=0;i<12;i++){wr16(g_mem,staff(i)+0x18,16);assert(club_team_move(7,i,i%2?CLUB_U18:CLUB_FIRST,16));}
 assert(club_team_context_push(7,UINT32_MAX,CLUB_U18));
 rt_training_players_import(EDITOR,MANAGER,CLUB,0);assert(rt_training_players_count(EDITOR)==6);
 uint32_t data=rt_training_players_data(EDITOR);
 for(unsigned i=0;i<6;i++){assert(rd32(g_mem,data+i*5)==staff(i*2+1));uint32_t change[]={staff(i*2+1),9};invoke(f_008b0dc0,EDITOR,2,change);}
 invoke(f_008b0b40,EDITOR,0,NULL);
 for(unsigned i=0;i<12;i++)assert(rd8(g_mem,ASSIGN+i*6)==(i%2?9:6));
 club_team_context_pop();assert(club_team_context_push(7,UINT32_MAX,CLUB_U14));
 rt_training_players_import(EDITOR,MANAGER,CLUB,0);assert(!rt_training_players_count(EDITOR));
 invoke(f_008b0b40,EDITOR,0,NULL);
 for(unsigned i=0;i<12;i++)assert(rd8(g_mem,ASSIGN+i*6)==(i%2?9:6));
 club_team_context_pop();rt_training_players_reset();club_teams_reset();
 free(g_mem);puts("training: full group counts, lists, assignment of every player, canonical commit/reopen and schedule guards passed for 50/51/127/128/255/256/1000 players");
}
