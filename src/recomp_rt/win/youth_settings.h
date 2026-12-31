#ifndef BOSMAN_YOUTH_SETTINGS_H
#define BOSMAN_YOUTH_SETTINGS_H
#include "club_teams.h"
#include "options.h"
#include "club_organization.h"
#include "player_visibility.h"
/* Keep the original first/reserve banks available independently of Under
 * settings. Check again on input: widgets may predate an option change. */
static inline int youth_category_enabled(unsigned team)
{
 int count=options_enum(OPT_YOUTH_TEAMS);
 return team<CLUB_U20 || (team<CLUB_JUNIORES && count>0 && team-CLUB_U20<(unsigned)count);
}
/* Keep squad browsing separate from participation in playable leagues. */
static inline int club_has_locked_youth(uint32_t club)
{
 if(!club)return 0;
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 if(!base)return 0;
 for(uint32_t i=0;i<n;i++){
  uint32_t p=base+i*110u;
  if(rd32(g_mem,p+0x39)==club&&player_academy_locked(p))return 1;
 }
 return 0;
}
static inline int youth_category_enabled_for(uint32_t club,unsigned team)
{
 if(club_youth_only(club))return academy_team_enabled(club,team);
 if(youth_category_enabled(team))return 1;
 return team==CLUB_U20&&club_has_locked_youth(club);
}
int youth_club_playable(unsigned club);
static inline int youth_club_accessible(uint32_t club)
{return club_youth_only(club)||youth_club_playable(club)||club_has_locked_youth(club);}
#endif
