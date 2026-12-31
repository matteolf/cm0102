/* The original selection setter is thiscall (club, slot, staff, team), ret16.
 * Promote the requested member into the classic match working set; selection
 * validation and storage stay in the original function. Promotion only changes
 * ordering: it cannot add a foreign staff member or lose a roster member. */
#include "../rt.h"
#include "roster_slots.h"
#include "youth_runtime.h"
#include "player_visibility.h"

void o_00896a90(void);
RT_WRAP(00896a90, roster_selection_set)
{
    uint32_t club = rt_arg(0), slot = rt_arg(1), staff = rt_arg(2);
    if (staff && !player_is_visible(staff)) { rt_ret_stdcall(0, 4); return; }
    if(youth_selection_set_hook())return;
    if(staff&&!player_senior_eligible(staff)){rt_ret_stdcall(0,4);return;}
    if (slot < 20 && staff) rt_club_roster_promote(club, staff);
    o_00896a90();
}
