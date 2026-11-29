#ifndef RECOMP_SEASON_DOMESTIC_CATALOG_H
#define RECOMP_SEASON_DOMESTIC_CATALOG_H

#include "season_domestic.h"

typedef struct {
    const char *nation, *code, *legacy_code, *name;
    const char *clubs[12];
} SeasonDomesticLeague;

enum {
    SEASON_UPDATE_AFRICA = 1u,
    SEASON_UPDATE_OCEANIA = 2u,
    SEASON_UPDATE_ASIA = 4u,
    SEASON_UPDATE_EUROPE = 8u,
    SEASON_UPDATE_SOUTH_AMERICA = 16u,
    SEASON_UPDATE_NORTH_AMERICA = 32u,
    SEASON_UPDATE_CUP_FORMATS = 64u
};
typedef struct {
    unsigned update;
    const char *region, *template_nation, *template_code;
    const SeasonDomesticLeague *leagues;
    size_t count;
} SeasonDomesticCatalog;

unsigned season_installed_updates(void);
SeasonDomesticCatalog season_domestic_catalog(unsigned index);
enum { SEASON_DOMESTIC_CATALOG_COUNT = 6 };

const SeasonDomesticLeague *season_africa_leagues(size_t *count);
void season_register_domestic_leagues(const SeasonDomesticCatalog *catalog);

#endif
