/* Extend the ORIGINAL manager drop-down immediately after its reserves item.
 * The new entries use its native widget arguments, colours, popup and club.
 * No fake club records or national-team slots are created. */
#include "win.h"
#include "club_teams.h"
#include "club_teams_ui.h"
#include "scout_assignments.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include "ui_strings.h"
extern const uint32_t rt_site_manager_reserves_item;
extern const uint32_t rt_site_manager_first_item;
#define UNDER_ID 0x7d90u
#define COACH_ID 0x7d96u
#define SCOUT_ID 0x7d98u
static uint32_t item_args[18],item_display;
static uint32_t squad_labels[2][2];
int manager_teams_widget_before(void)
{
    uint32_t ret=rd32(g_mem,cpu.esp);
    if(ret!=rt_site_manager_reserves_item && ret!=rt_site_manager_first_item)return 0;
    unsigned team=ret==rt_site_manager_first_item?CLUB_FIRST:CLUB_RESERVES,language=rd32(g_mem,0x9eb2dcu)==4;
    if(!squad_labels[language][team])squad_labels[language][team]=rt_alloc_str(ui_squad_name(team));
    wr32(g_mem,cpu.esp+4+13*4,squad_labels[language][team]);
    if(team==CLUB_FIRST)return 0;
    for(unsigned i=0;i<18;i++)item_args[i]=rt_arg(i);
    item_display=cpu.ecx;
    return 1;
}
void manager_teams_widget_after(void)
{
    if(rt_unwinding)return;
    uint32_t club=item_args[16];
    if(!club)return;
    /* Nested widget creation overwrites no saved source arguments: the hook
     * matches one exact original return address, never its own callbacks. */
    Cpu saved=cpu;uint32_t args[18];memcpy(args,item_args,sizeof args);
    if(youth_club_playable(club))for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++)if(youth_category_enabled_for(club,t)){
        args[13]=rt_alloc_str(club_team_name(t));args[15]=UNDER_ID+t;args[16]=club;
        cpu.ecx=item_display;rt_callback(0x55f990u,18,args);rt_free(args[13]);
        if(rt_unwinding)return;
    }
    args[13]=rt_alloc_str(ui_text("Coach assignments","Assegnazioni preparatori"));args[15]=COACH_ID;args[16]=club;
    cpu.ecx=item_display;rt_callback(0x55f990u,18,args);rt_free(args[13]);
    if(rt_unwinding)return;
    args[13]=rt_alloc_str(ui_text("Scout assignments","Assegnazioni osservatori"));args[15]=SCOUT_ID;args[16]=club;
    cpu.ecx=item_display;rt_callback(0x55f990u,18,args);rt_free(args[13]);
    if(!rt_unwinding)cpu=saved;
}
int manager_teams_input(uint32_t widget)
{
    uint32_t id=rd16(g_mem,widget),club=rd32(g_mem,widget+0x40);
    if(id!=SCOUT_ID && id!=COACH_ID && !(id>=UNDER_ID+CLUB_U20 && id<UNDER_ID+CLUB_TEAMS))return 0;
    if(!club)return 1;
    Cpu saved=cpu;uint32_t own[]={club,0,1};
    uint32_t managed=rt_callback(0x600c90u,3,own);if(rt_unwinding)return 1;cpu=saved;
    if(!managed)return 1;
    if(id==COACH_ID)coach_assignments_open(club);
    else if(id==SCOUT_ID)scout_assignments_open(club);
    else if(youth_category_enabled_for(club,id-UNDER_ID) && youth_club_playable(club))club_teams_open_category(club,id-UNDER_ID);
    return 1;
}
