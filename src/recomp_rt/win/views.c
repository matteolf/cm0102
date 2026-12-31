/* The Team views screen (spec 2026-10-15-features-0.4.0, slice 3; #22).
 *
 * A new screen of the runtime on the game's own screen stack. The "Team views" item of the Assistant
 * drop-down on a squad screen (assistant.c) calls views_open, which pushes the screen with the push of
 * the original 0x7fe600, flag 0, as the club screen does (0x453e2c). Its build and input functions are
 * host functions at fake addresses (rt_host_fn); the main loop 0x7fc7e0 calls them as it calls the
 * original's. So Back, the side bar and the history work as on any screen of the original.
 *
 * The frame copies the club screen 0x454900 (docs/research/2026-10-15-team-views-frame-inventory.md):
 * the club's background picture, the heading with the club's name in its colours, the side bar, a tab
 * bar with Best XI, Compare players, Coach assignments and Club teams, and the Back/Next bar. The Best XI tab (best_xi.c) makes the
 * original's own pitch on its side and a card for each slot over it. Best XI holds the Squad depth tab of
 * 0.4.0 since Max's play test of 0.6.0: each card shows the best three players of its slot (mockup
 * docs/research/mockups/2026-10-20-best-xi-depth.html, option A, in the original's look).
 *
 * Node slots of the screen: 0 club, 1 team (0 = first team), 2 the chosen tactic of Best XI, 4 tab (1 Best
 * XI, 2 Compare players, 3 Coach assignments, 4 Club teams), 5 and 6 the heading
 * colours, 12 the coach page, 13 the club squad category and 14 its page. Only numbers, so the screen needs no leave function (inventory section 5).
 *
 * Best XI and comparisons read the game. Coach assignments change the training masks. */
#include "win.h"
#include "native_list.h"
#include "draw.h"
#include "views.h"
#include "options.h"
#include "club_teams_ui.h"
#include "youth_club_screen.h"
#include "scout_assignments.h"
#include "season_screen.h"
#include "club_teams.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"

#include <stdio.h>
#include <string.h>

#define SCREENS 0xb74450u           /* the screen stack S */
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define PUSH 0x7fe600u              /* thiscall on S (build, input, flag, leave, exit), ret 0x14 */
#define SET_SLOT 0x7ff270u          /* thiscall on S (slot, value, copy) */
#define NODE_SLOT 0x7ff010u         /* thiscall on S (slot) */
#define CANNOT_GO_BACK 0x7fec60u    /* thiscall on S (any): 0 when there is a screen to go back to */
#define AT_END 0x7febb0u            /* thiscall on S: 1 when no screen comes after the current one */
#define BACKGROUND 0x41c250u        /* cdecl (club, 0, 0): the club's background picture */
#define CLUB_COLOURS 0x53b640u      /* cdecl (club, kit, u16 *text colour, u16 *bar colour) */
#define CLUB_NAME 0x542100u         /* cdecl (club, team, buffer, size, mode, flag); mode 3: full name */
#define HEADING 0x803f30u           /* thiscall on S (bar colour, text colour, text) */
#define SIDE_BAR 0x75db00u          /* cdecl (mode, arg) */
#define TAB_BAR 0x5ed780u           /* cdecl (entries, count, selected, int *y_top, int *y_bottom, split) */
#define BACK_BAR 0x5edcc0u          /* cdecl (back, next) */
#define AREA_CREATE 0x55fba0u       /* thiscall on a Display, 11 args */
#define WIDGET_CREATE 0x55f990u     /* thiscall on a Display, 18 args */
#define SIDE_BAR_INPUT 0x7615d0u    /* cdecl (widget): 0 when it does not handle the click */
#define GAME_INPUT 0x7643d0u        /* cdecl (widget): the game's own actions, Back among them */

#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au       /* s16: the player slot that has the turn */
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each */
#define WIDGET_SIZE 0x18cu

#define NO_DRAW 0xaebe0cu           /* not 0: the draw functions of the original draw nothing */
#define DRAW_SURFACE 0xaebde4u      /* the surface that the draw functions of the original draw on */

