/* Synthetic engine fixtures for the >50 squad list builder. These are not
 * differential tests against the original translated function. */
#include "rt.h"
#include "rt_host.h"
#include "club_teams.h"
#include "options.h"
int options_enum(OptionId id){(void)id;return 4;}

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MEMORY = 0x1000000, CLUB = 0x200000, DATA = 0x300000, STACK = 0x600000,
       STAFF = 0x100000, PD = 0x700000, LIST = 0x500000 };
Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static uint32_t cap, members, output[40000], output_count, heap = 0x400000;
static uint32_t chosen_cmp, sort_count, original_calls, topups, human, contract_status;
static uint32_t args_saved[14], unwind_at;

uint32_t rt_club_roster_data(uint32_t c, uint32_t free_slots) { assert(c == CLUB && !free_slots); return DATA; }
uint32_t rt_club_roster_capacity(uint32_t c) { assert(c == CLUB); return cap; }
uint32_t rt_club_roster_count(uint32_t c) { assert(c == CLUB); return members; }
uint32_t rt_alloc(uint32_t size) { uint32_t p = heap; heap += (size + 15) & ~15u; assert(heap < LIST); return p; }
void rt_free(uint32_t p) { (void)p; }
void rt_fatal(const char *fmt, ...) { (void)fmt; abort(); }
void o_004841d0(void) { original_calls++; rt_ret_cdecl(1); }
void f_004841d0(void);

static int by_id(const void *a, const void *b)
{
    uint32_t x, y;
    memcpy(&x, a, 4); memcpy(&y, b, 4);
    uint32_t ix = rd32(g_mem, x), iy = rd32(g_mem, y);
    return (ix > iy) - (ix < iy);
}

uint32_t rt_callback(uint32_t fn, int n, const uint32_t *a)
{
    if (unwind_at == fn) { rt_unwinding = 1; cpu.eax = 0xabc; return cpu.eax; }
    switch (fn) {
    case 0x540a50:
        assert(n == 3 && a[0] == CLUB);
        if (a[1]) wr32(g_mem, a[1], 0);
        return 0;
    case 0x68d080:
        assert(cpu.ecx == LIST && n == 0);
        output_count = 0; return 0;
    case 0x90d4f0: assert(n == 1 && a[0] == CLUB); topups++; return 0;
    case 0x53b900: return 0;
    case 0x600c90: return human;
    case 0x5b7d20: return rd32(g_mem, a[0]);
    case 0x8972c0: return g_mem[a[1] + 0x5d] ? 0 : UINT32_MAX;
    case 0x4cc130: return contract_status;
    case 0x45cbe0: return g_mem[a[0] + 0x60];
    case 0x4cf5a0: return rd32(g_mem, a[0] + 0x58);
    case 0x775790: return 0;
    case 0x945333:
        assert(n == 4 && a[2] == 4);
        chosen_cmp = a[3]; sort_count++;
        qsort(g_mem + a[0], a[1], 4, by_id);
        return 0;
    case 0x68d0d0:
        assert(n == 2 && a[1] == 4 && cpu.ecx == LIST && output_count < 40000);
        output[output_count++] = rd32(g_mem, a[0]); return 1;
    default:
        fprintf(stderr, "unexpected engine call %x\n", fn); abort();
    }
}

static uint32_t staff(unsigned i) { return STAFF + i * 0x6e; }

static void fixture(uint32_t count)
{
    memset(g_mem, 0, MEMORY);
    memset(&cpu, 0, sizeof cpu);
    memset(args_saved, 0, sizeof args_saved);
    heap = 0x400000; cap = members = count; output_count = 0;
    chosen_cmp = sort_count = original_calls = topups = human = contract_status = unwind_at = 0;
    rt_unwinding = 0;
    wr32(g_mem, CLUB, 0);
    wr32(g_mem, CLUB + 0x1db, UINT32_MAX);
    wr32(g_mem, 0xae2364, count);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t s = staff(i), pd = PD + 64 * i;
        wr32(g_mem, s, i);
        wr32(g_mem, s + 0x61, pd);
        wr32(g_mem, s + 0x39, CLUB);
        g_mem[s + 0x18] = 18;
        g_mem[s + 0x60] = 1;
        wr32(g_mem, pd, 1); /* goalkeeper position mask */
        /* Deliberately reverse initial order to exercise original sort calls. */
        wr32(g_mem, DATA + 4 * (count - i - 1), s);
    }
    args_saved[0] = CLUB;
    args_saved[7] = 0x800; /* no availability call by default */
    args_saved[8] = LIST;
}

static void run(void)
{
    cpu.esp = STACK;
    wr32(g_mem, STACK, 0xdeadbeef);
    for (unsigned i = 0; i < 14; i++) wr32(g_mem, STACK + 4 + 4 * i, args_saved[i]);
    f_004841d0();
    if (!rt_unwinding) assert(cpu.esp == STACK + 4);
}

