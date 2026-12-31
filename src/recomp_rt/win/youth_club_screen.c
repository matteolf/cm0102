/* Reuse the ORIGINAL club/tactics/training screens. Each screen callback has
 * a scoped youth context; no club record or senior selection is substituted. */
#include "win.h"
#include "ui_strings.h"
#include "club_teams.h"
#include "youth_runtime.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include "youth_leagues_ui.h"
#include "youth_club_screen.h"
#include "club_teams_ui.h"
extern const uint32_t rt_site_youth_club_tabs,rt_site_squad_selector_item;
#define S 0xb74450u
#define CHANNEL (S+0x382au)
#define CHANNELS 16u
#define CHANNEL_SIZE 0x300u
#define NODE_OFFSET 0x7e2u
#define RESULTS_ID 0x7dc0u
#define TABLE_ID 0x7dc1u
typedef struct {
    uint32_t node,club,build,input,leave,exit;
    unsigned team,page,view,channel;
    uint32_t tabs[10],values[10];
} Screen;
static Screen records[64],*active;
static uint32_t opening_club,heading_text;
static unsigned opening_team;
static int drawing;
static uint32_t invoke(uint32_t f,int n,const uint32_t *a)
{Cpu saved=cpu;uint32_t v=rt_callback(f,n,a);if(!rt_unwinding)cpu=saved;return v;}
static unsigned channel(void){return (uint16_t)rd16(g_mem,CHANNEL);}
static uint32_t channel_top(unsigned ch)
{return ch<CHANNELS?rd32(g_mem,S+NODE_OFFSET+ch*CHANNEL_SIZE):0;}
static uint32_t top(void){return channel_top(channel());}
static int live(const Screen *r)
{for(uint32_t p=channel_top(r->channel),n=0;p&&n<256;n++,p=rd32(g_mem,p+0x1f4))if(p==r->node)return 1;return 0;}
static Screen *current(void)
{uint32_t p=top();if(!p)return NULL;for(unsigned i=0;i<64;i++)if(records[i].node==p&&records[i].channel==channel())return records+i;return NULL;}
static uint32_t slot(unsigned i)
{Cpu saved=cpu;cpu.ecx=S;uint32_t r=invoke(0x7ff010u,1,&i);if(!rt_unwinding)cpu=saved;return r;}
static void put(unsigned i,uint32_t value)
{Cpu saved=cpu;cpu.ecx=S;uint32_t a[]={i,value,0};invoke(0x7ff270u,3,a);if(!rt_unwinding)cpu=saved;}
unsigned youth_club_screen_team(uint32_t club)
{return active&&active->club==club?active->team:0;}
static int enabled(const Screen *r)
{return r&&youth_category_enabled_for(r->club,r->team)&&youth_club_playable(r->club);}
static void render(void)
{
    Screen *r=current();if(!r){rt_ret_cdecl(0);return;}
    if(!enabled(r)){rt_ret_cdecl(0xfffffffeu);return;}
    Screen *old=active;int was=drawing,entered=enabled(r)&&youth_context_begin(r->club,0,r->team);
    active=entered?r:NULL;drawing=entered;
    invoke(r->build,0,NULL);
    if(entered)youth_context_end();active=old;drawing=was;
    if(!rt_unwinding)rt_ret_cdecl(0);
}
/* ScreenManager compares build addresses for flagged screens. Keep a stable,
 * distinct host callback for every original build, including nested editors. */
#define BUILD_CALLBACKS(X) \
    X(club,00454900) X(tactics,0089f700) X(tactics_main,00899ea0) \
    X(tactics_editor,008a2db0) X(tactics_set,008a4830) X(tactics_load,008a5330) \
    X(training,008b5a10) X(training_editor,008b9940) X(training_assign,008ba940)
