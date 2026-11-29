#ifndef RECOMP_SEASON_LEAGUE_ENTRIES_H
#define RECOMP_SEASON_LEAGUE_ENTRIES_H

#include <stdint.h>

/* Native league entry layout. The first eight entries serve other competition
 * creators. Domestic entries start at eight and are also used by the setup UI. */
enum {
    SEASON_LEAGUE_ENTRY_BASE = 0x60000080u,
    SEASON_LEAGUE_STORAGE_END = 0x60013000u,
    SEASON_LEAGUE_ENTRY_SIZE = 0x48u,
    SEASON_LEAGUE_ENTRY_COUNT = 35,
    /* Match the nation import scan (staff_reserve.c), plus the eight native
     * world and continental rows. The native order and fixture indexes
     * still have a tested active limit below the reserved storage. */
    SEASON_LEAGUE_ENTRY_CAPACITY = 1024 + 8,
    SEASON_LEAGUE_ACTIVE_CAPACITY = 108
};

_Static_assert(SEASON_LEAGUE_ACTIVE_CAPACITY <= 128, "native sort and signed fixture indexes");

_Static_assert(SEASON_LEAGUE_ENTRY_BASE + SEASON_LEAGUE_ENTRY_CAPACITY *
               SEASON_LEAGUE_ENTRY_SIZE <= SEASON_LEAGUE_STORAGE_END,
               "league entries must fit in reserved runtime memory");

uint32_t rt_league_entry_count(void);
uint32_t rt_league_entry_capacity(void);
uint32_t rt_league_table_dwords(void);
uint32_t rt_league_entries_end(void);
uint32_t rt_league_start_season_frame_extra(void);

static inline uint32_t season_league_entry_address(unsigned index)
{
    return SEASON_LEAGUE_ENTRY_BASE + index * SEASON_LEAGUE_ENTRY_SIZE;
}

#endif
