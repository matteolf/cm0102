/* Only new-game file loads capture database values, before the ID/staff
 * passes. Restore at the end of creation, never during normal development
 * or a saved-game load. Later intake rows have no entry in this snapshot. */
#include "../rt.h"
#include "options.h"
#include "starting_players.h"
#include <stdlib.h>
static uint8_t *players, *people;
static uint32_t player_count, staff_count;
void starting_players_reset(void)
{
    free(players); free(people); players=people=NULL;
    player_count=staff_count=0;
}
void starting_players_capture(void)
{
    starting_players_reset();
    if(!options_bool(OPT_PRESERVE_STARTING_PLAYERS))return;
    /* index.dat counts exclude the reserve slots and human managers. */
    for(unsigned i=0;i<22;i++) {
        uint32_t at=0xae1a80u+i*0x43u;
        uint32_t table=rd32(g_mem,at+0x33), n=rd32(g_mem,at+0x37);
        if(table==10)player_count+=n;
        if(table==6)staff_count+=n;
    }
    uint32_t pb=rd32(g_mem,0xae23c4u), sb=rd32(g_mem,0xae23bcu);
    if(player_count>rd32(g_mem,0xae236cu) || staff_count>rd32(g_mem,0xae2364u) ||
       (uint64_t)pb+(uint64_t)player_count*70>UINT32_MAX ||
       (uint64_t)sb+(uint64_t)staff_count*110>UINT32_MAX ||
       (player_count&&!pb) || (staff_count&&!sb))rt_fatal("starting players: invalid database tables");
    players=malloc((size_t)player_count*70+1);
    people=malloc((size_t)staff_count*14+1);
    if(!players || !people)rt_fatal("starting players: cannot preserve database values");
    memcpy(players,g_mem+pb,(size_t)player_count*70);
    for(uint32_t i=0;i<staff_count;i++) {
        uint8_t *p=people+i*14; uint32_t s=sb+i*110;
        memcpy(p,g_mem+s,4); /* identity check, retained through ID resolution */
        memcpy(p+4,g_mem+s+0x22,2); /* international caps/goals */
        memcpy(p+6,g_mem+s+0x56,8); /* personality attributes */
    }
}
/* Once CM has filled unknown values and converted skills to its CA-relative
 * representation, freeze THAT state. Restoring file bytes after this point
 * corrupts relative abilities and puts the unresolved zeros back. */
void starting_players_initialized(void)
{
    if(!players || !people || !options_bool(OPT_PRESERVE_STARTING_PLAYERS))return;
    uint32_t pb=rd32(g_mem,0xae23c4u),sb=rd32(g_mem,0xae23bcu);
    uint32_t pn=rd32(g_mem,0xae236cu),sn=rd32(g_mem,0xae2364u);
    for(uint32_t i=0;pb && i<player_count && i<pn;i++) {
        uint32_t p=pb+i*70;
        if(!memcmp(players+i*70,g_mem+p,4))memcpy(players+i*70+4,g_mem+p+4,66);
    }
    for(uint32_t i=0;sb && i<staff_count && i<sn;i++) {
        uint8_t *p=people+i*14;uint32_t s=sb+i*110;
        if(!memcmp(p,g_mem+s,4) && rd32(g_mem,s+0x61)) {
            memcpy(p+4,g_mem+s+0x22,2);memcpy(p+6,g_mem+s+0x56,8);
        }
    }
}
void starting_players_restore(void)
{
    if(!players || !people || !options_bool(OPT_PRESERVE_STARTING_PLAYERS))return;
    uint32_t pb=rd32(g_mem,0xae23c4u), sb=rd32(g_mem,0xae23bcu);
    uint32_t pn=rd32(g_mem,0xae236cu), sn=rd32(g_mem,0xae2364u);
    for(uint32_t i=0;pb && i<player_count && i<pn;i++) {
        uint32_t p=pb+i*70;
        if(!memcmp(players+i*70,g_mem+p,4))memcpy(g_mem+p+4,players+i*70+4,66);
    }
    for(uint32_t i=0;sb && i<staff_count && i<sn;i++) {
        uint8_t *p=people+i*14; uint32_t s=sb+i*110;
        if(!memcmp(p,g_mem+s,4) && rd32(g_mem,s+0x61)) {
            memcpy(g_mem+s+0x22,p+4,2); memcpy(g_mem+s+0x56,p+6,8);
        }
    }
}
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
