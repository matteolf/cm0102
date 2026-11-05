/* The original selection setter is thiscall (club, slot, staff, team), ret16.
 * Promote the requested member into the classic match working set; selection
 * validation and storage stay in the original function. Promotion only changes
 * ordering: it cannot add a foreign staff member or lose a roster member. */
#include "../rt.h"
#include "roster_slots.h"
#include "youth_runtime.h"

void o_00896a90(void);
RT_WRAP(00896a90, roster_selection_set)
{
    if(youth_selection_set_hook())return;
    uint32_t club = rt_arg(0), slot = rt_arg(1), staff = rt_arg(2);
    if (slot < 20 && staff) rt_club_roster_promote(club, staff);
    o_00896a90();
}
