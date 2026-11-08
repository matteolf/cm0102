/* Staff profile opener 0x8702a0: cdecl, argument 0 is the staff pointer.
 * Inspected 0x8702a8..0x87031c (argument), 0x8703dc..0x87040b (screen push).
 * Reject before pushing a screen so stale links/shortlists cannot reveal a child. */
#include "player_visibility.h"

void o_008702a0(void);
RT_WRAP(008702a0, age_limited_staff_profile)
{
    uint32_t staff = rt_arg(0);
    if (staff && !person_is_searchable(staff)) { rt_ret_cdecl(0); return; }
    o_008702a0();
}