static void extended(void)
{
    static const uint32_t counts[] = {51, 256, 1000};
    for (unsigned j = 0; j < sizeof counts / sizeof *counts; j++) {
        fixture(counts[j]);
        args_saved[2] = 4; /* original comparator 0x4857a0 */
        run();
        assert(!original_calls && topups == 1 && output_count == counts[j]);
        assert(chosen_cmp == 0x4857a0 && sort_count == 1 && cpu.eax == 1);
        for (uint32_t i = 0; i < output_count; i++) assert(output[i] == staff(i));
    }
    fixture(256);
    args_saved[2] = 4 | 0x1000000; /* reversed output of sorted vector */
    run();
    for (uint32_t i = 0; i < output_count; i++) assert(output[i] == staff(255 - i));
    fixture(256);
    args_saved[11] = 16; /* second comparator sorts only the requested prefix */
    run();
    assert(sort_count == 1 && chosen_cmp == 0x4857a0 && output_count == 256);
    fixture(50); run(); assert(original_calls == 1 && !topups);
    fixture(51); args_saved[12] = DATA; run(); assert(original_calls == 1 && !topups);
}

static void filters(void)
{
    fixture(1000);
    for (unsigned i = 0; i < 1000; i++) {
        uint32_t s = staff(i);
        if (i % 2) wr32(g_mem, s + 0x61, 0); /* no playing data */
        else if (i % 4) wr32(g_mem, rd32(g_mem, s + 0x61), 0x40); /* forward */
    }
    args_saved[7] = 0x802; /* goalkeepers only */
    run(); assert(output_count == 250);
    for (unsigned i = 0; i < output_count; i++) assert(rd32(g_mem, output[i]) % 4 == 0);
    fixture(256);
    for (unsigned i = 0; i < 256; i++) g_mem[staff(i) + 0x60] = i % 3 == 0;
    args_saved[7] = 0x1000; run(); assert(output_count == 86); /* available only */
    fixture(256);
    human = 1; contract_status = 2;
    for (unsigned i = 0; i < 256; i++) g_mem[staff(i) + 0x5d] = i < 20;
    args_saved[7] = 0xa00; run(); assert(output_count == 20); /* keep selected first-team reserves */
    fixture(256);
    for (unsigned i = 0; i < 256; i++) g_mem[staff(i) + 0x18] = i < 60 ? 18 : 21;
    wr32(g_mem, CLUB + 0x1db, 42);
    args_saved[7] = 0x8800; run(); assert(output_count == 60); /* under-20/reserve filter */
    fixture(256);
    for (unsigned i = 0; i < 256; i++) g_mem[staff(i) + 0x6d] = i < 100 ? 8 : 0;
    args_saved[7] = 0x80800; run(); assert(output_count == 156);
    fixture(256);
    /* Preserve original signed comparisons for a sentinel ID. A high unsigned
     * ID must not be reclassified as a non-negative virtual staff ID. */
    wr32(g_mem, staff(0), UINT32_MAX);
    g_mem[staff(0) + 0x5e] = 2;
    args_saved[7] = 0x20800;
    run(); assert(output_count == 256);
    fixture(256);
    wr32(g_mem, DATA + 20 * 4, 0); members--;
    run(); assert(output_count == 255); /* sparse capacity must not create a null row */
}

static void youth_membership(void)
{
    fixture(50);club_teams_reset();args_saved[1]=0;
    assert(club_team_move(0,0,CLUB_U20,18));
    run();assert(!original_calls && output_count==49);
    assert(club_team_move(0,0,CLUB_FIRST,18));
    run();assert(output_count==50);
    assert(club_team_move(0,0,CLUB_RESERVES,18));
    run();assert(output_count==49);
    args_saved[1]=1;run();assert(output_count==50);
    assert(club_team_move(0,0,CLUB_U20,18));
    assert(club_team_context_push(0,UINT32_MAX,CLUB_U20));
    run();assert(output_count==1);
    args_saved[12]=DATA;run();assert(!original_calls && output_count==1);
    args_saved[12]=0;
    club_team_context_pop();
    club_teams_reset();
}

static void failure(void)
{
    fixture(51);
    unwind_at = 0x90d4f0;
    run(); assert(rt_unwinding && cpu.eax == 0xabc && !output_count);
    fixture(51);
    /* Exercise the legacy renderer's signed-word boundary without allocating
     * 32768 distinct player records in this small fixture. */
    cap = members = 32768;
    for (unsigned i = 51; i < cap; i++) wr32(g_mem, DATA + i * 4, staff(0));
    run(); assert(cpu.eax == 0 && output_count == 0 && !original_calls);
}

static void minimum_age(void)
{
    fixture(50);
    wr32(g_mem, 0xae23bc, STAFF);
    wr16(g_mem, 0xae2c92, 2020); wr16(g_mem, 0xae2c90, 99);
    wr16(g_mem, staff(0)+0x12, 2008); wr16(g_mem, staff(0)+0x10, 100);
    run(); assert(!original_calls && output_count == 49);
    wr16(g_mem, 0xae2c90, 100);
    run(); assert(original_calls == 1); /* birthday restores the original <=50 path */
    fixture(50);
    wr32(g_mem, 0xae23bc, STAFF);
    wr16(g_mem, 0xae2c92, 2020); wr16(g_mem, 0xae2c90, 99);
    wr16(g_mem, staff(0)+0x12, 2008); wr16(g_mem, staff(0)+0x10, 100);
    args_saved[12] = DATA; run();
    assert(!original_calls && output_count == 49); /* explicit 50-slot source too */
}

int main(void)
{
    g_mem = calloc(1, MEMORY);
    assert(g_mem);
    extended(); filters(); failure(); youth_membership(); minimum_age();
    free(g_mem);
    puts("roster screen: extended lists, original fallback, filters, sorting and unwind passed");
    return 0;
}
