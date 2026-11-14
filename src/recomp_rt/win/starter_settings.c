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

uint32_t rt_nick_option(uint32_t feature)
{
    static const OptionId ids[] = {
#define NICK_OPTION(symbol, key, label, choices) OPT_NICK_##symbol,
#include "nicks_options.inc"
#undef NICK_OPTION
    };
    return feature < sizeof ids / sizeof *ids ? (uint32_t)options_enum(ids[feature]) : 0;
}
uint32_t rt_nick_speed(void)
{
    static const uint32_t speeds[] = {10000,20000,5000,2500,1250,500,50,1};
    unsigned n = (unsigned)options_enum(OPT_NICK_SPEED);
    return speeds[n < sizeof speeds / sizeof *speeds ? n : 0];
}
