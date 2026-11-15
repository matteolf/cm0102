#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
const uint32_t rt_site_speed_copy=0x719c4e,rt_site_speed_very_fast=0x719866;
void rt_commentary_choose(uint32_t);void f_005fcff0(void);void starter_fixture_subs(uint32_t);
static unsigned native_speed=125;
void o_005fd100(void){native_speed=rt_arg(0);rt_ret_stdcall(0,2);}
void o_005fcff0(void){rt_ret_stdcall(native_speed,1);}
static void set(unsigned caller,unsigned speed){cpu.esp=0x2000;wr32(g_mem,cpu.esp,caller);wr32(g_mem,cpu.esp+4,speed);wr32(g_mem,cpu.esp+8,0);if(caller==0x71a422)rt_commentary_choose(speed);o_005fd100();}
static unsigned get(unsigned manager){cpu.esp=0x2000;wr32(g_mem,cpu.esp,0);wr32(g_mem,cpu.esp+4,manager);f_005fcff0();return cpu.eax&0xffff;}
int main(void){
 char dir[]="/tmp/cm-match-XXXXXX",path[256];assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/settings.txt",dir);options_load(path);
 g_mem=calloc(1,0xc00000);assert(g_mem);
 assert(get(0)==125);set(0x71a422,10);assert(get(0)==10);
 /* Automatic setup, halftime rebuild and next match must not overwrite choice. */
 set(0x6b4772,125);assert(get(0)==10);assert(get(0x10000)==125);
 options_load(path);assert(get(0)==10);set(0x71a422,55);assert(get(0)==55);
 set(0x71a422,0);assert(get(0)==55);options_load(path);assert(get(0)==55);
 const unsigned speeds[]={10,20,55,90,125,150};
 for(unsigned i=0;i<6;i++){set(0x71a422,speeds[i]);set(0x6b4772,125);assert(get(0)==speeds[i]);options_load(path);assert(get(0)==speeds[i]);}
 uint32_t f=0x10000,c=0x11000,friendly=0x12000;
 wr32(g_mem,0xae2c74,friendly);wr32(g_mem,friendly+4,c);wr32(g_mem,0xae2378,1000);wr32(g_mem,f+0x14,c);wr32(g_mem,c,42);
 wr16(g_mem,0xae2c92,2001);wr16(g_mem,0xae2c90,5);wr16(g_mem,f+0x28,2001);wr16(g_mem,f+0x2a,5);
 wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 assert(options_set(OPT_STARTER_FIVE_SUBS,"off"));wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 wr32(g_mem,friendly+4,0x13000);wr32(g_mem,c,900);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 wr32(g_mem,c,42);wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa537);
 assert(options_set(OPT_STARTER_FIVE_SUBS,"on"));starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa559);
 wr16(g_mem,f+0x2a,4);wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa537);
 free(g_mem);unlink(path);rmdir(dir);puts("Match preferences: persistent speed and friendly/competitive substitution rules passed");
}
