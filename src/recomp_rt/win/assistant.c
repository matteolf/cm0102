/* The Assistant drop-down of the squad screen (#12). Research:
 * docs/research/2026-10-15-squad-dropdown-inventory.md (the button and the drop-down) and
 * docs/research/2026-10-15-assistant-pick-inventory.md (the picker).
 *
 * On the squad tab of the player's own club (0x454900, node slot 4 = 1), the Clear Squad button
 * becomes an Assistant button with a drop-down in the style of Filter: Pick best team, Pick most
 * match-fit team, Pick under-21 team and Clear squad. The last item is the original button: same id
 * 0x25 and data, so the original handler clears the team and keeps the undo copy, and the item reads
 * "Undo clear" when the original button read "Undo Clear". The Penalty Takers view keeps its button.
 *
 * The three pick items call picker_pick (below) and then return -0xb, as the original handlers do, so
 * the screen loop builds the screen again with the new selection.
 *
 * With squad_views = on, the drop-down ends with Team views, which opens the Team views screen
 * (views.c). Another club's squad screen has no Clear Squad button (0x600c90 at 0x458a37), so it gets
 * an Assistant button with Team views only, in the same cell. */
#include "win.h"
#include "ui_strings.h"
#include "assistant.h"
#include "youth_club_screen.h"
#include "options.h"
#include "club_teams_ui.h"
#include "club_teams.h"
#include "scout_assignments.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include "subteam_preparation.h"

#include <stdio.h>

extern const uint32_t rt_site_squad_clear, rt_site_squad_filter;

#define SCREENS 0xb74450u        /* the screen stack: this of 0x8040a0 and 0x7ff010 */
#define NODE_SLOT 0x7ff010u      /* thiscall (slot): the value of a slot of the current screen node */
#define AREA_CREATE 0x55fba0u    /* thiscall on a Display, 11 args: the popup area, as for Filter */
#define WIDGET_CREATE 0x55f990u  /* thiscall on a Display, 18 args: one item of a popup */
#define DISPLAYS 0xb74c4cu       /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au    /* s16: the player slot that has the turn */
#define WIDGET_ID 0xba966u       /* Display + this + w * 0x18c: the id of widget w */
#define WIDGET_SIZE 0x18cu
#define POPUP_COLOUR 0xae31aau   /* u16 colour globals that the Filter items use (0x458b45, 0x458bb6) */
#define ITEM_HIGHLIGHT 0xaebdecu
#define ITEM_TEXT 0xaebdeau
#define CLEAR_ID 0x25u           /* the Clear Squad button and its handler (0x4680bd) */
#define PICK_ID 0x60u            /* the pick items; the squad tab does not use this id */
#define PENALTY_VIEW 0x800u      /* node slot 7: the Penalty Takers view */
#define REBUILD 0xfffffff5u      /* -0xb: the screen loop builds the screen again (0x7fd3a9) */
#define NEW_SCREEN 0xfffffffcu   /* -4: build the screen on top, after a push (as the start screen menu) */
#define REDISTRIBUTE_YOUTH_KIND 10u
#define VIEWS_KIND 4u            /* the data of the Team views item (views.c) */
#define CELL_BUTTON 0x8040a0u    /* the cell button create, for the Assistant button of another club */
#define BUTTON_COLOUR 0xae317eu  /* u16 colours of the Clear Squad button (0x458ad0) */
#define BUTTON_TEXT 0xae3184u


static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

/* The texts live on the game's heap: the widget create copies them (0x458a96, 0x458ad5). All of them
 * are made at the first use, whatever the options: the game's results depend on the layout of its heap
 * (a save differs after one more block of 11 bytes), so squad_views on and off must make the same blocks. */
static uint32_t text(int i)
{
    static const char *const texts[2][11] = {
        {"Assistant", "Pick best team", "Pick most match-fit team", "Pick under-21 team", "Clear squad",
         "Undo clear", "Team views", "Club teams", "Coach assignments", "Scout assignments", "Redistribute by age"},
        {"Assistente", "Migliore formazione", "Formazione pi\xf9 in forma", "Formazione under 21", "Svuota formazione",
         "Annulla svuotamento", "Viste della squadra", "Squadre del club", "Assegnazioni preparatori", "Assegnazioni osservatori", "Ridistribuisci per et\xe0"},
    };
    static uint32_t at[2][11];
    unsigned language = ui_is_italian();
    if (!at[language][0])
        for (int k = 0; k < 11; k++) at[language][k] = rt_alloc_str(texts[language][k]);
    return at[language][i];
}

