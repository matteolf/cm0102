/* During save_database 0x52dad0 the original changes live database pointers
 * into file IDs in place (staff +39 at 0x52e4c5..0x52e4d4), writes the files,
 * then resolves the pointers again with 0x5315a0. Keep the fixed club cache
 * visible for that entire interval; rebuilding from IDs would be invalid.
 * Original calls remain exactly once, with the same CPU result. */
#include "../rt.h"
#include "historical_capacity.h"
#include "historical_attributes.h"

void rt_club_roster_freeze(int begin);
void o_0052dad0(void);

RT_WRAP(0052dad0, roster_database_save)
{
    rt_attribute_audit("before-database-save");
    if(!rt_unwinding)historical_capacity_detach_unused();
    rt_club_roster_freeze(1);
    o_0052dad0();
    /* Pair the nesting depth on every normal C return, including the runtime's
     * unwind return path. Do not rebuild here: a failed/unwound save may not
     * yet have resolved all of its guest fields. */
    rt_club_roster_freeze(0);
    if(!rt_unwinding)rt_attribute_audit("after-database-save");
}
