/* Admission's capacity predicate for tools/recomp/roster_slots.py. This removes
 * only the hard club roster limit. National selection and competition squad
 * registration retain their separate rules. Join/leave side effects still run
 * in the translated original, against the dynamic slot vector. */
#include "../rt.h"

#define CLUB_TABLE 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_SIZE 0x245u

uint32_t rt_club_roster_limit(uint32_t club, uint32_t prospective_count)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), count = rd32(g_mem, CLUB_COUNT);
    uint32_t nations = rd32(g_mem, NATION_COUNT);
    if (table && club >= table && (club - table) % CLUB_SIZE == 0 &&
        (uint64_t)nations * 2 <= count) {
        uint32_t row = (club - table) / CLUB_SIZE;
        if (row < count - 2 * nations && rd32(g_mem, club) == row) return 0;
    }
    return prospective_count > 50;
}
