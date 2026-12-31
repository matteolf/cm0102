/* Staff profile opener 0x8702a0: cdecl, argument 0 is the staff pointer.
 * Inspected 0x8702a8..0x87031c (argument), 0x8703dc..0x87040b (screen push).
 * Reject before pushing a screen so stale links/shortlists cannot reveal a child. */
#include "player_visibility.h"

void o_008702a0(void);
RT_WRAP(008702a0, age_limited_staff_profile)
{
    uint32_t staff = rt_arg(0);
    if (staff && !player_is_visible(staff)) { rt_ret_cdecl(0); return; }
    o_008702a0();
}


/* Native senior/AI fixture eligibility. Reason 9 is the original unavailable
 * player result. Youth fixture calls run with their own squad context. */
void o_008cf5e0(void);
RT_WRAP(008cf5e0, academy_match_eligibility)
{
    uint32_t staff=rt_arg(0);
    if(staff&&player_academy_locked(staff)){
        uint32_t club=rd32(g_mem,staff+0x39);
        unsigned team=club?club_team_context(rd32(g_mem,club)):0;
        if(team<CLUB_U20||player_squad_matches(club,staff,team)!=1){
            rt_ret_stdcall(9,2);return;
        }
    }
    o_008cf5e0();
}
