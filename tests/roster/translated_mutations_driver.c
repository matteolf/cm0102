/* Runs actual translated 3.9.68 join/leave/membership code against a moving
 * vector fixture. Human-club detection is a test double; date copying is also
 * translated from the original. This checks the instruction-site changes,
 * while runtime allocation/import is tested independently. */
#include "rt.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;

enum { CLUBS = 0x100000, CLUB_SIZE = 0x245, STAFF = 0x200000,
       STAFF_SIZE = 0x6e, STACK = 0x700000, DATE = 0x600000 };
static uint32_t next = 0x800000, data[2], capacity[2];
static int human = 1;

void f_0053b9a0(void);
void f_0053bd10(void);
void f_0053c190(void);
void init_original_tables(void);

uint32_t rt_club_roster_data(uint32_t club, uint32_t need_free)
{
    uint32_t row = (club - CLUBS) / CLUB_SIZE;
    if (row >= 2) return club + 0xd7;
    if (!data[row]) {
        capacity[row] = 50;
        data[row] = next;
        next += capacity[row] * 4;
        memcpy(g_mem + data[row], g_mem + club + 0xd7, 200);
    }
    if (need_free) {
        uint32_t i;
        for (i = 0; i < capacity[row]; i++) if (!rd32(g_mem, data[row] + i * 4)) break;
        if (i == capacity[row]) {
            uint32_t old = data[row];
            data[row] = next;
            capacity[row] *= 2;
            next += capacity[row] * 4;
            assert(next < 0xf00000);
            memcpy(g_mem + data[row], g_mem + old, capacity[row] * 2);
        }
    }
    return data[row];
}

uint32_t rt_club_roster_capacity(uint32_t club)
{
    uint32_t row = (club - CLUBS) / CLUB_SIZE;
    if (row >= 2) return 50;
    assert(data[row]);
    return capacity[row];
}

void rt_club_roster_write(uint32_t club, uint32_t slot, uint32_t staff)
{
    uint32_t at = rt_club_roster_data(club, 0);
    assert(slot < rt_club_roster_capacity(club));
    wr32(g_mem, at + slot * 4, staff);
    if (slot < 50) wr32(g_mem, club + 0xd7 + slot * 4, staff);
}

void f_00600a50(void) { cpu.eax = (uint32_t)human; cpu.esp += 4; }
void f_0053b4f0(void) { abort(); }
void f_005e8290(void) { abort(); }
void f_0090d130(void) { abort(); }
void f_00944c9f(void) { abort(); }
void f_00944cff(void) { abort(); }
void rt_bad_jump(uint32_t a, uint32_t b) { (void)a; (void)b; abort(); }

static uint32_t call(void (*fn)(void), unsigned n, const uint32_t *args)
{
    cpu = (Cpu){0,0,0,0x11111111,STACK,0x22222222,0x33333333,0x44444444,0};
    wr32(g_mem, STACK, 0xdeadbeef);
    for (unsigned i = 0; i < n; i++) wr32(g_mem, STACK + 4 + 4 * i, args[i]);
    fn();
    assert(cpu.esp == STACK + 4 && cpu.ebx == 0x11111111 && cpu.ebp == 0x22222222 &&
           cpu.esi == 0x33333333 && cpu.edi == 0x44444444 && !cpu.df);
    return cpu.eax;
}

static uint32_t staff(uint32_t id) { return STAFF + id * STAFF_SIZE; }

static uint32_t join(uint32_t club, uint32_t id, uint32_t job)
{
    uint32_t args[] = {club, staff(id), job, DATE, 1, 0};
    return call(f_0053bd10, 6, args);
}

static uint32_t leave(uint32_t club, uint32_t id)
{
    uint32_t args[] = {club, staff(id), DATE, 1, 0};
    return call(f_0053c190, 5, args);
}

static uint32_t has(uint32_t club, uint32_t id, uint32_t job)
{
    uint32_t args[] = {club, job, staff(id)};
    return call(f_0053b9a0, 3, args);
}

