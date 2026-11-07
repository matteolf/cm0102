#include "rt.h"
#include "win/startup_log.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
static unsigned originals;
uint64_t host_unix_time_us(void) { static uint64_t t; return t += 100000; }
void o_007bfd50(void) { ++originals; cpu.eax = 0x12345678; rt_ret_stdcall(cpu.eax, 1); }
int gold_history_person(uint32_t person, uint32_t index);
void f_007bfd50(void);
int main(void) {
    uint64_t early = startup_begin("before flat memory initialization");
    startup_end("before flat memory initialization", early);
    g_mem = calloc(1, 0x1000000); assert(g_mem);
    uint32_t p = 0x200000;
    g_mem[p+0x5f]=6; g_mem[p+0x6d]=0xbd;
    assert(!gold_history_person(p, 1));
    g_mem[p+0x6d]=0; assert(gold_history_person(p, 1));
    g_mem[p+0x6d]=0xbd; g_mem[p+0x5f]=1;
    assert(gold_history_person(p, 1)); /* real non-player */
    g_mem[p+0x5f]=2; wr32(g_mem,p+0x61,0x300000);
    assert(gold_history_person(p, 1)); /* admitted player */
    cpu.esp=0x400000; wr32(g_mem,cpu.esp,0xfeedface);
    f_007bfd50(); assert(originals==1 && cpu.eax==0x12345678 && cpu.esp==0x400008);
    free(g_mem); puts("history startup: dormant exclusion, active people and wrapper ABI passed");
}
