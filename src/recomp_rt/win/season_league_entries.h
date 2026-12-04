#ifndef RECOMP_SEASON_LEAGUE_ENTRIES_H
#define RECOMP_SEASON_LEAGUE_ENTRIES_H

#include <stdint.h>

/* Native league entry layout. The first eight entries serve other competition
 * creators. Domestic entries start at eight and are also used by the setup UI. */
enum {
    SEASON_LEAGUE_ENTRY_BASE = 0x60000080u,
    SEASON_LEAGUE_ORDER_BASE = 0x60013000u,
    SEASON_LEAGUE_STORAGE_END = SEASON_LEAGUE_ORDER_BASE + 256,
    SEASON_LEAGUE_ENTRY_SIZE = 0x48u,
    SEASON_LEAGUE_ENTRY_COUNT = 35,
    SEASON_LEAGUE_ENTRY_ITALY = 21,
    /* Match the nation import scan (staff_reserve.c), plus the eight native
     * world and continental rows. */
    SEASON_LEAGUE_ENTRY_CAPACITY = 1024 + 8,
    SEASON_LEAGUE_ACTIVE_CAPACITY = 235
};

_Static_assert(SEASON_LEAGUE_ACTIVE_CAPACITY < UINT8_MAX, "0xff is reserved in the native fixture index");

_Static_assert(SEASON_LEAGUE_ENTRY_BASE + SEASON_LEAGUE_ENTRY_CAPACITY *
               SEASON_LEAGUE_ENTRY_SIZE <= SEASON_LEAGUE_ORDER_BASE,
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
