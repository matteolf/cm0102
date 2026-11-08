#include "rt.h"
#include "rt_host.h"
#include "win/options.h"
#include "win/starting_players.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static int protect=1, fake, shuffled,real_intake,generated,initialized;
uint64_t host_unix_time_us(void){static uint64_t t;return t+=1000;}
void o_00535a80(void){
 assert(rt_arg(0)==0xae2c90);
 initialized++;
 uint32_t p=rd32(g_mem,0xae23c4);
 g_mem[p+0x10]=20;g_mem[p+0x24]=14;
 rt_ret_cdecl(9);
}
void f_00535a80(void);
int historical_intake_regenerating(void){return real_intake;}
void o_007a65d0(void){rt_ret_stdcall(0,0);}
void o_007abac0(void){generated++;rt_ret_stdcall(11,1);}
void f_007abac0(void);
int options_bool(OptionId id){assert(id==OPT_PRESERVE_STARTING_PLAYERS);return protect;}
void rt_fatal(const char *fmt,...){(void)fmt;abort();}
void o_00532e00(void){fake++;rt_ret_cdecl(7);}
void o_00533710(void){shuffled++;rt_ret_cdecl(8);}
void f_00532e00(void);void f_00533710(void);
static void invoke(void (*fn)(void))
{cpu.esp=0x80000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,0xae2c90);fn();assert(cpu.esp==0x80004);}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 const uint32_t p=0x10000,s=0x20000;
 wr32(g_mem,0xae23c4,p);wr32(g_mem,0xae236c,3);
 wr32(g_mem,0xae23bc,s);wr32(g_mem,0xae2364,3);
 wr32(g_mem,0xae1a80+0x33,10);wr32(g_mem,0xae1a80+0x37,2);
 wr32(g_mem,0xae1a80+0x43+0x33,6);wr32(g_mem,0xae1a80+0x43+0x37,2);
 for(int i=0;i<3;i++){
  wr32(g_mem,p+i*70,i);memset(g_mem+p+i*70+4,12+i,66);
  wr32(g_mem,s+i*110,i);wr32(g_mem,s+i*110+0x61,p+i*70);
  memset(g_mem+s+i*110+0x56,17+i,8);wr16(g_mem,s+i*110+0x22,11+i);
 }
 /* A file zero is unresolved input: original initialization must survive
  * relocation, compaction and legacy restore calls without a raw-row rollback. */
 g_mem[p+0x10]=0;g_mem[p+0x24]=0;
 starting_players_capture();invoke(f_00535a80);assert(initialized==1 && cpu.eax==9);
 memcpy(g_mem+0x30000,g_mem+p,210);wr32(g_mem,0xae23c4,0x30000);
 g_mem[0x30000+70+0x10]=19;g_mem[0x30000+70+0x24]=13;
 wr16(g_mem,s+0x12,1987);wr16(g_mem,s+0x18,14);
 starting_players_restore();
 assert(g_mem[0x30000+0x10]==20 && g_mem[0x30000+0x24]==14);
 assert(g_mem[0x30000+70+0x10]==19 && g_mem[0x30000+70+0x24]==13);
 assert(rd16(g_mem,s+0x12)==1987 && rd16(g_mem,s+0x18)==14);
 starting_players_reset();g_mem[0x30000+0x24]=17;starting_players_restore();
 assert(g_mem[0x30000+0x24]==17); /* normal development is never rolled back */
 protect=0;starting_players_capture();invoke(f_00535a80);assert(initialized==2);
 starting_players_restore();assert(g_mem[0x30000+0x10]==20 && g_mem[0x30000+0x24]==14);
 invoke(f_00532e00);invoke(f_00533710);assert(fake==1 && shuffled==1);
 protect=1;invoke(f_00532e00);invoke(f_00533710);assert(fake==1 && shuffled==1);
 for(int real=0;real<2;real++){
  real_intake=real;cpu.esp=0x80000;cpu.ecx=0x60000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,s);
  f_007abac0();assert(cpu.esp==0x80008 && generated==real);
 }
 protect=0;real_intake=0;cpu.esp=0x80000;cpu.ecx=0x60000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,s);
 f_007abac0();assert(generated==2);
 starting_players_reset();free(g_mem);puts("starting players: original initialization retained across relocation, raw zeros not restored, development and real-only guards passed");
}

