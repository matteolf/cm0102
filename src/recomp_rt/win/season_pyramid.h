#ifndef RECOMP_SEASON_PYRAMID_H
#define RECOMP_SEASON_PYRAMID_H

#include <stddef.h>
#include <stdint.h>

/* A prepared regional group's national entry, or -1 for other records. */
int season_pyramid_group_entry(uint32_t record);

/* Number of feeder groups, and whether this group sends clubs up. */
int season_pyramid_places(uint32_t record, int *promotion);
int season_pyramid_reserve(uint32_t club);

/* Call once from a national promotion chain before regional or national tables
 * reset. The anchor is that chain's league object for the season just ended. */
void season_pyramid_exchange(int entry, uint32_t anchor);

typedef struct {
    uint32_t league;
    const char *const *feeders;
    size_t count;
    /* Optional club pointers selected by the feeder competitions. A null
     * array selects each feeder's first-place club. */
    const uint32_t *qualifiers;
} SeasonPyramidNationalGroup;

/* Exchange one qualified club per feeder for one club marked relegated in
 * the national group. All groups must have final results and matching counts.
 * Returns 0 before making any moves if the national fallback is needed.
 * An optional relegation callback can preserve national bookkeeping. */
int season_pyramid_exchange_qualified(int entry, uint32_t anchor,
                                     const SeasonPyramidNationalGroup *groups, size_t count,
                                     void (*relegate)(uint32_t anchor, uint32_t club, uint32_t record));

#endif
