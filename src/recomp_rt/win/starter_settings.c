/* Runtime switches for the checked instructions in tools/recomp/starter.py.
 * IDs are local to that module, never persisted as enum numbers. */
#include "../rt.h"
#include "options.h"

uint32_t rt_starter_option(uint32_t feature)
{
    static const OptionId ids[] = {OPT_STARTER_HIDE_BIDS, OPT_STARTER_NO_UNPROTECTED,
                                  OPT_STARTER_LOAD_ALL, OPT_STARTER_NO_WORK_PERMITS,
                                  OPT_STARTER_JANUARY_EUROPE, OPT_STARTER_SEASON_TICKETS,
                                  OPT_STARTER_YOUTH_OFFERS,OPT_STARTER_MANAGE_ANY_TEAM,OPT_STARTER_FIVE_SUBS};
    return feature < sizeof ids / sizeof *ids && options_bool(ids[feature]);
}
