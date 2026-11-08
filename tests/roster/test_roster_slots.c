#include "win/options.h"
int options_bool(OptionId id){(void)id;return 1;}
#include "rt.h"
#include "win/roster_slots.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Cpu cpu;
int rt_unwinding;
uint8_t *g_mem;
enum { MEMORY = 0x1000000, CLUB = 0x100000, STAFF = 0x200000, HEAP = 0xc00000 };
static uint32_t heap = HEAP, allocations;
uint32_t rt_alloc_zero(uint32_t bytes)
{
    uint32_t p = heap;
    allocations++;
    heap += (bytes + 15) & ~15u;
    assert(heap < MEMORY);
    memset(g_mem + p, 0, bytes);
    return p;
}
void rt_free(uint32_t p) { assert(p >= HEAP && p < heap); }
uint32_t rt_callback(uint32_t target, int n, const uint32_t *args)
{ (void)target; (void)n; (void)args; abort(); }
void rt_fatal(const char *format, ...) { (void)format; abort(); }

static uint32_t staff(uint32_t id) { return STAFF + id * 0x6e; }
static void add(uint32_t id)
{
    uint32_t data = rt_club_roster_data(CLUB, 1), cap = rt_club_roster_capacity(CLUB), i;
    for (i = 0; i < cap; i++) if (!rd32(g_mem, data + i * 4)) break;
    assert(i < cap);
    rt_club_roster_write(CLUB, i, staff(id));
    wr32(g_mem, staff(id) + 0x39, CLUB);
    wr8(g_mem, staff(id) + 0x3d, 11);
}