#define TAB_ID 0x61u                /* the tabs; data 1 to 3. No shared input code uses 0x61. */
#define TAB_ENTRY 0xd4u
#define TABS 5
#define NEW_SCREEN 0xfffffffcu
#define REBUILD 0xfffffff5u         /* -0xb */

static uint32_t scratch;            /* a block of the game's heap for the calls that write through pointers */
#define TEXT_AT (TABS * TAB_ENTRY + 0x200u)   /* the text buffer of the Best XI tab */
#define SCRATCH_SIZE (TEXT_AT + VIEWS_TEXT_SIZE + 16u)

/* The stars of the Best XI cards (Q420): each a widget with no text; the runtime draws its stars after it. */
#define STAR_WIDGETS 40
static struct { int widget, halves; } stars[STAR_WIDGETS];
static int star_count;

void views_stars(int widget, int halves)
{
    if (widget < 0 || star_count >= STAR_WIDGETS) return;
    stars[star_count].widget = widget;
    stars[star_count++].halves = halves;
}

#define COMPARE_SLOT 8               /* node slots 8 and 9: the players of the Compare tab, 10 and 11 their pages */



static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static void set_slot(int n, uint32_t value)
{
    uint32_t a[3] = {(uint32_t)n, value, 0};
    call_this(SET_SLOT, SCREENS, 3, a);
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

/* A panel in the style of the squad list's background: an area with flags 2 (dark) and one cell. */
static void panel(int x1, int y1, int x2, int y2)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 1, 0, 1, 0, 2, 0, 0xffffffffu};
    call_this(AREA_CREATE, display(), 11, a);
}

static void heading(uint32_t club, uint32_t team)
{
    uint32_t text = scratch, colours = scratch + 0x180;
    uint32_t bar = node_slot(6), fg = node_slot(5);
    if (!bar && !fg) {
        wr32(g_mem, colours, 0);
        wr32(g_mem, colours + 4, 0);
        uint32_t c[4] = {club, 1, colours, colours + 4};
        call(CLUB_COLOURS, 4, c);
        fg = rd16(g_mem, colours);
        bar = rd16(g_mem, colours + 4);
        set_slot(5, fg);
        set_slot(6, bar);
    }
    wr8(g_mem, text, 0);
    uint32_t n[6] = {club, team, text, 0x12c, 3, 1};
    call(CLUB_NAME, 6, n);
    uint32_t h[3] = {bar, fg, text};
    call_this(HEADING, SCREENS, 3, h);
}

/* Returns the y below the tab row. */
static int tab_bar(int selected)
{
    static const char *const names[TABS] = {"Best XI", "Compare players", "Coach assignments", "Club teams", "Scout assignments"};
    uint32_t e = scratch, y = scratch + TABS * TAB_ENTRY;
    for (uint32_t i = 0; i < TABS; i++) {
        uint32_t at = e + i * TAB_ENTRY;
        memset(g_mem + at, 0, TAB_ENTRY);
        wr16(g_mem, at, 0xffff);                     /* font -1: font 1 */
        strcpy(win_str(at + 4), names[i]);
        wr32(g_mem, at + 0xcc, TAB_ID);
        wr32(g_mem, at + 0xd0, i + 1);
    }
    wr32(g_mem, y, 0x50);
    wr32(g_mem, y + 4, 0x221);
    uint32_t a[6] = {e, TABS, (uint32_t)selected, y, y + 4, 1};
    call(TAB_BAR, 6, a);
    return (int32_t)rd32(g_mem, y);
}

/* Extended coaching assignments use the game's own area/cell widgets. */
#define COACH_TOGGLE_ID 0x7d70u
#define COACH_PAGE_ID 0x7d71u
#define COACH_PAGE_SLOT 12
#define COACH_ROWS 48u
#define COACH_SQUAD_ID 0x7d97u
static uint32_t coach_press=UINT32_MAX;

