#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include "youth_leagues_ui.h"
#include "youth_matches.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static int creating,categories=4,youth_enabled=1;
int season_start_year(void){return 2026;}
int season_change_is_creating(void){return creating;}
int options_bool(OptionId id){(void)id;return youth_enabled;}
int options_enum(OptionId id){(void)id;return categories;}
static uint32_t clock_date,play_calls,play_value=UINT32_MAX;
uint32_t youth_matches_today(void){return clock_date;}
int youth_matches_play(const YouthFixture *f){(void)f;play_calls++;return YOUTH_MATCH_SHORT;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static unsigned grid_kind;
static uint32_t slots[20],heap=0x100000,names,dates,buttons,unwind_at;
enum {CLUBS=0x20000,NATIONS=0x40000};
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=n+16;assert(heap<0x200000);return p;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==unwind_at){rt_unwinding=1;cpu.esp=0x777;cpu.eax=0xabc;return 0;}
 switch(fn){
 case 0x5e5cd0:assert(n==1&&a[0]==3);return 18;
 case 0x600c90:return 1;
 case 0x7ff010:assert(a[0]<20);return slots[a[0]];
 case 0x7ff270:assert(a[0]<20);slots[a[0]]=a[1];return 1;
 case 0x55f990:assert(n==18 && a[0]==1 && a[7]==0x30 && !a[15]);return 1;
 case 0x803fd0:assert(n==11&&a[2]==780&&a[3]==a[1]+35&&a[4]==2&&a[6]==12&&a[7]==3);return 1;
 case 0x55fba0:assert(n==11);grid_kind=a[4];if(a[6]>1&&(a[4]==6||a[4]==11)){assert(a[3]<=519 && a[8]==2);if(a[4]==6){static const uint8_t native[]={5,10,2,1,12,3};assert(!memcmp(g_mem+a[5],native,6)&&a[1]==165);}else{static const uint8_t native[]={4,2,16,0,4,4,4,4,4,4,4};assert(!memcmp(g_mem+a[5],native,11)&&a[1]==165);}}return 1;
 case 0x8040a0:assert(n==11 && (a[9]==0x7d75 || a[9]==0x7d8b || a[9]==0x7d5 || a[9]==0x7de3));if(a[9]==0x7d5){if(!strncmp(win_str(a[8]),"Club ",5))names++;return 1;}if(a[9]==0x7de3){if(a[1]==0&&a[6]==1&&a[4]==0x001f)dates++;return 1;}if(a[9]==0x7d8b)play_value=a[10];buttons++;return 1;
 case 0x804100:assert(n==9);if(grid_kind==11)assert(!(a[2]==0&&a[1]<4&&a[4]==0x7bef));if(a[1]>=4&&a[1]<=9&&a[6]==2)assert(a[5]==12||a[1]==4);if(a[1]==0&&a[4]==0x001fu)dates++;else if(!strncmp(win_str(a[8]),"Club ",5))names++;return 1;
 case 0x542100:assert(n==6);snprintf(win_str(a[2]),a[3],"Club %u",rd32(g_mem,a[0]));return 1;
 default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
}
int main(void)
{
 clock_date=youth_date(2026,7,1);
 g_mem=calloc(1,0x1000000);assert(g_mem);wr16(g_mem,0xae317e,0x7bef);wr16(g_mem,0xaebe04,0x001f);wr16(g_mem,0xae3192,0x4008);wr32(g_mem,0xae23b4,CLUBS);wr32(g_mem,0xae235c,22);wr32(g_mem,0xae23a8,NATIONS);wr32(g_mem,0xae2350,2);
 wr32(g_mem,NATIONS,0);wr32(g_mem,NATIONS+0x122,1);g_mem[NATIONS+0x11c]=2;g_mem[NATIONS+0x122+0x11c]=2;wr16(g_mem,0xae2c92,2026);wr16(g_mem,0xae2c90,181);
 for(unsigned i=0;i<22;i++){uint32_t c=CLUBS+i*0x245;wr32(g_mem,c,i);wr32(g_mem,c+0x53,i<17?NATIONS:NATIONS+0x122);}
 wr32(g_mem,0xae23d0,0x50000);wr32(g_mem,0xadadf8,1);wr32(g_mem,0xadadfc,0x60000);wr32(g_mem,0x60000,0x70000);
 for(unsigned i=0;i<18;i++)wr32(g_mem,CLUBS+i*0x245+0x57,0x50000);
 creating=1;assert(!youth_leagues_sync() && youth_leagues_count()==0);creating=0;
 assert(youth_team_for_club(CLUBS,13)==CLUB_U14);
 youth_enabled=0;assert(youth_team_for_club(CLUBS,13)==CLUB_FIRST);youth_enabled=1;
 g_mem[NATIONS+0x11c]=1;assert(!youth_club_playable(CLUBS));assert(youth_team_for_club(CLUBS,13)==CLUB_FIRST);g_mem[NATIONS+0x11c]=2;
 assert(youth_team_for_club(CLUBS+18*0x245,13)==CLUB_FIRST);
 wr16(g_mem,0xae2c90,120); /* 1 May: prepare 2026/27, never 2025/26. */
 assert(youth_leagues_sync() && youth_leagues_season()==2026 && youth_leagues_count()==3 && youth_league_find(18)==YOUTH_NO_GROUP);
 wr16(g_mem,0xae2c90,181);
 assert(!youth_leagues_ui_build(CLUBS,CLUB_U20,0,100));
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(dates==16 && names==16 && buttons==0);
 slots[14]=1;names=dates=buttons=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(dates==16 && names==16 && buttons==0);
 slots[14]=999;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,3,100));assert(slots[14]==0);
 YouthFixture f;int got=0;for(unsigned p=0;p<5;p++)if(youth_league_fixture(0,CLUB_U20,0,p,&f)){got=1;break;}
 assert(got && youth_league_record(&f,2,0));
 YouthStanding home_table[16],away_table[16];unsigned hn=youth_league_table_view(0,CLUB_U20,1,home_table),an=youth_league_table_view(0,CLUB_U20,2,away_table);
 assert(hn==an);unsigned hp=0,ap=0;for(unsigned i=0;i<hn;i++){hp+=home_table[i].played;ap+=away_table[i].played;}assert(hp==1&&ap==1);
 assert(!youth_league_table_view(0,CLUB_U20,3,home_table));assert(youth_leagues_sync());YouthStanding table[16];assert(youth_league_table(0,CLUB_U20,table)==9 && table[0].points==3);
 /* Results exclude scheduled fixtures; Next excludes already played ones. */
 YouthFixture own_fixture;int own_found=0;
 for(unsigned round=0;round<youth_league_rounds(0)&&!own_found;round++)for(unsigned pair=0;pair<5;pair++){
  if(youth_league_fixture(0,CLUB_U20,round,pair,&own_fixture)&&(own_fixture.home==0||own_fixture.away==0)&&!own_fixture.played){own_found=1;break;}
 }
 assert(own_found&&youth_league_record(&own_fixture,0,0));slots[14]=0;dates=names=buttons=0;
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,4,100)&&dates==1&&names==1);
 dates=names=buttons=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,5,100)&&dates==0&&names==2); /* preview has two club links, no calendar-date cell */
 clock_date=youth_date(2026,12,1);slots[14]=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(play_value!=UINT32_MAX);
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,0) && !play_calls);
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,1) && play_calls==1);
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,3,100));
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,1) && play_calls==1); /* stale calendar widget */
 /* U14 must not expose or dispatch Play with only U20 enabled. */
 categories=1;names=dates=buttons=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U14,2,100));assert(!dates && !buttons);
 assert(youth_leagues_ui_input(CLUBS,CLUB_U14,0x7d8b,play_value,1) && play_calls==1);
 categories=4;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));categories=0;
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,1) && play_calls==1);categories=4;
 /* A restored non-playable club cannot expose a manual calendar. */
 names=dates=buttons=0;assert(youth_leagues_ui_build(CLUBS+18*0x245,CLUB_U20,2,100));assert(!dates && !buttons);
 /* Old saved groups keep their completed history, but do not offer games
  * against an inactive opponent after same-season synchronization. */
 YouthEntrant old_entrants[]={{0,0},{18,0}};assert(youth_leagues_begin(2026,old_entrants,2));
 assert(youth_league_fixture(0,CLUB_U20,0,0,&f) && youth_league_record(&f,2,0));
 uint32_t bytes=youth_leagues_tail_size();uint8_t *saved=malloc(bytes);assert(saved);youth_leagues_tail_write(saved);youth_leagues_reset();assert(youth_leagues_tail_read(saved,bytes,0));free(saved);
 assert(youth_leagues_sync());names=dates=buttons=0;slots[14]=0;
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(dates==1 && names==1 && buttons==0);
 assert(youth_league_table(0,CLUB_U20,table)==2 && table[0].points==3);
 /* A new July creates next season's schedule, without phantom results. */
 wr16(g_mem,0xae2c92,2027);assert(youth_leagues_sync());assert(youth_league_table(0,CLUB_U20,table)==9 && !table[0].played);
 unwind_at=0x542100;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(rt_unwinding && cpu.esp==0x777 && cpu.eax==0xabc);
 youth_leagues_reset();free(g_mem);puts("youth calendar/table UI: database boundary, national groups, native scrolling, names, no phantom results, rollover and unwind passed");
}
