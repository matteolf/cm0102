/* Native ABI: CONTRACT_MANAGER::add_contract_offer, thiscall, seven args.
 * Terms retain all native wages/clauses; only youth-only dates are constrained. */
#include "win.h"
#include "club_organization.h"
void o_004cc490(void);
RT_WRAP(004cc490, academy_contract_offer_dates)
{
 if(!academy_contract_offer(rt_arg(0))){rt_ret_stdcall(UINT32_MAX,7);return;}
 o_004cc490();
}

#include "youth_club_screen.h"
#include "club_teams_ui.h"
int youth_club_is_opening(uint32_t club);
void o_00453d60(void);
RT_WRAP(00453d60, academy_open_youth_club)
{
 uint32_t club=rt_arg(0);
 if(club_youth_only(club)&&!youth_club_is_opening(club)){
  youth_club_open(club,CLUB_JUNIORES);if(!rt_unwinding)rt_ret_cdecl(0);return;
 }
 o_00453d60();
}