static int can_redistribute_youth(uint32_t club)
{
    return club && youth_category_enabled_for(club,CLUB_U20) && youth_club_playable(club);
}

void o_008040a0(void);
void o_004671f0(void);
void foreign_cell_button(void);

/* One item of a popup: an id and its data, as the Filter items (0x458b45, 0x458bb6). */
static void popup_item(uint32_t popup, uint32_t t, uint32_t id, uint32_t data)
{
    uint32_t w[18] = {2, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, ITEM_HIGHLIGHT), 1, 1,
                      rd16(g_mem, ITEM_TEXT), t, 0, id, data, popup};
    call_this(WIDGET_CREATE, display(), 18, w);
}

/* The popup of the button: an area as for Filter. */
static uint32_t popup_of(uint32_t button)
{
    uint32_t a[11] = {0, 0, 0, 0, 0, 0, 0, 0, 0x130, rd16(g_mem, POPUP_COLOUR), button};
    return (uint32_t)(int32_t)(int16_t)call_this(AREA_CREATE, display(), 11, a);
}

/* Capture the original selector popup, not its player count: an empty
 * Under must remain accessible. The checked callsite belongs to 0x481ef0. */
extern const uint32_t rt_site_squad_selector_item;
static int selector_active;
static uint32_t selector_popup;
void club_teams_selector_widget_before(void)
{
    if(selector_active && rd32(g_mem,cpu.esp)==rt_site_squad_selector_item)
        selector_popup=rt_arg(17);
    youth_club_selector_prepare();
}
static uint32_t under_text(unsigned team)
{
    static uint32_t at[2][CLUB_TEAMS];
    unsigned language=ui_is_italian();
    if(!at[language][team])at[language][team]=rt_alloc_str(ui_squad_name(team));
    return at[language][team];
}
static void under_items(uint32_t popup,uint32_t club,int first_already_present)
{
    if(!youth_club_playable(club))return;
    if(youth_club_screen_team(club)&&!club_youth_only(club)){
        if(!first_already_present)popup_item(popup,under_text(CLUB_FIRST),PICK_ID,8);
        popup_item(popup,under_text(CLUB_RESERVES),PICK_ID,9);
    }
    for(unsigned t=CLUB_U20;t<CLUB_TEAMS && !rt_unwinding;t++)
        if(youth_category_enabled_for(club,t))popup_item(popup,under_text(t),PICK_ID,32+t);
}
void o_00481ef0(void);
RT_WRAP(00481ef0, club_under_selector)
{
    uint32_t club=rt_arg(0), enabled=rt_arg(6), colour=rt_arg(1), ink=rt_arg(2);
    int extend=club && enabled && (node_slot(4)==1 || youth_club_screen_team(club)) && youth_club_playable(club);
    selector_popup=UINT32_MAX;selector_active=extend;
    o_00481ef0();selector_active=0;
    if(rt_unwinding || !extend || !options_enum(OPT_YOUTH_TEAMS))return;
    Cpu result=cpu;
    uint32_t popup=selector_popup;
    if(popup==UINT32_MAX) {
        /* The original omits its selector when there are no reserves. */
        uint32_t b[]={105,15,120,35,0x30,colour,0xc,1,ink,0,0,0};
        uint32_t button=call_this(0x804030u,SCREENS,12,b);
        if(rt_unwinding)return;
        popup=popup_of(button);
    }
    under_items(popup,club,selector_popup!=UINT32_MAX);
    if(!rt_unwinding)cpu=result;
}

/* Native non-match Tactics reads the live selection (8ab5e4..8ab5f2).
 * Its formation remains a working copy at +e44; captain is cached at +4a20.
 * See docs/research/2026-11-18-tactics-assistant.md. */
