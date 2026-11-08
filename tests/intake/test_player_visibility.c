#include "win/player_visibility.h"
#include "win/options.h"
#include "rt_host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
int (*rt_heap_zone)(void);
enum { STAFF = 0x200000, STACK = 0x300000, SCREEN = 0x400000, ROWS = 0x410000 };
static unsigned profiles, candidates, rows_added, selections, fills;
static int full_search;
void f_008702a0(void), f_007af600(void), f_007af870(void), f_007af160(void), f_00896a90(void);
uint32_t rt_full_player_search(uint32_t screen, uint32_t staff);
int options_bool(OptionId id) { assert(id == OPT_FULL_PLAYER_SEARCH); return full_search; }
void o_008702a0(void) { profiles++; rt_ret_cdecl(123); }
void o_007af600(void) { candidates++; rt_ret_stdcall(0, 1); }
void o_007af870(void) { rows_added++; rt_ret_stdcall(1, 1); }
void o_007af160(void)
{
    fills++;
    assert(rd32(g_mem, SCREEN + 0x1f6) == 1);
    assert(rd32(g_mem, ROWS + 12) == 1);
    rt_ret_stdcall(1, 3);
}
void o_00808690(void) { rt_ret_stdcall(1, 0); }
void o_00896a90(void) { selections++; rt_ret_stdcall(1, 4); }
int youth_selection_set_hook(void) { return 0; }
void rt_club_roster_promote(uint32_t club, uint32_t staff) { (void)club; (void)staff; }

static uint32_t person(unsigned id) { return STAFF + id * 110u; }
static void born(unsigned id, int year, int day)
{
    uint32_t s = person(id);
    wr32(g_mem, s, id); wr32(g_mem, s + 0x61, 0x500000 + id * 70);
    wr16(g_mem, s + 0x10, day); wr16(g_mem, s + 0x12, year);
}
static void today(int year, int day)
{ wr16(g_mem, 0xae2c92, year); wr16(g_mem, 0xae2c90, day); }
static void frame(unsigned n)
{
    memset(&cpu, 0, sizeof cpu); cpu.esp = STACK; cpu.ecx = SCREEN;
    wr32(g_mem, STACK, 0xfeedface);
    for (unsigned i = 0; i < n; i++) wr32(g_mem, STACK + 4 + i * 4, 0);
}
int main(void)
{
    g_mem = calloc(1, 0x1000000); assert(g_mem);
    wr32(g_mem, 0xae23bc, STAFF); wr32(g_mem, 0xae2364, 4);
    born(0, 2008, 100); born(1, 1990, 100); born(2, 2009, 100); born(3, 0, 0);
    today(2020, 99);
    assert(!player_is_visible(person(0)) && player_is_visible(person(1)));
    assert(!player_is_visible(person(2)) && player_is_visible(person(3)));
    assert(player_is_visible(person(4))); /* virtual rows keep original rules */
    today(2020, 100); assert(player_is_visible(person(0)));
    today(2020, 99);
    frame(5); wr32(g_mem, STACK + 4, person(0)); f_008702a0();
    assert(!profiles && cpu.esp == STACK + 4 && !cpu.eax);
    frame(5); wr32(g_mem, STACK + 4, person(1)); f_008702a0(); assert(profiles == 1);
    frame(1); wr32(g_mem, STACK + 4, person(0)); f_007af600();
    assert(!candidates && cpu.eax == 1 && cpu.esp == STACK + 8);
    frame(1); wr32(g_mem, STACK + 4, person(1)); f_007af600(); assert(candidates == 1 && !cpu.eax);
    wr32(g_mem, ROWS + 12, 0); frame(1); wr32(g_mem, STACK + 4, ROWS); f_007af870();
    assert(!rows_added && !cpu.eax && cpu.esp == STACK + 8);
    wr32(g_mem, ROWS + 12, 1); frame(1); wr32(g_mem, STACK + 4, ROWS); f_007af870(); assert(rows_added == 1);
    full_search = 1; assert(!rt_full_player_search(SCREEN, person(0)));
    assert(rt_full_player_search(SCREEN, person(1)));
    frame(4); wr32(g_mem, STACK + 12, person(0)); f_00896a90();
    assert(!selections && !cpu.eax && cpu.esp == STACK + 20);
    frame(4); wr32(g_mem, STACK + 12, person(1)); f_00896a90(); assert(selections == 1);
    wr32(g_mem, SCREEN + 0x1ee, ROWS); wr32(g_mem, SCREEN + 0x1f6, 3);
    for (unsigned i = 0; i < 3; i++) wr32(g_mem, ROWS + i * 45 + 12, i);
    frame(3); f_007af160(); assert(fills == 1 && cpu.esp == STACK + 16);
    /* Only the boundary birthday matters; invalid dates/non-players stay original. */
    born(0, 2088, 59); today(2100, 57); assert(!player_is_visible(person(0)));
    today(2100, 58); assert(player_is_visible(person(0)));
    born(0, 2200, 0); today(2100, 100); assert(!player_is_visible(person(0)));
    wr32(g_mem, person(0) + 0x61, 0); assert(player_is_visible(person(0)));
    /* The same duplicate-test gate serves staff search (original 0x7afce3).
     * Dormant historical capacity must never become blank unemployed staff. */
    uint32_t reserved = person(0);
    g_mem[reserved + 0x5f] = 6; g_mem[reserved + 0x6d] = 0xbd;
    wr32(g_mem, reserved + 0x69, 0x600000); /* allocated non-player data */
    assert(!player_is_visible(reserved));
    frame(1); wr32(g_mem, STACK + 4, reserved); f_007af600();
    assert(candidates == 1 && cpu.eax == 1 && cpu.esp == STACK + 8);
    frame(5); wr32(g_mem, STACK + 4, reserved); f_008702a0(); assert(profiles == 1);
    /* Untagged unused reserve is hidden too; genuine active staff keeps its rules. */
    g_mem[reserved + 0x6d] = 0; assert(!player_is_visible(reserved));
    g_mem[reserved + 0x6d] = 0xbd; g_mem[reserved + 0x5f] = 1;
    assert(player_is_visible(reserved));
    /* Admission creates a real player: an adult is visible despite an old marker. */
    born(0, 1990, 100); g_mem[reserved + 0x5f] = 2;
    assert(player_is_visible(reserved));
    g_mem[reserved+0x5f]=1;wr32(g_mem,reserved+0x61,0);
    wr32(g_mem,0xae23f0,0x600000);wr32(g_mem,0xae2398,1);
    assert(!person_is_searchable(reserved)); /* initialized non-player but no name */
    frame(5);wr32(g_mem,STACK+4,reserved);f_008702a0();assert(profiles==1);
    wr32(g_mem,SCREEN+0x1ee,ROWS);wr32(g_mem,SCREEN+0x1f6,2);
    wr32(g_mem,ROWS+12,0);wr32(g_mem,ROWS+45+12,1);
    frame(3);f_007af160();assert(fills==2); /* cached staff rows are compacted too */
    wr32(g_mem,0xae23f8,0x620000);wr32(g_mem,0xae23a0,1);
    memcpy(g_mem+0x620000,"Bebeto",7);wr32(g_mem,reserved+12,0x620000);
    assert(person_is_searchable(reserved)); /* common-name-only people are valid */
    puts("player visibility: birthdays, search counts, dormant staff, profile and selection guards passed");
    free(g_mem); return 0;
}