static void coach_cell(int area, int column, const char *label, uint32_t id, uint32_t data)
{
    uint32_t text=scratch+TEXT_AT;
    snprintf(win_str(text),VIEWS_TEXT_SIZE,"%s",label);
    if(id) {
        uint32_t a[11]={(uint32_t)area,(uint32_t)column,0,1,0,0xc,2,node_slot(5),text,id,data};
        call_this(0x8040a0u,SCREENS,11,a);
    } else {
        uint32_t a[9]={(uint32_t)area,(uint32_t)column,0,1,0,1,1,node_slot(5),text};
        call_this(0x804100u,SCREENS,9,a);
    }
}
static int coach_area(int y, int columns)
{
    uint32_t weights=scratch+TEXT_AT+VIEWS_TEXT_SIZE;
    for(int i=0;i<columns;i++)wr8(g_mem,weights+(uint32_t)i,(uint8_t)(columns>=6 && i==0?4:columns==7 && i==6?2:1));
    uint32_t a[11]={100,(uint32_t)y,790,(uint32_t)y+24,(uint32_t)columns,weights,1,0,1,0,0xffffffffu};
    return (int16_t)call_this(AREA_CREATE,display(),11,a);
}
static void coach_assignments_build(uint32_t club,int top)
{
    uint32_t count=rt_training_coach_count(club);
    if(rt_unwinding)return;
    if(!count) {
        coach_cell(coach_area(top+10,1),0,"Coach assignments are available for your managed club.",0,0);
        return;
    }
    uint32_t page=node_slot(COACH_PAGE_SLOT),pages=(count+COACH_ROWS-1)/COACH_ROWS;
    if(page>=pages){page=pages-1;set_slot(COACH_PAGE_SLOT,page);}
    static const char *const names[]={"Coach","Fitness","Tactics","Shooting","Skills","GK","Squad"};
    static const uint8_t weights[]={10,4,4,4,4,4,7};
    uint32_t weight_at=scratch+TEXT_AT+VIEWS_TEXT_SIZE;
    memcpy(g_mem+weight_at,weights,sizeof weights);
    for(unsigned k=0;k<7;k++)native_list_header(display(),scratch+TEXT_AT,k,names[k],top+4,7,weights);
    int grid=(int16_t)native_list_area(display(),weight_at,top+26,495,7,20);
    for(uint32_t row=0;row<COACH_ROWS && page*COACH_ROWS+row<count;row++) {
        uint32_t index=page*COACH_ROWS+row,staff=rt_training_coach_staff(club,index);
        uint32_t mask=rt_training_coach_mask(club,index),text=scratch+TEXT_AT;
        uint32_t args[]={staff,text,VIEWS_TEXT_SIZE,1};
        call(0x53dba0u,4,args);
        char name[VIEWS_TEXT_SIZE];snprintf(name,sizeof name,"%s",win_str(text));
        int area=grid;
        native_list_cell(scratch+TEXT_AT,area,0,row,name,0x7d7u,staff,3);
        for(uint32_t k=0;k<5;k++)native_list_cell(scratch+TEXT_AT,area,k+1,row,(mask&(1u<<k))?"Yes":"-",COACH_TOGGLE_ID,index*8+k,3);
        unsigned assigned=club_staff_team(rd32(g_mem,club),rd32(g_mem,staff));
        uint32_t label=scratch+TEXT_AT;snprintf(win_str(label),VIEWS_TEXT_SIZE,"%s",club_team_name(assigned));
        uint32_t button_args[]={ (uint32_t)area,6,row,1,0,1,3,rd16(g_mem,0xae3184u),label,0,index };
        uint32_t button=call_this(0x8040a0u,SCREENS,11,button_args);
        uint32_t popup_args[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};
        uint32_t popup=call_this(AREA_CREATE,display(),11,popup_args);
        for(unsigned t=0;t<CLUB_TEAMS;t++)if(youth_category_enabled_for(club,t) && (t<CLUB_U20 || youth_club_accessible(club))){
            snprintf(win_str(label),VIEWS_TEXT_SIZE,"%s",club_team_name(t));
            uint32_t item[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),label,0,COACH_SQUAD_ID,index*32+t,popup};
            call_this(WIDGET_CREATE,display(),18,item);
        }
    }
    int pager=coach_area(510,3);
    if(page)coach_cell(pager,0,"Previous",COACH_PAGE_ID,page-1);
    char label[80];snprintf(label,sizeof label,"%u coaches - page %u/%u",count,page+1,pages);
    coach_cell(pager,1,label,0,0);
    if(page+1<pages)coach_cell(pager,2,"Next",COACH_PAGE_ID,page+1);
}

