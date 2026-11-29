#ifndef RECOMP_SEASON_AFRICA_H
#define RECOMP_SEASON_AFRICA_H

#include "season_domestic.h"

typedef struct {
    const char *nation, *code, *legacy_code, *name;
    const char *clubs[12];
} SeasonAfricaLeague;

const SeasonAfricaLeague *season_africa_leagues(size_t *count);
void rt_register_africa_leagues(void);

#endif
