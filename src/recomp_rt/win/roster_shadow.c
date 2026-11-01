/* Read-only shadow of database_join_club 0x53bd10 and database_leave_club
 * 0x53c190. Both are cdecl. The original always runs exactly once; its CPU
 * result and guest memory are untouched. This is NOT unlimited squad support.
 * tools/recomp/roster_sites.py verifies the entry bytes and relevant layouts. */
#include "../rt.h"
#include "../roster_game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Roster shadow;

uint32_t rt_roster_shadow_owner(uint32_t staff_id)
{
    return roster_owner(&shadow, staff_id);
}

static void refresh(void)
{
    const char *on = getenv("RECOMP_ROSTER_SHADOW");
    if (!on || strcmp(on, "1") || rt_unwinding) return;
    /* rt.c maps the full 32-bit address space. Import reads only the bounded
     * database tables, builds a temporary map and commits it on success. A
     * fresh import also prevents stale IDs after loading another game. */
    RosterResult r = roster_import_game(&shadow, g_mem, UINT64_C(0x100000000));
    if (r != ROSTER_OK)
        fprintf(stderr, "recomp: roster shadow import failed (%d); game state unchanged\n", (int)r);
}

void o_0053bd10(void);
void o_0053c190(void);

RT_WRAP(0053bd10, roster_shadow_join)
{
    o_0053bd10();
    refresh();
}

RT_WRAP(0053c190, roster_shadow_leave)
{
    o_0053c190();
    refresh();
}