#define SCOUT_PAGE_ID 0x7d90u
#define SCOUT_OPEN_ID 0x7d91u
#define SCOUT_PAGE_SLOT 16u
static uint32_t scout_press=UINT32_MAX;
static void scout_assignments_build(uint32_t club,int top)
{
    uint32_t n=scout_assignment_count(club);
    static const uint8_t weights[]={12,9};
    uint32_t weight_at=scratch+TEXT_AT+VIEWS_TEXT_SIZE;
    memcpy(g_mem+weight_at,weights,sizeof weights);
    native_list_header(display(),scratch+TEXT_AT,0,"Scout",top+4,2,weights);
    native_list_header(display(),scratch+TEXT_AT,1,"Assignment / results",top+4,2,weights);
    uint32_t grid=native_list_area(display(),weight_at,top+26,495,2,20);
    for(unsigned row=0;row<n && !rt_unwinding;row++) {
        uint32_t staff=scout_assignment_staff(club,row),text=scratch+TEXT_AT;
        uint32_t args[]={staff,text,VIEWS_TEXT_SIZE,1};call(0x53dba0u,4,args);
        if(rt_unwinding)return;
        char name[VIEWS_TEXT_SIZE];snprintf(name,sizeof name,"%s",win_str(text));
        native_list_cell(text,grid,0,row,name,0x7d7u,staff,3);
        native_list_cell(text,grid,1,row,"Assignment / results",SCOUT_OPEN_ID,row,3);
    }
    if(!n)coach_cell(coach_area(top+32,1),0,"No scouts employed at this club.",0,0);
    char label[80];snprintf(label,sizeof label,"%u scouts",n);coach_cell(coach_area(510,1),0,label,0,0);
}

/* The build of the screen: cdecl, no arguments. */
static void views_build(void)
{
    if (!scratch) scratch = rt_alloc_zero(SCRATCH_SIZE);
    uint32_t club = node_slot(0), team = node_slot(1);
    int tab = (int)node_slot(4);
    if (tab < 1 || tab > TABS) {
        tab = 1;
        set_slot(4, 1);
    }
    uint32_t b[3] = {club, 0, 0};
    call(BACKGROUND, 3, b);
    heading(club, team);
    uint32_t s[2] = {4, 0};
    call(SIDE_BAR, 2, s);
    int top = tab_bar(tab), bottom = 545;

    compare_clear();                /* the Compare tab builds its own again below */
    star_count = 0;
    if (tab == 1) {
        /* Best XI: the pitch over the whole box, goal on the left, the cards over it. */
        best_xi_build(club, team, scratch + TEXT_AT, 100, top + 4, 790, bottom, node_slot(6));
    } else if (tab == 2) {
        uint32_t a = node_slot(COMPARE_SLOT), b = node_slot(COMPARE_SLOT + 1);
        if (!a || !b) {
            compare_first_two(club, &a, &b);
            set_slot(COMPARE_SLOT, a);
            set_slot(COMPARE_SLOT + 1, b);
        }
        compare_build(scratch + TEXT_AT, a, b, 100, top, 790, bottom, club, (int)node_slot(COMPARE_SLOT + 2),
                      (int)node_slot(COMPARE_SLOT + 3));
    } else if (tab == 3) {
        coach_assignments_build(club,top);
    } else if (tab == 4) {
        club_teams_ui_build(club, top);
    } else if (tab == 5) {
        scout_assignments_build(club,top);
    } else {
        panel(100, top, 790, bottom);
    }

    if(rt_unwinding)return;
    uint32_t back_arg[1] = {0};
    uint32_t back = call_this(CANNOT_GO_BACK, SCREENS, 1, back_arg) == 0;
    uint32_t next = call_this(AT_END, SCREENS, 0, NULL) == 0;
    uint32_t bar[2] = {back, next};
    call(BACK_BAR, 2, bar);
    fprintf(stderr, "recomp: team views built, tab %d\n", tab);
    rt_ret_cdecl(0);
}

