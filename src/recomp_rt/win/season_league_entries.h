#ifndef RECOMP_SEASON_LEAGUE_ENTRIES_H
#define RECOMP_SEASON_LEAGUE_ENTRIES_H

#include <stdint.h>

/* Native league entry layout. The first eight entries serve other competition
 * creators. Domestic entries start at eight and are also used by the setup UI. */
enum {
    SEASON_LEAGUE_ENTRY_BASE = 0xb63d60u,
    SEASON_LEAGUE_ENTRY_SIZE = 0x48u,
    SEASON_LEAGUE_ENTRY_COUNT = 35
};

static inline uint32_t season_league_entry_address(unsigned index)
{
    return SEASON_LEAGUE_ENTRY_BASE + index * SEASON_LEAGUE_ENTRY_SIZE;
}

#endif
