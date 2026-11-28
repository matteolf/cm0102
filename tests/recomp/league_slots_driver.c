/* Link this driver with the generated unit containing f_00669140 and
 * season_league_entries.c, using -ffunction-sections -Wl,--gc-sections.
 * The original constructor and save loops run on synthetic guest records.
 * Only the competition callbacks, date helpers and fatal path are doubled. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "rt.h"
#include "season_league_entries.h"

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static unsigned created, saved;
static uint32_t last_created;

void f_00669140(void), f_00669180(void), f_006692f0(void), f_00669340(void);

void rt_call(uint32_t target)
{
    if (target == 0x400001u) {
        last_created = rd32(g_mem, cpu.esp + 4);
        created++;
        cpu.esp += 4;
    } else {
        assert(target == 0x400002u);
        assert(cpu.ecx == 0x28000u);
        saved++;
        cpu.esp += 8;
    }
    cpu.eax = 1;
}
void f_00549f70(void) { cpu.esp += 20; }
void f_00417c10(void) { cpu.esp += 12; }

static uint32_t nation(unsigned i) { return 0x10000u + i * 290u; }

int main(void)
{
    g_mem = calloc(1, SEASON_LEAGUE_STORAGE_END);
    assert(g_mem);
    cpu.esp = 0x800000u;
    for (unsigned i = 0; i < SEASON_LEAGUE_ACTIVE_CAPACITY; i++) {
        uint32_t entry = season_league_entry_address(i);
        wr32(g_mem, entry, nation(i));
        wr32(g_mem, entry + 8, 0x400001u);
        g_mem[nation(i) + 0x11c] = 2;
    }
    f_00669140();
    const unsigned last_index = SEASON_LEAGUE_ACTIVE_CAPACITY - 1;
    assert(g_mem[0xb64738] == SEASON_LEAGUE_ACTIVE_CAPACITY);
    assert(g_mem[season_league_entry_address(last_index) + 20] == last_index);

    f_00669180();
    assert(created == SEASON_LEAGUE_ACTIVE_CAPACITY);
    assert(last_created == season_league_entry_address(last_index));

    uint32_t last = season_league_entry_address(last_index);
    wr32(g_mem, last + 0xc, 1);
    wr32(g_mem, last + 0x10, 0x27000u);
    wr32(g_mem, 0x27000u, 0x28000u);
    wr32(g_mem, 0x28000u, 0x29000u);
    wr32(g_mem, 0x2901cu, 0x400002u);
    f_006692f0();
    assert(saved == 1);

    wr32(g_mem, cpu.esp + 4, nation(last_index));
    f_00669340();
    assert((cpu.eax & 255) == last_index);

    wr32(g_mem, last + 8, 0);
    f_00669140();
    assert(g_mem[0xb64738] == last_index);
    free(g_mem);
    puts("Native league test passed: creation callbacks, save callback, lookup, and fixture types through the expanded limit");
}
void f_00944cff(void) { abort(); }
void f_0090d130(void) { abort(); }
void f_00944c9f(void) { abort(); }
void f_005e8290(void) { abort(); }
