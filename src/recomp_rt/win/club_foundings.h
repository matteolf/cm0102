#ifndef GOLD_CLUB_FOUNDINGS_H
#define GOLD_CLUB_FOUNDINGS_H

#include <stdlib.h>
#include "club_aliases.h"
#include "verified_clubs.h"

/* In an unaffiliated row the last-division position is unused (normally
 * 255). Reserve 254 for a future founding so extinct clubs stay extinct.
 * The native serializer retains this byte and handles the null nation. */
enum { CLUB_FOUNDING_PENDING = 254, CLUB_DISSOLVED = 253, CLUB_LAST_POSITION = 0x5f };

typedef struct {
    const char *name, *nation_code;
    unsigned date, end;
} ClubFounding;

static const ClubFounding sourced_club_foundings[] = {
#include "../../../packaging/club-organizations/foundings.inc"
};
#define SOURCED_CLUB_FOUNDINGS (sizeof sourced_club_foundings / sizeof *sourced_club_foundings)

static inline ClubFounding club_founding(const char *name,const char *nation_code)
{
    size_t lo=0,hi=SOURCED_CLUB_FOUNDINGS;
    while(lo<hi){
        size_t mid=lo+(hi-lo)/2;
        if(strcmp(sourced_club_foundings[mid].name,name)<0)lo=mid+1;else hi=mid;
    }
    char key[52];
    gold_club_parent_key(name,key);
    const VerifiedClub *verified=verified_club_by_key(key);
    if(verified&&(!nation_code||!strncmp(nation_code,"ITA",3)))
        return (ClubFounding){verified->name,"ITA",verified->founding_year*10000u+701u,0};
    if(lo==SOURCED_CLUB_FOUNDINGS||strcmp(sourced_club_foundings[lo].name,name))return (ClubFounding){0};
    if(!nation_code){
        if(lo+1<SOURCED_CLUB_FOUNDINGS&&!strcmp(sourced_club_foundings[lo+1].name,name))return (ClubFounding){0};
        return sourced_club_foundings[lo];
    }
    while(lo<SOURCED_CLUB_FOUNDINGS&&!strcmp(sourced_club_foundings[lo].name,name)){
        if(!strncmp(nation_code,sourced_club_foundings[lo].nation_code,3))return sourced_club_foundings[lo];
        lo++;
    }
    return (ClubFounding){0};
}

/* A year-only closure preserves the recorded year and becomes effective
 * after that calendar year, avoiding an invented last day of activity. */
static inline unsigned club_dissolution_boundary(unsigned end)
{
    if(!end)return 0;
    return end<10000u?(end+1u)*10000u+101u:end;
}

static inline int club_founding_day(unsigned date)
{
    static const int offset[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    unsigned year = date / 10000u, month = date / 100u % 100u;
    int leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return offset[month - 1] + (int)(date % 100u) - 1 + (month > 2 && leap);
}

static inline int club_foundings_due(int year, int day)
{
    for (unsigned i = 0; i < VERIFIED_CLUBS; ++i)
        if ((unsigned)year == verified_clubs[i].founding_year &&
            day == club_founding_day((unsigned)year * 10000u + 701u)) return 1;
    for (size_t i = 0; i < SOURCED_CLUB_FOUNDINGS; ++i) {
        unsigned date = sourced_club_foundings[i].date;
        if ((unsigned)year == date / 10000u && day == club_founding_day(date)) return 1;
    }
    return 0;
}
#endif
