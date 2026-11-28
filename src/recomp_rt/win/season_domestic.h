#ifndef RECOMP_SEASON_DOMESTIC_H
#define RECOMP_SEASON_DOMESTIC_H

#include <stddef.h>
#include <stdint.h>

#include "season_uefa_league.h"

enum { SEASON_DOMESTIC_MAX_CLUBS = 24, SEASON_DOMESTIC_MAX_DAYS = 48 };

/* Resolve clubs already assigned to the competition by the database.
 * Returns zero if the division cannot fill a supported fixture table. */
size_t season_domestic_clubs(uint32_t competition, uint32_t nation,
                            uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS]);

/* Build the native round table for an explicitly supplied local calendar. */
uint32_t season_domestic_schedule(unsigned year, unsigned clubs, unsigned meetings,
                                  const SeasonLeagueDay *dates, size_t date_count, int weekday);

#endif
