#include "roster_rebuild.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MEM_SIZE = 0xb00000, STAFF = 0x10000, CLUBS = 0x200000,
       CONTRACTS = 0x300000, MANAGER = 0x310000, LINKS = 0x500000,
       STAFF_SIZE = 0x6e, CLUB_SIZE = 0x245, VIRTUAL = 0x700000,
       STAFF_COUNT = 0xae2364, STAFF_TABLE = 0xae23bc, CLUB_COUNT = 0xae235c,
       CLUB_TABLE = 0xae23b4, NATION_COUNT = 0xae2350, STAFF_LINKS = 0xae2d0c,
       CONTRACT_MANAGER = 0xae1050 };
static uint8_t *memory;

static void put(uint32_t at, uint32_t value)
{
    memory[at] = (uint8_t)value;
    memory[at + 1] = (uint8_t)(value >> 8);
    memory[at + 2] = (uint8_t)(value >> 16);
    memory[at + 3] = (uint8_t)(value >> 24);
}

static void fixture(void)
{
    memset(memory, 0, MEM_SIZE);
    put(STAFF_COUNT, 3000);
    put(STAFF_TABLE, STAFF);
    put(CLUB_COUNT, 4);
    put(CLUB_TABLE, CLUBS);
    put(NATION_COUNT, 1);
    put(STAFF_LINKS, LINKS);
    put(CONTRACT_MANAGER, MANAGER);
    put(MANAGER, CONTRACTS);
    put(MANAGER + 4, 200); /* allocated capacity */
    put(MANAGER + 8, 200); /* used entries */
    for (uint32_t i = 0; i < 4; i++) put(CLUBS + i * CLUB_SIZE, i);
    for (uint32_t i = 0; i < 3000; i++) {
        uint32_t s = STAFF + i * STAFF_SIZE;
        put(s, i);
        put(s + 0x39, CLUBS + CLUB_SIZE);
        put(s + 0x61, 0x800000);
        memory[s + 0x3d] = 11;
        put(LINKS + i * 79, UINT32_MAX);
        put(LINKS + i * 79 + 4, UINT32_MAX);
        if (i < 100) {
            put(LINKS + i * 79, 2 * i);
            put(LINKS + i * 79 + 4, 2 * i + 1);
            put(CONTRACTS + 2 * i * 80, i);
            put(CONTRACTS + 2 * i * 80 + 4, 0); /* parent */
            put(CONTRACTS + (2 * i + 1) * 80, i);
            put(CONTRACTS + (2 * i + 1) * 80 + 4, 1); /* borrowing club */
        }
    }
    for (uint32_t i = 0; i < 50; i++) {
        put(CLUBS + 0xd7 + i * 4, STAFF + (49 - i) * STAFF_SIZE);
        put(CLUBS + CLUB_SIZE + 0xd7 + i * 4, STAFF + i * STAFF_SIZE);
    }
    put(CLUBS + 0xd7 + 4, STAFF + 49 * STAFF_SIZE); /* repeat pointer */
    put(CLUBS + 0xd7 + 49 * 4, VIRTUAL);
    put(VIRTUAL, 3000); /* virtual staff has no row in the real staff table */
    put(VIRTUAL + 0x61, 0x800000);
    /* National selections must never create normal club membership. */
    put(STAFF + 0x24, CLUBS + 2 * CLUB_SIZE);
    put(CLUBS + 2 * CLUB_SIZE + 0xd7, STAFF + 200 * STAFF_SIZE);
}

typedef struct {
    uint32_t seen[2][3001];
    uint32_t first[2], counts[2], calls, fail_at;
} Result;

static int emit(uint32_t club, uint32_t staff, void *context)
{
    Result *r = context;
    if (r->fail_at && r->calls == r->fail_at) return 1;
    assert(club < 2);
    uint32_t row = staff == VIRTUAL ? 3000 : (staff - STAFF) / STAFF_SIZE;
    assert(row <= 3000);
    assert(staff == VIRTUAL || staff == STAFF + row * STAFF_SIZE);
    assert(!r->seen[club][row]++); /* duplicate pairs must not be emitted */
    if (!r->counts[club]) r->first[club] = staff;
    r->counts[club]++;
    r->calls++;
    return 0;
}

int main(void)
{
    memory = calloc(1, MEM_SIZE);
    assert(memory);
    fixture();
    Result r = {0};
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_OK);
    assert(r.counts[0] == 101 && r.counts[1] == 3000 && r.calls == 3101);
    assert(r.first[0] == STAFF + 49 * STAFF_SIZE && r.first[1] == STAFF);
    for (uint32_t i = 0; i < 100; i++) assert(r.seen[0][i] && r.seen[1][i]);
    assert(r.seen[0][3000] && !r.seen[1][3000]);
    memset(&r, 0, sizeof r);
    r.fail_at = 17;
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_EMIT_FAILED && r.calls == 17);

    memset(&r, 0, sizeof r);
    put(LINKS + 99 * 79 + 4, 200); /* index at count is outside, despite room in memory */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    /* During creation an unfinished loan does not invalidate every roster.
     * Other established loans still keep both memberships, and the unfinished
     * player's active club remains available beyond the legacy 50 slots. */
    assert(roster_rebuild_during_creation(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_OK);
    assert(r.counts[0] == 100 && r.counts[1] == 3000);
    assert(!r.seen[0][99] && r.seen[1][99] && r.seen[0][98]);
    memset(&r, 0, sizeof r);
    fixture();
    put(CONTRACTS + 199 * 80, 98); /* contract belongs to another staff */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    assert(roster_rebuild_during_creation(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_OK);
    assert(r.counts[0] == 100 && r.counts[1] == 3000);
    memset(&r, 0, sizeof r);
    fixture();
    put(MANAGER + 8, 201); /* used cannot exceed capacity */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    assert(roster_rebuild_during_creation(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    fixture();
    put(STAFF + 2999 * STAFF_SIZE + 0x39, CLUBS + 1); /* wrong alignment */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    fixture();
    put(STAFF_TABLE, UINT32_MAX - 10); /* 32-bit address overflow */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    assert(roster_rebuild(memory, STAFF_LINKS, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    assert(roster_rebuild(NULL, MEM_SIZE, emit, &r) == ROSTER_REBUILD_INVALID && !r.calls);
    assert(roster_rebuild(memory, MEM_SIZE, NULL, &r) == ROSTER_REBUILD_INVALID && !r.calls);

    fixture();
    put(CONTRACT_MANAGER, 0); /* new game before contracts are constructed */
    assert(roster_rebuild(memory, MEM_SIZE, emit, &r) == ROSTER_REBUILD_OK);
    assert(r.counts[0] == 49 && r.counts[1] == 3000); /* repeated pointer deduped; no derived parents */
    free(memory);
    puts("roster rebuild: 3000-player club, loan overlap, virtual/cache order, malformed tables passed");
    return 0;
}
