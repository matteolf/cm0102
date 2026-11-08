#define _POSIX_C_SOURCE 200809L
/* Link BOTH production files that used to export f_006db500, preserving the
 * original fallback ABI and its real optional diagnostic log. */
#include "win.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {HOME=0x20000,AWAY=0x20245,FIXTURE=0x30000,RECORD=0x40000,STACK=0x50000,NT=0x60000,SIZES=0x70000,NATION=0x80000};
uint32_t rt_club_coach_data(uint32_t club,uint32_t grow){(void)club;(void)grow;return 0;}
uint32_t rt_club_coach_capacity(uint32_t club){(void)club;return 0;}
unsigned club_staff_team(uint32_t club,uint32_t staff){(void)club;(void)staff;return 0;}
static unsigned original_calls;static uint32_t answer=7;static int unwind;static Cpu returned;
unsigned youth_context_team(uint32_t club){assert(club==HOME);return 0;}
uint32_t rt_callback(uint32_t f,int n,const uint32_t *a){(void)f;(void)n;(void)a;abort();}
void o_006db500(void)
{
 assert(rt_arg(5)==HOME&&rt_arg(6)==AWAY&&rt_arg(7)==FIXTURE);original_calls++;
 rt_ret_stdcall(answer,9);cpu.ecx=0x111;cpu.edx=0x222;cpu.df=1;returned=cpu;rt_unwinding=unwind;
}
void f_006db500(void);
static void call_and_capture(char *out,size_t room)
{
 cpu=(Cpu){0};cpu.esp=STACK;wr32(g_mem,STACK+4+5*4,HOME);wr32(g_mem,STACK+4+6*4,AWAY);wr32(g_mem,STACK+4+7*4,FIXTURE);
 FILE *f=tmpfile();assert(f);fflush(stderr);int saved=dup(STDERR_FILENO);assert(saved>=0);assert(dup2(fileno(f),STDERR_FILENO)>=0);
 f_006db500();assert(!memcmp(&cpu,&returned,sizeof cpu));assert(cpu.esp==STACK+40);
 fflush(stderr);assert(dup2(saved,STDERR_FILENO)>=0);close(saved);rewind(f);size_t n=fread(out,1,room-1,f);out[n]=0;fclose(f);
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 strcpy((char *)g_mem+HOME+4,"Home");strcpy((char *)g_mem+AWAY+4,"Away");strcpy((char *)g_mem+RECORD+4,"Cup");
 wr32(g_mem,FIXTURE+0x14,RECORD);wr32(g_mem,FIXTURE+0x1c,HOME);wr32(g_mem,0xb74318,NT);wr32(g_mem,NT+4,SIZES);
 wr32(g_mem,HOME+0x53,NATION);wr32(g_mem,AWAY+0x53,NATION+290);wr32(g_mem,NATION+290,1);
 for(unsigned i=0;i<3;i++)wr32(g_mem,HOME+0xd7+i*4,0x90000+i*110);
 char log[2048];assert(!setenv("RECOMP_CLUB_LOG","1",1));call_and_capture(log,sizeof log);
 assert(original_calls==1);assert(strstr(log,"team pick of Home"));assert(strstr(log,"gives 7 players from 3 squad slots"));assert(strstr(log,"opponent national squad sizes"));assert(strstr(log,"record 0 Cup, home Home"));
 answer=16;call_and_capture(log,sizeof log);assert(original_calls==2&&!log[0]);
 answer=7;assert(!unsetenv("RECOMP_CLUB_LOG"));call_and_capture(log,sizeof log);assert(original_calls==3&&!log[0]);
 assert(!setenv("RECOMP_CLUB_LOG","1",1));unwind=1;call_and_capture(log,sizeof log);assert(original_calls==4&&rt_unwinding&&!log[0]);
 free(g_mem);puts("PASS single match-team hook, original fallback ABI, diagnostic arguments and unwind");return 0;
}
