#ifndef RECOMP_SEASON_OCEANIA_H
#define RECOMP_SEASON_OCEANIA_H

#include "season_domestic.h"

typedef struct {
    const char *nation, *code, *name, *short_name, *key;
    unsigned edition, meetings;
    SeasonDomesticDates calendar;
    const char *clubs[SEASON_DOMESTIC_MAX_CLUBS];
} SeasonOceaniaLeague;

const SeasonOceaniaLeague *season_oceania_leagues(size_t *count);
int season_oceania_uses_edition(const SeasonOceaniaLeague *league, unsigned year);
const char *season_oceania_file(const char *name);
const char *season_oceania_alternate_code(const char *code);

#endif
