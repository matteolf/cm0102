#include "win.h"
#include "season_league_entries.h"

uint32_t rt_league_entry_count(void)
{
    uint32_t count = SEASON_LEAGUE_ENTRY_COUNT;
    while (count < SEASON_LEAGUE_ACTIVE_CAPACITY) {
        uint32_t entry = season_league_entry_address(count);
        if (!rd32(g_mem, entry) || !rd32(g_mem, entry + 8))
            break;
        count++;
    }
    return count;
}

uint32_t rt_league_entry_capacity(void)
{
    return SEASON_LEAGUE_ACTIVE_CAPACITY;
}

uint32_t rt_league_table_dwords(void)
{
    return SEASON_LEAGUE_ENTRY_CAPACITY * SEASON_LEAGUE_ENTRY_SIZE / sizeof(uint32_t);
}

uint32_t rt_league_entries_end(void)
{
    return season_league_entry_address(rt_league_entry_count());
}

uint32_t rt_league_start_season_frame_extra(void)
{
    return (SEASON_LEAGUE_ACTIVE_CAPACITY - SEASON_LEAGUE_ENTRY_COUNT) * 0xd4u;
}
