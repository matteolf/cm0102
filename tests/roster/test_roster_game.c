#define _POSIX_C_SOURCE 200809L
#include "roster_game.h"
#include "rt.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SIZE = 0xb00000, STAFF_COUNT = 0xae2364, STAFF_TABLE = 0xae23bc,
       CLUB_COUNT = 0xae235c, CLUB_TABLE = 0xae23b4, NATION_COUNT = 0xae2350,
       STAFF_SIZE = 0x6e, CLUB_SIZE = 0x245, STAFF = 0x1000, CLUBS = 0x200000 };

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static int joined, left, reject_join;

/* Test doubles for the translated functions. Deliberately mutate both guest
 * state and all CPU fields: wrappers must preserve those exact results. */
static void result_cpu(uint32_t eax)
{
    cpu = (Cpu){eax, 2, 3, 4, 5, 6, 7, 8, 1};
}

void o_0053bd10(void)
{
    joined++;
    if (reject_join) { result_cpu(0); return; }
    wr32(g_mem, STAFF + 0x39, CLUBS + CLUB_SIZE);
    result_cpu(1);
}

void o_0053c190(void)
{
    left++;
    wr32(g_mem, STAFF + 0x39, 0);
    result_cpu(1);
}

void f_0053bd10(void);
void f_0053c190(void);

static void fixture(unsigned players)
{
    memset(g_mem, 0, SIZE);
    wr32(g_mem, STAFF_COUNT, players);
    wr32(g_mem, STAFF_TABLE, STAFF);
    wr32(g_mem, CLUB_COUNT, 4);
    wr32(g_mem, CLUB_TABLE, CLUBS);
    wr32(g_mem, NATION_COUNT, 1);
    for (unsigned i = 0; i < 4; i++) wr32(g_mem, CLUBS + i * CLUB_SIZE, i);
    for (unsigned i = 0; i < players; i++) {
        uint32_t at = STAFF + i * STAFF_SIZE;
        wr32(g_mem, at, i);
        wr32(g_mem, at + 0x39, CLUBS);
        g_mem[at + 0x3d] = 11;
        wr32(g_mem, at + 0x61, 0x700000); /* presence of player data */
    }
}

