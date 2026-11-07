#ifndef BOSMAN_YOUTH_SETTINGS_H
#define BOSMAN_YOUTH_SETTINGS_H
#include "club_teams.h"
#include "options.h"
/* Keep the original first/reserve banks available independently of Under
 * settings. Check again on input: widgets may predate an option change. */
static inline int youth_category_enabled(unsigned team)
{
 int count=options_enum(OPT_YOUTH_TEAMS);
 return team<CLUB_U20 || (team<CLUB_TEAMS && count>0 && team-CLUB_U20<(unsigned)count);
}
#endif
