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
static int protect=1, fake, shuffled,real_intake,generated;
static uint32_t player_capacity=3*70;
uint32_t rt_block_size(uint32_t p)
{
    assert(p==0x30000 || p==0x61000);
    return p==0x61000 ? 3*16 : player_capacity;
}
const char *regen_origin_pool_name(uint32_t id){(void)id;return NULL;}
void regen_origin_record(uint32_t staff,const char *source){(void)staff;(void)source;}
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
{cpu.esp=0x80000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);fn();assert(cpu.esp==0x80004);}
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
 /* Zero and negative database values must not be reinterpreted. */
 g_mem[p+20]=0;wr16(g_mem,p+7,(uint16_t)-2);
 uint8_t original[140];memcpy(original,g_mem+p,140);
 starting_players_capture();
 for(int i=0;i<3;i++){memset(g_mem+p+i*70+4,99,66);memset(g_mem+s+i*110+0x56,88,8);}
 wr16(g_mem,s+0x12,1987);wr16(g_mem,s+0x18,14);wr16(g_mem,s+0x22,99);
 /* Tables may be reallocated between the loader and the first game day. */
 memcpy(g_mem+0x30000,g_mem+p,210);wr32(g_mem,0xae23c4,0x30000);
 starting_players_restore();assert(!memcmp(original,g_mem+0x30000,140));
 assert(g_mem[0x30000+140+4]==99); /* subsequent imported player */
 assert(g_mem[s+0x56]==17 && rd16(g_mem,s+0x22)==11);
 assert(g_mem[s+220+0x56]==88);assert(rd16(g_mem,s+0x12)==1987 && rd16(g_mem,s+0x18)==14);
 /* Emulate original initialization: unknown skill becomes a concrete value,
  * a known skill is encoded relative to CA, and missing personality is filled.
  * A later end-of-creation restore must keep this initialized representation. */
 g_mem[0x30000+0x1e]=(uint8_t)(int8_t)-30;
 g_mem[0x30000+0x21]=14;g_mem[s+0x56]=13;
 starting_players_initialized();
 g_mem[0x30000+0x1e]=20;g_mem[0x30000+0x21]=0;g_mem[s+0x56]=0;
 starting_players_restore();
 assert((int8_t)g_mem[0x30000+0x1e]==-30 && g_mem[0x30000+0x21]==14 && g_mem[s+0x56]==13);
 starting_players_reset();g_mem[0x30004]=19;starting_players_restore();assert(g_mem[0x30004]==19); /* development */
 protect=0;starting_players_capture();g_mem[0x30004]=20;starting_players_restore();assert(g_mem[0x30004]==20);
 invoke(f_00532e00);invoke(f_00533710);assert(fake==1 && shuffled==1);
 protect=1;invoke(f_00532e00);invoke(f_00533710);assert(fake==1 && shuffled==1);
 const uint32_t pool=0x61000, self=0x60000;
 wr32(g_mem,self+0x3c,pool);wr32(g_mem,self+0x40,1);
 wr32(g_mem,pool,1);
 for(int real=0;real<2;real++){
  real_intake=real;cpu.esp=0x80000;cpu.ecx=0x60000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,s);
  f_007abac0();assert(cpu.esp==0x80008 && generated==real);
 }
 protect=0;real_intake=0;cpu.esp=0x80000;cpu.ecx=0x60000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);wr32(g_mem,cpu.esp+4,s);
 f_007abac0();assert(generated==2);
 /* A stale ID must never be multiplied by the player record size by the native writer. */
 wr32(g_mem,self+0x40,3);
 wr32(g_mem,pool,67160);wr32(g_mem,pool+16,2);wr32(g_mem,pool+32,1);
 wr32(g_mem,pool+40,42);
 player_capacity=2*70; /* the active count still says three */
 cpu.esp=0x80000;cpu.ecx=self;
 f_007abac0();assert(cpu.esp==0x80008 && generated==3);
 assert(rd32(g_mem,self+0x40)==1 && rd32(g_mem,pool)==1 && rd32(g_mem,pool+8)==42);
 assert(rd32(g_mem,pool+16)==UINT32_MAX);
 wr32(g_mem,pool,67161);
 cpu.esp=0x80000;cpu.ecx=self;
 f_007abac0();assert(cpu.esp==0x80008 && generated==3 && !rd32(g_mem,self+0x40));
 cpu.esp=0x80000;cpu.ecx=self;
 f_007abac0();assert(cpu.esp==0x80008 && generated==3);
 starting_players_reset();free(g_mem);puts("starting players: exact database values, dates, relocated tables, new intake, development and fake-player guards passed");
}