static void imports(void)
{
    Roster r = {0}, saved = {0};
    fixture(3000);
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_OK);
    assert(roster_count(&r, 0) == 3000);
    assert(roster_owner(&r, 2999) == 0);
    /* National selections must not create or change playing-club membership. */
    wr32(g_mem, STAFF + 0x24, CLUBS + 2 * CLUB_SIZE);
    /* Player/manager, player/assistant and player/coach are all players. */
    g_mem[STAFF + 0x3d] = 12;
    g_mem[STAFF + STAFF_SIZE + 0x3d] = 13;
    g_mem[STAFF + 2 * STAFF_SIZE + 0x3d] = 15;
    wr32(g_mem, STAFF + 3 * STAFF_SIZE + 0x61, 0); /* no player data */
    g_mem[STAFF + 4 * STAFF_SIZE + 0x3d] = 8;      /* non-playing coach */
    wr32(g_mem, STAFF + 5 * STAFF_SIZE + 0x39, 0); /* free agent */
    wr32(g_mem, STAFF + 6 * STAFF_SIZE + 0x39, CLUBS + CLUB_SIZE); /* loan's active club */
    wr32(g_mem, STAFF + 7 * STAFF_SIZE + 0x39, CLUBS + 2 * CLUB_SIZE); /* national row excluded */
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_OK);
    assert(r.count == 2996 && roster_count(&r, 1) == 1);
    assert(roster_owner(&r, 0) == 0 && roster_owner(&r, 6) == 1);
    assert(roster_owner(&r, 3) == ROSTER_NONE && roster_owner(&r, 7) == ROSTER_NONE);

    size_t bytes;
    assert(roster_encode(&r, NULL, 0, &bytes) == ROSTER_OK);
    uint8_t *encoded = malloc(bytes);
    assert(encoded && roster_encode(&r, encoded, bytes, NULL) == ROSTER_OK);
    assert(roster_decode(&saved, encoded, bytes) == ROSTER_OK);
    /* Simulate relocated tables after loading. Stable IDs and assignments stay
     * the same, even though every club and staff pointer changes. */
    uint32_t new_clubs = 0x300000, new_staff = 0x400000;
    memcpy(g_mem + new_clubs, g_mem + CLUBS, 4 * CLUB_SIZE);
    memcpy(g_mem + new_staff, g_mem + STAFF, 3000 * STAFF_SIZE);
    for (unsigned i = 0; i < 3000; i++) {
        uint32_t at = new_staff + i * STAFF_SIZE, c = rd32(g_mem, at + 0x39);
        if (c) wr32(g_mem, at + 0x39, c - CLUBS + new_clubs);
    }
    wr32(g_mem, STAFF_TABLE, new_staff);
    wr32(g_mem, CLUB_TABLE, new_clubs);
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_OK);
    assert(r.count == saved.count);
    for (unsigned i = 0; i < 3000; i++) assert(roster_owner(&r, i) == roster_owner(&saved, i));
    wr32(g_mem, new_staff, 99); /* active record ID disagrees with its row */
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_INVALID);
    assert(r.count == saved.count && roster_owner(&r, 0) == 0);
    wr32(g_mem, new_staff, 0);
    wr32(g_mem, new_staff + 0x39, new_clubs + 1); /* unaligned club pointer */
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_INVALID);
    assert(roster_owner(&r, 0) == 0);
    wr32(g_mem, STAFF_TABLE, UINT32_MAX - 8);
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_INVALID);
    assert(roster_import_game(&r, g_mem, 100) == ROSTER_INVALID);
    assert(roster_import_game(&r, NULL, SIZE) == ROSTER_INVALID);
    assert(r.count == saved.count);
    fixture(0); /* loading another game must not retain old memberships */
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_OK && !r.count);
    wr32(g_mem, NATION_COUNT, 3); /* impossible national-team suffix */
    assert(roster_import_game(&r, g_mem, SIZE) == ROSTER_INVALID);
    free(encoded);
    roster_destroy(&r);
    roster_destroy(&saved);
}

static void wrappers(void)
{
    uint8_t *expected = malloc(SIZE);
    assert(expected);
    fixture(1);
    unsetenv("RECOMP_ROSTER_SHADOW");
    f_0053bd10();
    assert(joined == 1 && rt_roster_shadow_owner(0) == ROSTER_NONE);
    setenv("RECOMP_ROSTER_SHADOW", "1", 1);
    o_0053bd10();
    Cpu expected_cpu = cpu;
    memcpy(expected, g_mem, SIZE);
    int calls = joined;
    f_0053bd10();
    assert(joined == calls + 1);
    assert(!memcmp(&cpu, &expected_cpu, sizeof cpu));
    assert(!memcmp(g_mem, expected, SIZE));
    assert(rt_roster_shadow_owner(0) == 1);
    reject_join = 1;
    calls = joined;
    f_0053bd10();
    assert(joined == calls + 1 && cpu.eax == 0 && rt_roster_shadow_owner(0) == 1);
    reject_join = 0;
    o_0053c190();
    expected_cpu = cpu;
    memcpy(expected, g_mem, SIZE);
    calls = left;
    f_0053c190();
    assert(left == calls + 1 && rt_roster_shadow_owner(0) == ROSTER_NONE);
    assert(!memcmp(&cpu, &expected_cpu, sizeof cpu));
    assert(!memcmp(g_mem, expected, SIZE));
    rt_unwinding = 1;
    f_0053bd10();
    assert(rt_roster_shadow_owner(0) == ROSTER_NONE); /* no shadow update while unwinding */
    rt_unwinding = 0;
    f_0053bd10();
    assert(rt_roster_shadow_owner(0) == 1);
    free(expected);
}

int main(void)
{
    g_mem = calloc(1, SIZE);
    assert(g_mem);
    imports();
    wrappers();
    free(g_mem);
    puts("roster game: import, relocation, malformed tables and read-only wrappers passed");
    return 0;
}