/* The input of the screen: cdecl (s16 widget), returns the result for the main loop. A tab click
 * changes slot 4 and rebuilds, as the club input does for its tabs (0x467701). */
static void views_input(void)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0) {
        uint32_t at = display() + WIDGETS + 8 + (uint32_t)w * WIDGET_SIZE;
        if (node_slot(4)==4) {
            int handled=club_teams_ui_input(node_slot(0),at);
            if(rt_unwinding)return;
            if(handled){rt_ret_cdecl(handled==3?NEW_SCREEN:handled==1?REBUILD:0);return;}
        }
        if (node_slot(4)==5) {
            uint32_t id=(uint16_t)rd32(g_mem,at),data=rd32(g_mem,at+0x40);
            if(id==SCOUT_PAGE_ID || id==SCOUT_OPEN_ID){
                uint32_t press=win_press_count();if(press==scout_press){rt_ret_cdecl(0);return;}scout_press=press;
                if(id==SCOUT_PAGE_ID){set_slot(SCOUT_PAGE_SLOT,data);rt_ret_cdecl(REBUILD);return;}
                int opened=scout_assignment_open(node_slot(0),data);
                if(!rt_unwinding)rt_ret_cdecl(opened?0xfffffffcu:REBUILD);
                return;
            }
        }
        if (node_slot(4)==3) {
            uint32_t id=(uint16_t)rd32(g_mem,at),data=rd32(g_mem,at+0x40);
            if(id==COACH_SQUAD_ID){
                uint32_t club=node_slot(0),count=rt_training_coach_count(club);
                if(!rt_unwinding && data/32<count && data%32<CLUB_TEAMS && youth_category_enabled_for(club,data%32) &&
                   (data%32<CLUB_U20 || youth_club_accessible(club))){
                    uint32_t staff=rt_training_coach_staff(club,data/32);
                    if(staff && !club_staff_team_move(rd32(g_mem,club),rd32(g_mem,staff),data%32))rt_fatal("cannot retain coach squad assignment");
                }
                if(!rt_unwinding)rt_ret_cdecl(REBUILD);return;
            }
            if(id==COACH_PAGE_ID || id==COACH_TOGGLE_ID){
                uint32_t press=win_press_count();
                if(coach_press==press){rt_ret_cdecl(0);return;}
                coach_press=press;
            }
            if(id==COACH_PAGE_ID){set_slot(COACH_PAGE_SLOT,data);rt_ret_cdecl(REBUILD);return;}
            if(id==COACH_TOGGLE_ID){
                rt_training_coach_toggle(node_slot(0),data/8,data%8);
                if(rt_unwinding)return;
                rt_ret_cdecl(REBUILD);return;
            }
        }
        if (best_xi_input(rd32(g_mem, at), rd32(g_mem, at + 0x40))) {
            rt_ret_cdecl(REBUILD);
            return;
        }
        uint32_t value;
        int side = compare_input(node_slot(0), rd32(g_mem, at), rd32(g_mem, at + 0x40), &value);
        if (side) {
            set_slot(COMPARE_SLOT + side - 1, value);   /* 3 and 4: the pages in slots 10 and 11 */
            rt_ret_cdecl(REBUILD);
            return;
        }
        if ((int16_t)rd32(g_mem, at) == (int16_t)TAB_ID) {
            uint32_t data = rd32(g_mem, at + 0x40);
            if (data != node_slot(4)) {
                set_slot(4, data);
                rt_ret_cdecl(REBUILD);
                return;
            }
        }
    }
    uint32_t a[1] = {rt_arg(0)};
    uint32_t r = call(SIDE_BAR_INPUT, 1, a);
    if (!r) r = call(GAME_INPUT, 1, a);
    rt_ret_cdecl(r);
}

