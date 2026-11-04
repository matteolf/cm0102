#include "rt.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

uint8_t *g_mem;
uint32_t rt_club_roster_limit(uint32_t club, uint32_t prospective_count);

int main(void)
{
    g_mem = calloc(1, 0xb00000);
    assert(g_mem);
    const uint32_t table = 0x100000, stride = 0x245;
    wr32(g_mem, 0xae23b4, table);
    wr32(g_mem, 0xae235c, 7);
    wr32(g_mem, 0xae2350, 2);
    for (uint32_t row = 0; row < 7; row++) wr32(g_mem, table + row * stride, row);
    for (uint32_t row = 0; row < 3; row++) {
        assert(!rt_club_roster_limit(table + row * stride, 50));
        assert(!rt_club_roster_limit(table + row * stride, 51));
        assert(!rt_club_roster_limit(table + row * stride, 5001));
    }
    for (uint32_t row = 3; row < 7; row++) {
        assert(!rt_club_roster_limit(table + row * stride, 50));
        assert(rt_club_roster_limit(table + row * stride, 51));
        assert(rt_club_roster_limit(table + row * stride, 5001));
    }
    assert(rt_club_roster_limit(0, 51));
    assert(rt_club_roster_limit(table + 1, 51));
    assert(rt_club_roster_limit(table + 7 * stride, 51));
    wr32(g_mem, table, 99);
    assert(rt_club_roster_limit(table, 51));
    free(g_mem);
    puts("roster mutations: club cap removed; national and invalid rows retain original limit");
    return 0;
}
