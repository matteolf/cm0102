/* The original real-player loader must finish roles and unknown attributes.
 * Never restore raw file rows over its initialized/compacted runtime records.
 * These legacy entry points remain inert for source compatibility. The real-only
 * option still guards fictional name/attribute shuffling and fictional intake. */
#include "../rt.h"
#include "options.h"
#include "starting_players.h"
#include "startup_log.h"
void starting_players_reset(void) {}
void starting_players_capture(void) {}
void starting_players_restore(void) {}

/* Database player initialisation, original 0x535a80: cdecl (current-date pointer, pushed at 0x82888f).
 * Always run the original, independently of the real-only intake option. */
void o_00535a80(void);
RT_WRAP(00535a80, original_database_player_initialization)
{
    STARTUP_PHASE("original player roles and attribute initialization", o_00535a80());
}

/* These two routines are the OPTIONAL fake-player path, not the real-player
 * initializer. Preserve the existing real-only preference for that path. */
void o_00532e00(void);
RT_WRAP(00532e00, preserve_real_player_names)
{
    if(options_bool(OPT_PRESERVE_STARTING_PLAYERS)){rt_ret_cdecl(0);return;}
    o_00532e00();
}
void o_00533710(void);
RT_WRAP(00533710, preserve_database_player_attributes)
{
    if(options_bool(OPT_PRESERVE_STARTING_PLAYERS)){rt_ret_cdecl(0);return;}
    o_00533710();
}