int main(void)
{
    g_mem = calloc(1, 0x1000000);
    assert(g_mem);
    init_original_tables();
    wr32(g_mem, 0xae23b4, CLUBS);
    wr32(g_mem, 0xae235c, 4);
    wr32(g_mem, 0xae2350, 1);
    wr32(g_mem, 0xae23bc, STAFF);
    wr32(g_mem, 0xae2364, 1100);
    for (unsigned i = 0; i < 4; i++) wr32(g_mem, CLUBS + i * CLUB_SIZE, i);
    for (unsigned i = 0; i < 1100; i++) {
        wr32(g_mem, staff(i), i);
        wr32(g_mem, staff(i) + 0x61, 0x500000 + 80 * i);
        wr16(g_mem, 0x500000 + 80 * i + 5, 100);
    }
    wr32(g_mem, DATE, 0x07ea0064);
    wr32(g_mem, DATE + 4, 123);
    const uint32_t coach_guard = CLUBS + 0x19f + 4 * 4;
    wr32(g_mem, coach_guard, 0x12345678);
    for (uint32_t i = 0; i < 1000; i++) {
        assert(join(CLUBS, i, 11) == 1);
        assert(rd32(g_mem, staff(i) + 0x39) == CLUBS);
        assert(rd8(g_mem, staff(i) + 0x3d) == 11);
        assert(rd32(g_mem, staff(i) + 0x3e) == rd32(g_mem, DATE));
        assert(rd32(g_mem, staff(i) + 0x42) == 123);
        assert(rd32(g_mem, coach_guard) == 0x12345678);
    }
    assert(capacity[0] >= 1000);
    for (unsigned i = 0; i < 1000; i += 49) assert(has(CLUBS, i, 11) == 1);
    assert(has(CLUBS, 999, 11) == 1 && has(CLUBS, 1000, 11) == 1);
    assert(!leave(CLUBS + CLUB_SIZE, 255));
    assert(rd32(g_mem, staff(255) + 0x39) == CLUBS);
    assert(leave(CLUBS, 255) == 1);
    assert(!rd32(g_mem, staff(255) + 0x39));
    assert(join(CLUBS, 1000, 11) == 1 && has(CLUBS, 1000, 11));

    assert(join(CLUBS, 1001, 12) == 1 && rd32(g_mem, CLUBS + 0xcf) == staff(1001));
    assert(has(CLUBS, 1001, 12) == 1 && leave(CLUBS, 1001) == 1 && !rd32(g_mem, CLUBS + 0xcf));
    assert(join(CLUBS, 1002, 13) == 1 && rd32(g_mem, CLUBS + 0xd3) == staff(1002));
    assert(has(CLUBS, 1002, 13) == 1 && leave(CLUBS, 1002) == 1 && !rd32(g_mem, CLUBS + 0xd3));
    assert(join(CLUBS, 1003, 15) == 1 && rd32(g_mem, CLUBS + 0x19f) == staff(1003));
    assert(has(CLUBS, 1003, 15) == 1 && leave(CLUBS, 1003) == 1 && !rd32(g_mem, CLUBS + 0x19f));
    human = 0;
    assert(join(CLUBS, 1004, 6) == 1 && rd8(g_mem, staff(1004) + 0x3d) == 13);
    assert(has(CLUBS, 1004, 13) == 1 && leave(CLUBS, 1004) == 1);
    assert(join(CLUBS, 1005, 8) == 1 && rd8(g_mem, staff(1005) + 0x3d) == 15);
    assert(has(CLUBS, 1005, 15) == 1 && leave(CLUBS, 1005) == 1);

    const uint32_t national = CLUBS + 2 * CLUB_SIZE;
    for (unsigned i = 0; i < 50; i++) assert(join(national, i, 11) == 1);
    assert(!join(national, 50, 11));
    assert(rd32(g_mem, staff(50) + 0x39) == CLUBS && !rd32(g_mem, staff(50) + 0x24));
    assert(leave(national, 49) == 1 && join(national, 50, 11) == 1);
    assert(rd32(g_mem, staff(50) + 0x24) == national);
    assert(rd32(g_mem, coach_guard) == 0x12345678);
    free(g_mem);
    puts("translated original: 1000-player join, membership, leave, role/date/link side effects and national cap passed");
    return 0;
}