#define RENDER_CALLBACK(name,address) static void render_##name(void){render();}
BUILD_CALLBACKS(RENDER_CALLBACK)
#undef RENDER_CALLBACK
static uint32_t build_callback(uint32_t original)
{
    switch(original){
#define BUILD_CASE(name,address) case 0x##address##u:return rt_host_fn("youth_build_" #name,render_##name);
    BUILD_CALLBACKS(BUILD_CASE)
#undef BUILD_CASE
    default:rt_fatal("unknown original youth build: %x",original);return 0;
    }
}
static int own(uint32_t club)
{uint32_t a[]={club,0,1};return invoke(0x600c90u,3,a)!=0;}
static void input(void)
{
    Screen *r=current();if(!r){rt_ret_cdecl(0);return;}
    if(!enabled(r)){rt_ret_cdecl(0xfffffffeu);return;}
    uint32_t arg=rt_arg(0);int clicked=(int16_t)arg,handled=0;
    uint32_t disp=rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);
    uint32_t event=clicked>=0&&clicked<1200?rd16(g_mem,disp+0xba95eu+8+(uint32_t)clicked*0x18cu):rd16(g_mem,0xdd6bdeu);
    /* Continue is a world operation, never an Under-team operation. */
    Screen *old=active;int entered=event!=1000u&&enabled(r)&&youth_context_begin(r->club,0,r->team);active=entered?r:NULL;
    uint32_t result=0;
    if(entered&&r->build==0x454900u&&clicked>=0&&clicked<1200){
        uint32_t d=rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);
        uint32_t w=d+0xba95eu+8+(uint32_t)clicked*0x18cu,id=rd16(g_mem,w),v=rd32(g_mem,w+0x40);
        if(id==TABLE_ID){youth_competition_open(r->club,r->team);handled=1;}
        else if(id==RESULTS_ID){r->view=2;r->page=0;put(4,4);handled=1;}
        else if(id==0x7de3u){youth_competition_open_fixture(r->club,r->team,v);handled=1;}
        else if(id==0x7d75u){r->page=v;handled=1;}
        else if(id==0x7d8bu){handled=youth_leagues_ui_input(r->club,r->team,id,v,own(r->club));}
        else for(unsigned i=0;i<10;i++)if(id==r->tabs[i]&&v==r->values[i]){r->view=0;r->page=0;break;}
    }
    if(!handled)result=invoke(r->input,1,&arg);
    if(entered)youth_context_end();active=old;
    if(!rt_unwinding)rt_ret_cdecl(handled?0xfffffff5u:result);
}
static void finish(int exiting)
{
    Screen *r=current();if(!r){rt_ret_cdecl(0);return;}
    Screen *old=active;int entered=enabled(r)&&youth_context_begin(r->club,0,r->team);
    /* Closing an already-open disabled category must still clean up its own
     * banks, never fall back to the senior tactics record. No new UI actions
     * are accepted once the category is disabled. */
    if(!entered)entered=club_team_context_push(rd32(g_mem,r->club),UINT32_MAX,r->team);
    active=entered?r:NULL;
    uint32_t f=exiting?r->exit:r->leave;if(f)invoke(f,0,NULL);
    if(entered)youth_context_end();active=old;if(!rt_unwinding)rt_ret_cdecl(0);
}
static void leave(void){finish(0);}static void exit_screen(void){finish(1);}
static int child(uint32_t f)
{return f==0x89f700u||f==0x899ea0u||f==0x8a2db0u||f==0x8a4830u||f==0x8a5330u||f==0x8b5a10u||f==0x8b9940u||f==0x8ba940u;}
static void push(int offset,void (*original)(void))
{
    uint32_t b=rt_arg(offset),club=opening_club;unsigned team=opening_team;
    if(!(opening_club&&b==0x454900u)){
        if(!active||!child(b)){original();return;}
        club=active->club;team=active->team;
    }
    uint32_t funcs[4]={b,rt_arg(offset+1),rt_arg(offset+3),rt_arg(offset+4)};
    wr32(g_mem,cpu.esp+4+(offset+0)*4,build_callback(b));
    wr32(g_mem,cpu.esp+4+(offset+1)*4,funcs[1]?rt_host_fn("youth_club_input",input):0);
    wr32(g_mem,cpu.esp+4+(offset+3)*4,rt_host_fn("youth_club_leave",leave));
    wr32(g_mem,cpu.esp+4+(offset+4)*4,rt_host_fn("youth_club_exit",exit_screen));
    original();if(rt_unwinding||!cpu.eax)return;
    Screen *r=current();if(!r)for(unsigned i=0;i<64;i++)if(!records[i].node||(!live(records+i)&&active!=records+i)){r=records+i;break;}
    if(!r)rt_fatal("too many open youth screens");
    *r=(Screen){.node=top(),.channel=channel(),.club=club,.team=team,.build=funcs[0],.input=funcs[1],.leave=funcs[2],.exit=funcs[3]};
}
void o_007fe600(void);
RT_WRAP(007fe600, youth_screen_push){push(0,o_007fe600);}
void o_007fe4a0(void);
RT_WRAP(007fe4a0, youth_bound_screen_push){push(1,o_007fe4a0);}
void youth_club_open(uint32_t club,unsigned team)
{
    if(!club)return;
    int academy=club_youth_only(club);
    if(academy&&team<CLUB_JUNIORES)team=CLUB_JUNIORES;
    if(team>=CLUB_TEAMS||!youth_category_enabled_for(club,team)||(team>=CLUB_U20&&!youth_club_accessible(club)))return;
    if(team>=CLUB_U20&&!youth_club_playable(club)){club_teams_open_group(club,team);return;}
    uint32_t previous=top();
    /* The native opener can query the roster before installing its build
     * callback. Academy-only clubs have no senior/reserves squad, so scope
     * the opening call too; if the opener declines, keep the working UI. */
    int entered=academy&&youth_context_begin(club,0,team);
    if(academy&&!entered){club_teams_open_group(club,team);return;}
    uint32_t old=opening_club;unsigned old_team=opening_team;
    opening_club=team>=CLUB_U20?club:0;opening_team=team;
    /* open_club_squad_screen's second argument is reserves: 0 first, 1 reserves.
     * Under screens reuse its reserves view under their isolated context. */
    uint32_t args[]={club,team==CLUB_FIRST?0u:1u,0,0,0};
    invoke(0x453d60u,5,args);opening_club=old;opening_team=old_team;
    if(entered)youth_context_end();
    if(academy&&!rt_unwinding&&top()==previous)club_teams_open_group(club,team);
}
uint32_t youth_club_heading(uint32_t original)
{
    if(!drawing||!active)return original;
    if(!heading_text)heading_text=win_static_alloc(512);
    uint32_t name[]={active->club,0,heading_text+384,128,3,1};
    invoke(0x542100u,6,name);if(rt_unwinding)return original;
    snprintf(win_str(heading_text),384,"%.127s - %s",win_str(heading_text+384),ui_squad_name(active->team));
    return heading_text;
}
void youth_club_selector_prepare(void)
{
    if(!active||active->build!=0x454900u||rd32(g_mem,cpu.esp)!=rt_site_squad_selector_item)return;
    static uint32_t labels[2][2];
    unsigned language=ui_is_italian(),academy=club_youth_only(active->club);
    if(!labels[academy][language]){
        labels[academy][language]=win_static_alloc(32);
        win_put_str(labels[academy][language],academy?ui_text("All squads","Tutte le rose"):ui_squad_name(CLUB_FIRST),32);
    }
    wr32(g_mem,cpu.esp+4+13*4,labels[academy][language]);wr32(g_mem,cpu.esp+4+15*4,0x60);wr32(g_mem,cpu.esp+4+16*4,academy?5:8);
}
void o_005ed780(void);
RT_WRAP(005ed780, youth_club_tabs)
{
    if(active&&active->build==0x454900u&&rd32(g_mem,cpu.esp)==rt_site_youth_club_tabs&&rt_arg(1)==10){
        uint32_t items=rt_arg(0);
        for(unsigned i=0;i<10;i++){active->tabs[i]=rd32(g_mem,items+i*0xd4+0xcc);active->values[i]=rd32(g_mem,items+i*0xd4+0xd0);}
        snprintf(win_str(items+7*0xd4+4),0xc8,"%s",ui_text("Last Match", "Ultima partita"));
        wr32(g_mem,items+7*0xd4+0xcc,RESULTS_ID);wr32(g_mem,items+7*0xd4+0xd0,8);
        wr32(g_mem,items+8*0xd4+0xcc,TABLE_ID);wr32(g_mem,items+8*0xd4+0xd0,9);
        snprintf(win_str(items+8*0xd4+4),0xc8,ui_text("%s League", "Campionato %s"),ui_squad_name(active->team));
        if(active->view)wr32(g_mem,cpu.esp+12,active->view==3?9:8);
    }
    o_005ed780();
}
static int calendar(int next)
{
    if(!active||active->build!=0x454900u)return 0;
    uint32_t old=slot(14);put(14,active->page);
    youth_leagues_ui_build_panel(active->club,active->team,active->view==3?3:active->view==2?6:next?5:2,(int)rt_arg(0),(int)rt_arg(1));
    if(!rt_unwinding){active->page=slot(14);put(14,old);rt_ret_cdecl(0);}return 1;
}
void o_0045f380(void);
RT_WRAP(0045f380, youth_original_calendar){if(!calendar(0))o_0045f380();}
void o_0045ccf0(void);
RT_WRAP(0045ccf0, youth_original_next_match){if(!calendar(1))o_0045ccf0();}

int youth_club_is_opening(uint32_t club){return opening_club==club;}
