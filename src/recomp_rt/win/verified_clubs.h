#ifndef GOLD_VERIFIED_CLUBS_H
#define GOLD_VERIFIED_CLUBS_H
#include <string.h>

typedef struct {
    const char *key, *name, *city, *ground, *secondary_ground;
    unsigned founding_year;
} VerifiedClub;

enum { VERIFIED_CHIESINA, VERIFIED_PONTE, VERIFIED_CLUBS };
static const VerifiedClub verified_clubs[VERIFIED_CLUBS] = {
    {"chiesinauzzanese", "Chiesina Uzzanese", "Chiesina Uzzanese", "Bramalegno", NULL, 1963},
    {"ponte2000", "Ponte 2000", "Ponte Buggianese", "Stadio Pertini", "Stadio Banditori", 2000},
};

static inline const VerifiedClub *verified_club_by_key(const char *key)
{
    for (unsigned i = 0; i < VERIFIED_CLUBS; ++i)
        if (!strcmp(key, verified_clubs[i].key)) return verified_clubs + i;
    return NULL;
}
#endif