extern const uint32_t rt_site_tactics_assistant_area,rt_site_tactics_assistant_edit;
#define TACTICS_PICK_ID 0x7e60u
#define TACTICS_CLEAR_ID 0x7e61u
static uint32_t tactics_context(void)
{
 uint32_t t=node_slot(0);if(!t||rd32(g_mem,t+4)||(int32_t)rd32(g_mem,t+0x10)>=0||rd32(g_mem,t+0x14)||rd32(g_mem,t+0xe40))return 0;
 uint32_t club=rd32(g_mem,t),a[]={club,0,1};
 return club&&call_this(0x600c90u,0,3,a)?t:0;
}
void assistant_tactics_area_before(void)
{
 if(rd32(g_mem,cpu.esp)!=rt_site_tactics_assistant_area||!tactics_context())return;
 /* Share the player list's x=110..440 span across the three buttons. */
 wr32(g_mem,cpu.esp+4+2*4,440);wr32(g_mem,cpu.esp+4+4*4,3);
}
static void tactics_button(void)
{
 uint32_t t=tactics_context(),args[11];for(unsigned i=0;i<11;i++)args[i]=rt_arg(i);
 o_008040a0();if(!t||rt_unwinding)return;Cpu result=cpu;
 args[1]=2;args[8]=text(0);args[9]=args[10]=0;
 uint32_t button=call_this(CELL_BUTTON,SCREENS,11,args),popup=popup_of(button),club=rd32(g_mem,t),team=rd32(g_mem,t+8);
 for(unsigned i=1;i<=3;i++)popup_item(popup,text(i),TACTICS_PICK_ID,i);
 uint32_t q[]={club,team};uint32_t undo=call_this(0x897250u,rd32(g_mem,0xde1d08u),2,q);
 popup_item(popup,text(undo?5:4),TACTICS_CLEAR_ID,undo!=0);
 if(options_bool(OPT_SQUAD_VIEWS))popup_item(popup,text(6),TACTICS_PICK_ID,4);
 popup_item(popup,text(7),TACTICS_PICK_ID,5);
 if(can_redistribute_youth(club))popup_item(popup,text(10),TACTICS_PICK_ID,REDISTRIBUTE_YOUTH_KIND);
 if(!rt_unwinding)cpu=result;
}
void o_0089f710(void);
RT_WRAP(0089f710,tactics_assistant_input)
{
 int w=(int16_t)rt_arg(0);if(w<0||w>=1200){o_0089f710();return;}
 uint32_t at=display()+WIDGET_ID+(uint32_t)w*WIDGET_SIZE,id=rd16(g_mem,at);
 if(id!=TACTICS_PICK_ID&&id!=TACTICS_CLEAR_ID){o_0089f710();return;}
 uint32_t t=tactics_context();if(!t){o_0089f710();return;}
 uint32_t club=rd32(g_mem,t),team=rd32(g_mem,t+8),kind=rd32(g_mem,at+0x40);int changed=0;
 if(id==TACTICS_CLEAR_ID){uint32_t a[]={club,team,kind!=0,0};call_this(0x896fe0u,rd32(g_mem,0xde1d08u),4,a);changed=1;}
 else if(kind==REDISTRIBUTE_YOUTH_KIND){if(can_redistribute_youth(club))changed=season_records_reassign_youth(club)>0;}
 else if(kind>=1&&kind<=3){uint16_t masks[11];for(unsigned i=0;i<11;i++)masks[i]=rd16(g_mem,t+0xe44+0x12d+2*i);changed=picker_pick_formation(club,team,(int)kind,masks)>0;}
 else {
  if(kind==4)views_open(club,team);else if(kind==5)club_teams_open(club);else if(kind==6)coach_assignments_open(club);else if(kind==7)scout_assignments_open(club);else {o_0089f710();return;}
  if(!rt_unwinding)rt_ret_cdecl(NEW_SCREEN);return;
 }
 if(changed&&!rt_unwinding){uint32_t a[]={club,team};uint32_t captain=call_this(0x8976a0u,rd32(g_mem,0xde1d08u),2,a);if(!rt_unwinding)wr32(g_mem,t+0x4a20,captain);}
 if(!rt_unwinding)rt_ret_cdecl(REBUILD);
}

static int clear_made;  /* the squad list made its Clear Squad button in this build */

/* The cell button create, thiscall on 0xb74450, 11 args: (area, column, row, style, colour, text_flags,
 * font, text_colour, text, id, data); ret 0x2c, the widget index in ax. Two calls change: Clear Squad
 * (0x458ad0) becomes the Assistant button, and before Filter (0x458b10) a squad screen without Clear
 * Squad (another club's) gets an Assistant button with Team views only. */
