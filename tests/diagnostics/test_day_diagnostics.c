#include "win.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;static uint64_t tick;
uint64_t host_unix_time_us(void){return tick+=125000;}
void f_005ce060(void);void f_005ce2d0(void);void f_004c7ac0(void);void f_00945b00(void);
void o_005ce060(void){rt_ret_cdecl(17);}void o_005ce2d0(void){rt_ret_cdecl(18);}
void o_004c7ac0(void){rt_ret_stdcall(19,0);}void o_00945b00(void){rt_ret_cdecl(0);}
static void check(void (*fn)(void),uint32_t expected)
{cpu=(Cpu){.esp=0x1000,.eax=7,.ebx=8,.ecx=9,.df=1};fn();assert(cpu.esp==0x1004&&cpu.eax==expected&&cpu.ebx==8&&cpu.ecx==9&&cpu.df==1);}
int main(void)
{
 g_mem=calloc(1,0xc00000);assert(g_mem);wr16(g_mem,0xae2c90,252);wr16(g_mem,0xae2c92,2001);
 check(f_005ce060,17);check(f_005ce2d0,18);check(f_004c7ac0,19);
 strcpy(win_str(0x2000),"intertoto.tmp");strcpy(win_str(0x2100),"ab");wr32(g_mem,0x1004,0x2000);wr32(g_mem,0x1008,0x2100);check(f_00945b00,0);
 free(g_mem);puts("Day diagnostics: original CPU/stack/results retained and append failure logged");
}
