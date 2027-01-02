/* Original-screen service doubles exercise routing/lifetime, not screenshots. */
#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_club_screen.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
const uint32_t rt_site_youth_club_tabs=0x455248u,rt_site_squad_selector_item=0x482378u;
enum {CLUB=0x20000,STACK=0x100000,NODES=0x200000,ITEMS=0x500000,DISPLAY=0x600000,S=0xb74450,CHANNEL=S+0x382a};
static RtFn hosts[16];static char host_names[16][32];static unsigned nh,depths[16],categories=4;
#define channel() rd16(g_mem,CHANNEL)
#define depth depths[channel()]
#define TOP (S+0x7e2+channel()*0x300)
static uint32_t all_callbacks[16][32][5],all_slots[16][32][60],heap=0x700000;
#define callbacks all_callbacks[channel()]
#define slots all_slots[channel()]
static unsigned builds,inputs,calendars,mode,closed,unwind_at,competitions;
void youth_competition_open_fixture(uint32_t c,unsigned t,uint32_t key){(void)c;(void)t;(void)key;}
void youth_competition_open(uint32_t c,unsigned t){assert(c==CLUB&&t==CLUB_U18);competitions++;}
static char heading[384];
static unsigned academy_opened,native_opened,decline_academy;
void f_00453d60(void);
void o_00453d60(void){native_opened++;rt_ret_cdecl(0);}
void o_004cc490(void){rt_ret_stdcall(0,7);}
int academy_contract_offer(uint32_t terms){(void)terms;return 1;}
void club_teams_open(uint32_t club){assert(club==CLUB);academy_opened++;}
void club_teams_open_group(uint32_t club,unsigned team){assert(club==CLUB&&team>=CLUB_U20);academy_opened++;}
void f_007fe600(void);void f_007fe4a0(void);void f_00803f30(void);void f_005ed780(void);void f_0045f380(void);void f_0045ccf0(void);
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return categories;}
int youth_club_playable(unsigned club){return club==CLUB;}
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;return p;}
void rt_fatal(const char *s,...){fprintf(stderr,"fatal %s\n",s);abort();}
uint32_t rt_host_fn(const char *name,RtFn fn)
{for(unsigned i=0;i<nh;i++)if(!strcmp(name,host_names[i]))return 0x63000000+i*4;assert(nh<16);strcpy(host_names[nh],name);hosts[nh]=fn;return 0x63000000+nh++*4;}
int youth_context_begin(uint32_t home,uint32_t away,unsigned team)
{assert(home==CLUB&&!away);return club_team_context_push(7,UINT32_MAX,team);}
void youth_context_end(void){club_team_context_pop();}
static void native_call(RtFn fn,unsigned n,const uint32_t *args,uint32_t ret)
{
    Cpu saved=cpu;cpu.esp=STACK+depth*0x100;wr32(g_mem,cpu.esp,ret);
    for(unsigned i=0;i<n;i++)wr32(g_mem,cpu.esp+4+i*4,args[i]);fn();if(!rt_unwinding)cpu=saved;
}
static void push_original(unsigned offset)
{
    assert(depth<30);
    /* Original 0x7fe6bf..0x7fe6d2 rejects duplicate flagged build identities. */
    if(rt_arg(offset+2))for(unsigned i=1;i<=depth;i++)
        if(callbacks[i][2]&&callbacks[i][0]==rt_arg(offset)){rt_ret_stdcall(0,5+offset);return;}
    uint32_t old=rd32(g_mem,TOP),node=NODES+channel()*0x10000+(++depth)*0x400;
    for(unsigned i=0;i<5;i++)callbacks[depth][i]=rt_arg(offset+i);
    memset(slots[depth],0,sizeof slots[depth]);slots[depth][0]=CLUB;slots[depth][4]=1;slots[depth][14]=123;
    wr32(g_mem,node+0x1f4,old);wr32(g_mem,TOP,node);rt_ret_stdcall(1,5+offset);
}
void o_007fe600(void){push_original(0);}void o_007fe4a0(void){push_original(1);}
void f_00803f30(void){wr32(g_mem,cpu.esp+12,youth_club_heading(rt_arg(2)));snprintf(heading,sizeof heading,"%s",win_str(rt_arg(2)));rt_ret_stdcall(1,3);}
void o_005ed780(void){assert(rt_arg(1)==10);rt_ret_cdecl(1);}
void o_0045f380(void){abort();}void o_0045ccf0(void){abort();}
int youth_leagues_ui_build_panel(uint32_t c,unsigned t,unsigned m,int top,int bottom)
{assert(c==CLUB&&club_team_context(7)==t&&top==95&&bottom==519);assert(slots[depth][14]!=123);calendars++;mode=m;return 1;}
int youth_leagues_ui_input(uint32_t c,unsigned t,uint32_t id,uint32_t v,int own)
{assert(c==CLUB&&club_team_context(7)==t&&id==0x7d8b&&own);(void)v;return 1;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
    if(fn==unwind_at){rt_unwinding=1;cpu.esp=0x888;return 0;}
    if(fn==0x7ff010){assert(n==1&&a[0]<60);return slots[depth][a[0]];}
    if(fn==0x7ff270){assert(n==3&&a[0]<60);slots[depth][a[0]]=a[1];return 1;}
    if(fn==0x600c90)return 1;
    if(fn==0x453d60){
        assert(n==5&&a[0]==CLUB&&!a[2]&&!a[3]&&!a[4]);
        if(decline_academy){assert(club_team_context(7)>=CLUB_JUNIORES);return 0;}
        uint32_t p[]={0x454900,0x4671f0,0,0x469da0,0};native_call(f_007fe600,5,p,0x453e3b);return 1;
    }
    if(fn==0x542100){assert(n==6 && a[0]==CLUB && a[1]==0);snprintf(win_str(a[2]),a[3],"Milan");return 1;}
    if(fn==0x454900){
        assert(club_team_context(7)>=CLUB_U20);builds++;
        Cpu old=cpu;cpu.esp=STACK+0x800;wr32(g_mem,cpu.esp,rt_site_squad_selector_item);
        youth_club_selector_prepare();
        if(club_team_context(7)>=CLUB_JUNIORES)assert(rt_arg(15)==0x60&&rt_arg(16)==5&&!strcmp(win_str(rt_arg(13)),"All squads"));
        else assert(rt_arg(15)==0x60&&rt_arg(16)==8&&!strcmp(win_str(rt_arg(13)),rd32(g_mem,0x9eb2dcu)==4?"Prima Squadra":"First team"));
        cpu=old;
        strcpy(win_str(ITEMS+0x2000),"Milan Reserves");uint32_t h[]={0,0,ITEMS+0x2000};native_call(f_00803f30,3,h,0x454eb0);
        for(unsigned i=0;i<10;i++){wr32(g_mem,ITEMS+i*0xd4+0xcc,0x1f);wr32(g_mem,ITEMS+i*0xd4+0xd0,i+1);}
        uint32_t tabs[]={ITEMS,10,slots[depth][4],0,0,1};native_call(f_005ed780,6,tabs,0x455248);
        if(slots[depth][4]==4)native_call(f_0045f380,2,(uint32_t[]){95,519},0x456368);
        if(slots[depth][4]==3)native_call(f_0045ccf0,2,(uint32_t[]){95,519},0x456300);
        return 0;
    }
    if(fn==0x4671f0){
        assert(n==1);inputs++;
        if((int16_t)a[0]>=0&&(int16_t)a[0]<1200&&rd16(g_mem,DISPLAY+0xba95eu+8+a[0]*0x18c)==1000){assert(!club_team_context(7));return 0;}
        assert(club_team_context(7)>=CLUB_U20);
        if(a[0]==100){uint32_t p[]={0x89f700,0x89f710,1,0,0x8a2d70};native_call(f_007fe600,5,p,0x899e00);}
        if(a[0]==101){uint32_t p[]={0x8b5a10,0x8b83f0,1,0,0x8b97a0};native_call(f_007fe600,5,p,0x8b5963);}
        if(a[0]==102){uint32_t p[]={0x123456,0x123457,0,0,0};native_call(f_007fe600,5,p,0x123450);}
        return 0xfffffffcu;
    }
    if(fn==0x89f700||fn==0x8b5a10||fn==0x8b9940){assert(club_team_context(7)>=CLUB_U20);builds++;return 0;}
    if(fn==0x89f710){assert(club_team_context(7)>=CLUB_U20);YouthTactics *t=youth_tactics_get(7,club_team_context(7),1);youth_record_put(t->record,2,42);return 0;}
    if(fn==0x8b83f0){
        assert(club_team_context(7)>=CLUB_U20);
        if(a[0]==103){uint32_t p[]={0x8b9940,0x8b83f0,1,0,0};native_call(f_007fe600,5,p,0x8b98ed);}
        if(a[0]==104){uint32_t p[]={0,0x8b9940,0x8b83f0,1,0,0};native_call(f_007fe4a0,6,p,0x8b98ed);}
        return 0;
    }
    if(fn==0x469da0||fn==0x8a2ca0||fn==0x8a2d70||fn==0x8b97a0){assert(club_team_context(7)>=CLUB_U20);closed++;return 0;}
    fprintf(stderr,"unexpected %x\n",fn);abort();
}
static void frame(unsigned which,uint32_t arg)
{
    uint32_t fn=callbacks[depth][which];assert(fn>=0x63000000);cpu=(Cpu){.esp=STACK,.ebx=77,.ecx=91};
    wr32(g_mem,STACK,0x40000000);wr32(g_mem,STACK+4,arg);hosts[(fn-0x63000000)/4]();
    if(!rt_unwinding)assert(cpu.ebx==77&&cpu.esp==STACK+4&&!club_team_context(7));
}
static void pop(void){frame(4,0);frame(3,0);wr32(g_mem,TOP,rd32(g_mem,rd32(g_mem,TOP)+0x1f4));depth--;}
int main(void)
{
    g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,CLUB,7);wr32(g_mem,0xb74c4c,DISPLAY);
    cpu.esp=STACK;youth_club_open(CLUB,CLUB_U18);assert(depth==1&&callbacks[1][0]>=0x63000000);
    frame(0,0);assert(builds==1&&!strcmp(heading,"Milan - Under 18"));
    frame(1,100);assert(depth==2&&callbacks[2][0]>=0x63000000);frame(0,0);frame(1,0);
    assert(youth_record_id(youth_tactics_get(7,CLUB_U18,0)->record,2)==42);
    assert(!youth_tactics_get(7,CLUB_U14,0));pop();assert(depth==1);
    frame(1,101);assert(depth==2&&callbacks[2][0]>=0x63000000);frame(0,0);frame(1,103);assert(depth==3&&callbacks[3][0]!=callbacks[2][0]);frame(0,0);
    frame(1,103);assert(depth==3); /* same editor still deduplicates */
    pop();frame(1,104);assert(depth==3);frame(0,0);pop();pop();
    /* Keep host and remote screens alive simultaneously. Record reclamation
     * must inspect each record's own channel, not just the active stack. */
    uint32_t host_node=rd32(g_mem,TOP);wr16(g_mem,CHANNEL,3);wr32(g_mem,0x9eb2dcu,4);
    youth_club_open(CLUB,CLUB_U14);assert(depth==1);frame(0,0);assert(!strcmp(heading,"Milan - Under 14"));
    frame(1,101);frame(0,0);frame(1,103);assert(depth==3);frame(0,0);pop();pop();
    wr16(g_mem,CHANNEL,0);wr32(g_mem,0x9eb2dcu,0);assert(rd32(g_mem,TOP)==host_node);frame(0,0);assert(!strcmp(heading,"Milan - Under 18"));
    wr16(g_mem,CHANNEL,3);frame(0,0);assert(!strcmp(heading,"Milan - Under 14"));pop();wr16(g_mem,CHANNEL,0);
    /* Native Campionato and Risultati tabs dispatch youth data, preserving
     * the original node's own slot 14 rather than clobbering club state. */
    uint32_t w=DISPLAY+0xba95eu+8;wr16(g_mem,w,0x7dc1);frame(1,0);frame(0,0);assert(competitions==1&&calendars==0&&slots[1][14]==123);
    wr16(g_mem,w,0x7dc0);frame(1,0);frame(0,0);assert(mode==6&&slots[1][14]==123);
    /* Native sixth tab must reset Last Match view before Next Match builds. */
    wr16(g_mem,w,0x1f);wr32(g_mem,w+0x40,6);frame(1,0);slots[1][4]=3;frame(0,0);assert(mode==5);
    wr16(g_mem,w,1000);frame(1,0);wr16(g_mem,w,0);
    frame(1,102);assert(callbacks[depth][0]==0x123456);wr32(g_mem,TOP,rd32(g_mem,rd32(g_mem,TOP)+0x1f4));depth--;
    unwind_at=0x454900;frame(0,0);assert(rt_unwinding&&!club_team_context(7));rt_unwinding=0;unwind_at=0;
    pop();assert(!depth&&closed==5);
    youth_club_open(CLUB,CLUB_U14);frame(1,100);categories=0;unsigned before_inputs=inputs;
    frame(1,0);assert(cpu.eax==0xfffffffeu&&inputs==before_inputs);pop();categories=4;pop();
    youth_club_open(CLUB,CLUB_FIRST);assert(callbacks[1][0]==0x454900); /* no leaked youth wrapper */
    categories=0;unsigned before=depth;youth_club_open(CLUB,CLUB_U14);assert(depth==before);
    /* Academy categories use the same existing renderer with scoped opening,
     * and retain the auxiliary screen if the native opening call declines. */
    uint32_t nation=0x900000;wr32(g_mem,0xae23b4,CLUB);wr32(g_mem,0xae235c,1);
    wr32(g_mem,0xae23a8,nation);wr32(g_mem,0xae2350,1);wr32(g_mem,CLUB+0x53,nation);
    strcpy(win_str(nation+4),"Italy");strcpy(win_str(CLUB+4),"Ponte 2000");
    decline_academy=1;cpu.esp=STACK;wr32(g_mem,STACK+4,CLUB);f_00453d60();assert(academy_opened==1&&!native_opened&&!club_team_context(7));
    decline_academy=0;unsigned academy_depth=depth;
    youth_club_open(CLUB,CLUB_JUNIORES);assert(depth==academy_depth+1&&!club_team_context(7));
    frame(0,0);pop();
    strcpy(win_str(CLUB+4),"Milan");cpu.esp=STACK;wr32(g_mem,STACK+4,CLUB);f_00453d60();assert(academy_opened==1&&native_opened==1);
    youth_tactics_reset();club_teams_reset();free(g_mem);
    puts("Native youth screens: distinct flagged editors, bound pushes, duplicate rejection, concurrent channel scopes, original renderers, results/table and senior isolation passed");
}