RT_WRAP(008040a0, cell_button)
{
    foreign_cell_button();      /* the squad list's names (foreign.c) */
    uint32_t site = rd32(g_mem, cpu.esp);
    if(site==rt_site_tactics_assistant_edit){tactics_button();return;}
    if (site == rt_site_squad_filter) {
        int other = !clear_made;
        clear_made = 0;
        text(0);    /* the same heap blocks with squad_views on and off (see text) */
        if (other && !(node_slot(7) & PENALTY_VIEW)) {
            uint32_t b[11] = {rt_arg(0), 0, 0, 0x30, rd16(g_mem, BUTTON_COLOUR), 0xc, 1, rd16(g_mem, BUTTON_TEXT),
                              text(0), 0, 0};
            uint32_t button = (uint32_t)(int32_t)(int16_t)call_this(CELL_BUTTON, SCREENS, 11, b);
            uint32_t popup = popup_of(button);
            if(options_bool(OPT_SQUAD_VIEWS))popup_item(popup,text(6),PICK_ID,VIEWS_KIND);
            popup_item(popup,text(7),PICK_ID,5);
            under_items(popup,node_slot(0),0);
        }
        o_008040a0();
        return;
    }
    if (site != rt_site_squad_clear || rt_arg(9) != CLEAR_ID || (node_slot(7) & PENALTY_VIEW)) {
        if (site == rt_site_squad_clear) clear_made = 1;
        o_008040a0();
        return;
    }
    clear_made = 1;
    uint32_t undo = rt_arg(10);
    wr32(g_mem, cpu.esp + 4 + 4 * 8, text(0));
    wr32(g_mem, cpu.esp + 4 + 4 * 9, 0);         /* id 0: the button only opens its popup (0x560490) */
    o_008040a0();
    uint32_t button = (uint32_t)(int32_t)(int16_t)cpu.eax;
    uint32_t popup = popup_of(button);
    for (int i = 1; i <= 3; i++) popup_item(popup, text(i), PICK_ID, (uint32_t)i);
    popup_item(popup, text(undo ? 5 : 4), CLEAR_ID, undo);
    if (options_bool(OPT_SQUAD_VIEWS)) popup_item(popup, text(6), PICK_ID, VIEWS_KIND);
    popup_item(popup,text(7),PICK_ID,5);
    popup_item(popup,text(8),PICK_ID,6);
    popup_item(popup,text(9),PICK_ID,7);
    uint32_t club=node_slot(0);
    if(can_redistribute_youth(club))popup_item(popup,text(10),PICK_ID,REDISTRIBUTE_YOUTH_KIND);
    under_items(popup,club,0);
    cpu.eax = button;
}

/* The input of the club screens, cdecl (s16 widget). A pick item runs the picker. */
RT_WRAP(004671f0, squad_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w < 0) {
        o_004671f0();
        return;
    }
    uint32_t at = display() + WIDGET_ID + (uint32_t)w * WIDGET_SIZE;
    if ((int16_t)rd32(g_mem, at) != (int16_t)PICK_ID) {
        o_004671f0();
        return;
    }
    int kind = (int)rd32(g_mem, at + 0x40);
    uint32_t club = node_slot(0), team = node_slot(1);
    if(node_slot(4)!=1 && !(youth_club_screen_team(club) &&
       (kind==8||kind==9||(kind>=32+CLUB_U20&&kind<32+CLUB_TEAMS)))){o_004671f0();return;}
    if(kind==8||kind==9){club_teams_open_category(club,kind==8?CLUB_FIRST:CLUB_RESERVES);if(!rt_unwinding)rt_ret_cdecl(NEW_SCREEN);return;}
    if(kind>=32+CLUB_U20 && kind<32+CLUB_TEAMS){
        unsigned group=(unsigned)kind-32;
        if(youth_category_enabled_for(club,group) && youth_club_playable(club)) {
            club_teams_open_category(club,group);if(!rt_unwinding)rt_ret_cdecl(NEW_SCREEN);
        } else rt_ret_cdecl(REBUILD);
        return;
    }
    if(kind==REDISTRIBUTE_YOUTH_KIND){
        if(can_redistribute_youth(club))season_records_reassign_youth(club);
        if(!rt_unwinding)rt_ret_cdecl(REBUILD);
        return;
    }
    if(kind==7){scout_assignments_open(club);if(!rt_unwinding)rt_ret_cdecl(NEW_SCREEN);return;}
    if(kind==6){coach_assignments_open(club);if(!rt_unwinding)rt_ret_cdecl(NEW_SCREEN);return;}
    if(kind==5){club_teams_open(club);rt_ret_cdecl(NEW_SCREEN);return;}
    if (kind == VIEWS_KIND) {
        views_open(club, team);
        rt_ret_cdecl(NEW_SCREEN);
        return;
    }
    int n = picker_pick(club, team, kind);
    fprintf(stderr, "recomp: assistant picked %d players (kind %d) for club %#x team %u\n", n, kind, club, team);
    rt_ret_cdecl(REBUILD);
}