static uint32_t build_fn(void) { return rt_host_fn("views_build", views_build); }

static int on_top(void)
{
    uint32_t node = rd32(g_mem, TOP_NODE);
    return node && rd32(g_mem, node) == build_fn();
}

/* The widget draw wrap (names.c) calls this after the game draws widget w (an address): the drawings of the
 * Compare tab, of the Choose Season screen and the stars of Best XI, on the game's draw surface, so the screen
 * dumps hold them too. */
void views_widget_drawn(uint32_t w)
{
    compare_widget_drawn(w);
    season_screen_widget_drawn(w);      /* the Choose Season screen (0.6.0 slice 13) */
    setup_widget_drawn(w);              /* the changing rules button of Setup Game */
    if (!star_count || !on_top() || rd32(g_mem, NO_DRAW)) return;
    uint32_t first = display() + WIDGETS;
    if (w < first || (w - first) % WIDGET_SIZE) return;
    int index = (int)((w - first) / WIDGET_SIZE), star = -1;
    for (int i = 0; i < star_count; i++)
        if (stars[i].widget == index) star = i;
    uint32_t surface = rd32(g_mem, DRAW_SURFACE);
    if (star < 0 || !surface) return;
    DrawTarget t = {g_mem + rd32(g_mem, surface + 0x14), rd32(g_mem, surface + 0x10),
                    (int)rd32(g_mem, surface + 8), (int)rd32(g_mem, surface + 0xc)};
    int x1 = (int32_t)rd32(g_mem, w + 0x10), y1 = (int32_t)rd32(g_mem, w + 0x14);
    int x2 = (int32_t)rd32(g_mem, w + 0x18), y2 = (int32_t)rd32(g_mem, w + 0x1c);
    /* Five stars, right-aligned in the widget: the yellow of the original's texts [0xaebdec] on the dark blue
     * of an empty star. */
    int h = y2 - y1 + 1, size = h - 2, gap = 1;
    if (5 * size + 4 * gap > x2 - x1 + 1) size = (x2 - x1 + 1 - 4 * gap) / 5;
    if (size < 4) return;
    uint16_t on = rd16(g_mem, 0xaebdecu), off = 0x0010u;     /* (0, 0, 128) */
    int r = size / 2, cy = y1 + h / 2;
    for (int i = 0; i < 5; i++) {
        int cx = x2 - (4 - i) * (size + gap) - r;
        int fill = stars[star].halves >= 2 * (i + 1) ? 2 : stars[star].halves == 2 * i + 1 ? 1 : 0;
        draw_star(&t, cx, cy, r, fill, on, off);
    }
}

void views_open(uint32_t club, uint32_t team)
{
    uint32_t p[5] = {build_fn(), rt_host_fn("views_input", views_input), 0, 0, 0};
    call_this(PUSH, SCREENS, 5, p);
    set_slot(0, club);
    set_slot(1, team);
    set_slot(4, 1);
    fprintf(stderr, "recomp: team views for club %#x team %u\n", club, team);
}

void scout_assignments_open(uint32_t club)
{
    views_open(club,0);
    if(!rt_unwinding){set_slot(4,5);set_slot(SCOUT_PAGE_SLOT,0);}
}

void coach_assignments_open(uint32_t club)
{
    views_open(club,0);
    if(!rt_unwinding){set_slot(4,3);set_slot(12,0);}
}

void club_teams_open_category(uint32_t club,unsigned team)
{
    youth_club_open(club,team);
}

void club_teams_open_group(uint32_t club,unsigned team)
{
    views_open(club,0);
    if(!rt_unwinding){set_slot(4,4);set_slot(13,team);set_slot(14,0);set_slot(15,0);}
}
void club_teams_open(uint32_t club)
{
    club_teams_open_group(club,club_youth_only(club)?CLUB_TEAMS:CLUB_FIRST);
}