int main(void)
{
    g_mem = calloc(1, MEMORY);
    assert(g_mem);
    wr32(g_mem, 0xae23b4, CLUB);
    wr32(g_mem, 0xae235c, 3);
    wr32(g_mem, 0xae2350, 1);
    wr32(g_mem, CLUB, 0);
    wr32(g_mem, CLUB + 0x245, 1);
    wr32(g_mem, CLUB + 2 * 0x245, 2);
    wr32(g_mem, 0xae23bc, STAFF);
    wr32(g_mem, 0xae2364, 1100);
    for (uint32_t i = 0; i < 1100; i++) {
        wr32(g_mem, staff(i), i);
        wr32(g_mem, staff(i) + 0x61, 0x500000);
    }
    cpu = (Cpu){1,2,3,4,5,6,7,8,1};
    Cpu before = cpu;
    for (uint32_t i = 0; i < 1000; i++) {
        add(i);
        assert(rt_club_roster_count(CLUB) == i + 1);
        assert(!memcmp(&cpu, &before, sizeof cpu));
    }
    assert(rt_club_roster_capacity(CLUB) >= 1000);
    assert(rt_club_roster_capacity(CLUB + 0x245) == 50);
    rt_club_roster_promote(CLUB, staff(999));
    assert(rd32(g_mem, CLUB + 0xd7) == staff(999));
    assert(rt_club_roster_count(CLUB) == 1000);
    uint32_t data = rt_club_roster_data(CLUB, 0), cap = rt_club_roster_capacity(CLUB), index = cap;
    for (uint32_t i = 0; i < cap; i++) if (rd32(g_mem, data + 4 * i) == staff(255)) index = i;
    assert(index < cap);
    rt_club_roster_write(CLUB, index, 0);
    wr32(g_mem, staff(255) + 0x39, 0);
    assert(rt_club_roster_count(CLUB) == 999);
    add(1000);
    assert(rt_club_roster_count(CLUB) == 1000);
    rt_club_roster_reset();
    assert(rt_club_roster_count(CLUB) == 1000); /* rebuild beyond the fixed cache */
    uint32_t list[1100], seen[1100] = {0};
    assert(rt_club_roster_list(CLUB, list, 1100) == 1000);
    for (uint32_t i = 0; i < 1000; i++) {
        uint32_t id = rd32(g_mem, list[i]);
        assert(id < 1100 && !seen[id]++);
    }
    assert(!seen[255] && seen[999] && seen[1000]);
    /* A youth match must not expose the full senior vector to original AI
     * readers or let a working-set write alter that canonical vector. */
    data=rt_club_roster_data(CLUB,0);cap=rt_club_roster_capacity(CLUB);
    uint8_t *canonical=malloc((size_t)cap*4);assert(canonical);memcpy(canonical,g_mem+data,(size_t)cap*4);
    uint32_t classic[50];for(unsigned j=0;j<50;j++){classic[j]=rd32(g_mem,CLUB+0xd7+j*4);wr32(g_mem,CLUB+0xd7+j*4,j<11?staff(900+j):0);}
    assert(rt_club_roster_match_begin(CLUB,CLUB+0x245));assert(!rt_club_roster_match_begin(CLUB,CLUB+0x245));
    assert(rt_club_roster_data(CLUB,0)==CLUB+0xd7 && rt_club_roster_capacity(CLUB)==50 && rt_club_roster_count(CLUB)==11);
    rt_club_roster_write(CLUB,0,staff(12));assert(rd32(g_mem,CLUB+0xd7)==staff(900)); /* foreign to match squad */
    rt_club_roster_promote(CLUB,staff(910));assert(rd32(g_mem,CLUB+0xd7)==staff(910));
    rt_club_roster_write(CLUB,11,staff(909));rt_club_roster_write(CLUB,1,0);
    assert(!memcmp(canonical,g_mem+data,(size_t)cap*4) && !memcmp(&cpu,&before,sizeof cpu));
    rt_club_roster_match_end();for(unsigned j=0;j<50;j++)wr32(g_mem,CLUB+0xd7+j*4,classic[j]);
    assert(rt_club_roster_data(CLUB,0)==data && rt_club_roster_count(CLUB)==1000);free(canonical);
    rt_club_roster_freeze(1);
    rt_club_roster_freeze(1);
    assert(rt_club_roster_data(CLUB, 0) == CLUB + 0xd7);
    rt_club_roster_freeze(0);
    assert(rt_club_roster_capacity(CLUB) == 50);
    rt_club_roster_freeze(0);
    assert(rt_club_roster_count(CLUB) == 1000);
    rt_club_roster_reset();
    /* Initializing leagues can read a contract manager while its per-person
     * indices are still zero. Previously every access rebuilt the whole world
     * and failed, returning the truncated classic roster. */
    enum { MANAGER = 0x500000, CONTRACTS = 0x510000, LINKS = 0x600000 };
    wr32(g_mem, 0xae1050, MANAGER);
    wr32(g_mem, 0xae2d0c, LINKS);
    wr32(g_mem, MANAGER, CONTRACTS);
    wr32(g_mem, MANAGER + 4, 1);
    wr32(g_mem, MANAGER + 8, 1);
    wr32(g_mem, CONTRACTS, 0);
    wr32(g_mem, CONTRACTS + 4, 0);
    rt_club_roster_creating(1);
    assert(rt_club_roster_count(CLUB) == 1000);
    uint32_t cached = rt_club_roster_data(CLUB, 0), before_allocations = allocations;
    for (unsigned i = 0; i < 10000; i++) {
        assert(rt_club_roster_data(CLUB, 0) == cached);
        assert(rt_club_roster_count(CLUB) == 1000);
    }
    assert(allocations == before_allocations);
    /* Completion makes the now-valid contract links authoritative again. The
     * same table pointers/count must not reuse an unfinished cached rebuild. */
    for (uint32_t i = 0; i < 1100; i++) {
        wr32(g_mem, LINKS + i * 79, UINT32_MAX);
        wr32(g_mem, LINKS + i * 79 + 4, UINT32_MAX);
    }
    rt_club_roster_creating(0);
    assert(rt_club_roster_count(CLUB) == 1000);
    assert(rt_club_roster_data(CLUB, 0) != cached);
    assert(!memcmp(&cpu, &before, sizeof cpu));
    rt_club_roster_reset();
    /* A stale loan index in live play used to invalidate the whole rebuild:
     * the squad disappeared after slot 50 and free-agent admission had no free
     * slot. Keep active players and allow the original join path to grow. */
    wr32(g_mem, LINKS + 999 * 79, 0);
    wr32(g_mem, LINKS + 999 * 79 + 4, 1); /* index == used count */
    assert(rt_club_roster_count(CLUB) == 1000);
    add(1001);
    assert(rt_club_roster_count(CLUB) == 1001);
    rt_club_roster_reset();
    assert(rt_club_roster_count(CLUB) == 1001);
    /* In-range but owned by another person is equally non-authoritative. */
    rt_club_roster_reset();
    wr32(g_mem, LINKS + 999 * 79 + 4, 0);
    assert(rt_club_roster_count(CLUB) == 1001);
    assert(!memcmp(&cpu, &before, sizeof cpu));
    rt_club_roster_reset();
    free(g_mem);
    puts("runtime roster slots: 1000 members, promotion, removal, rebuild, freeze and CPU preservation passed");
    return 0;
}
