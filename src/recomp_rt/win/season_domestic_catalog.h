#ifndef RECOMP_SEASON_DOMESTIC_CATALOG_H
#define RECOMP_SEASON_DOMESTIC_CATALOG_H

#include "season_domestic.h"

typedef struct {
    const char *nation, *code, *legacy_code, *name;
    const char *clubs[12];
} SeasonDomesticLeague;

const SeasonDomesticLeague *season_africa_leagues(size_t *count);
const SeasonDomesticLeague *season_asia_leagues(size_t *count);
void season_register_domestic_leagues(const SeasonDomesticLeague *catalog, size_t count);

#endif
