#ifndef BOSMAN_YOUTH_SETTINGS_H
#define BOSMAN_YOUTH_SETTINGS_H
#include "club_teams.h"
#include "options.h"
#include "club_organization.h"
/* Keep the original first/reserve banks available independently of Under
 * settings. Check again on input: widgets may predate an option change. */
static inline int youth_category_enabled(unsigned team)
{
 int count=options_enum(OPT_YOUTH_TEAMS);
 return team<CLUB_U20 || (team<CLUB_JUNIORES && count>0 && team-CLUB_U20<(unsigned)count);
}
static inline int youth_category_enabled_for(uint32_t club,unsigned team)
{return club_youth_only(club)?academy_team_enabled(club,team):youth_category_enabled(team);}
#endif
