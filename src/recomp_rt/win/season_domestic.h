#ifndef RECOMP_SEASON_DOMESTIC_H
#define RECOMP_SEASON_DOMESTIC_H

#include <stddef.h>
#include <stdint.h>

#include "season_uefa_league.h"

enum { SEASON_DOMESTIC_MAX_CLUBS = 24, SEASON_DOMESTIC_MAX_DAYS = 48,
       SEASON_DOMESTIC_SUMMER_ROLLOVER = 170 };

/* Resolve clubs already assigned to the competition by the database.
 * Returns zero if the division cannot fill a supported fixture table. */
size_t season_domestic_clubs(uint32_t competition, uint32_t nation,
                            uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS]);

/* Build the native round table for an explicitly supplied local calendar. */
uint32_t season_domestic_schedule(unsigned year, unsigned clubs, unsigned meetings,
                                  const SeasonLeagueDay *dates, size_t date_count, int weekday);

/* The registration lives for the loaded database. Supply the same calendar
 * provider on a fresh creation and when reconstructing the object on load. */
typedef size_t (*SeasonDomesticDates)(unsigned year, SeasonLeagueDay *dates, size_t capacity);
uint32_t season_domestic_make(uint32_t record, uint32_t nation, unsigned year,
                              unsigned meetings, int weekday, SeasonDomesticDates calendar);
void season_domestic_reset(void);

/* Install the nation in the next free selector row. Dates are the native
 * calendar fields (zero-based month, -1 weekday for an exact date). */
typedef struct {
    uint32_t nation, record;
    unsigned year, meetings, region;
    int weekday;
    SeasonLeagueDay start, end;
    unsigned update_day;
    SeasonDomesticDates calendar;
} SeasonDomesticEntry;

/* August–May double round robin for leagues without source matchdays. */
size_t season_domestic_italian_calendar(unsigned year, unsigned clubs, SeasonLeagueDay *days, size_t room);
int season_domestic_register(const SeasonDomesticEntry *definition);
void season_domestic_clear_entries(void);
unsigned season_domestic_setup_region(unsigned index);

unsigned rt_domestic_club_count(uint32_t league, unsigned original);
unsigned rt_domestic_meetings(uint32_t league);

#endif
