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
static int creating;
int season_change_is_creating(void){return creating;}
int options_bool(OptionId id){(void)id;return 1;}
int options_enum(OptionId id){(void)id;return 4;}
static uint32_t clock_date,play_calls,play_value=UINT32_MAX;
uint32_t youth_matches_today(void){return clock_date;}
int youth_matches_play(const YouthFixture *f){(void)f;play_calls++;return YOUTH_MATCH_SHORT;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static uint32_t slots[20],heap=0x100000,names,dates,buttons,unwind_at;
enum {CLUBS=0x20000,NATIONS=0x40000};
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=n+16;assert(heap<0x200000);return p;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==unwind_at){rt_unwinding=1;cpu.esp=0x777;cpu.eax=0xabc;return 0;}
 switch(fn){
 case 0x600c90:return 1;
 case 0x7ff010:assert(a[0]<20);return slots[a[0]];
 case 0x7ff270:assert(a[0]<20);slots[a[0]]=a[1];return 1;
 case 0x55fba0:assert(n==11);return 1;
 case 0x8040a0:assert(n==11 && (a[9]==0x7d75 || a[9]==0x7d8b));if(a[9]==0x7d8b)play_value=a[10];buttons++;return 1;
 case 0x804100:assert(n==9);if(a[6]==3)names++;else if(win_str(a[8])[2]=='/')dates++;return 1;
 case 0x542100:assert(n==6);snprintf(win_str(a[2]),a[3],"Club %u",rd32(g_mem,a[0]));return 1;
 default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
}
int main(void)
{
 clock_date=youth_date(2026,7,1);
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae23b4,CLUBS);wr32(g_mem,0xae235c,22);wr32(g_mem,0xae23a8,NATIONS);wr32(g_mem,0xae2350,2);
 wr32(g_mem,NATIONS,0);wr32(g_mem,NATIONS+0x122,1);wr16(g_mem,0xae2c92,2026);wr16(g_mem,0xae2c90,181);
 for(unsigned i=0;i<22;i++){uint32_t c=CLUBS+i*0x245;wr32(g_mem,c,i);wr32(g_mem,c+0x53,i<17?NATIONS:NATIONS+0x122);}
 wr32(g_mem,0xae23d0,0x50000);wr32(g_mem,0xadadf8,1);wr32(g_mem,0xadadfc,0x60000);wr32(g_mem,0x60000,0x70000);
 for(unsigned i=0;i<18;i++)wr32(g_mem,CLUBS+i*0x245+0x57,0x50000);
 creating=1;assert(!youth_leagues_sync() && youth_leagues_count()==0);creating=0;
 assert(youth_team_for_club(CLUBS,13)==CLUB_U14);
 assert(youth_team_for_club(CLUBS+18*0x245,13)==CLUB_RESERVES);
 assert(youth_leagues_sync() && youth_leagues_count()==3 && youth_league_find(18)==YOUTH_NO_GROUP);
 assert(!youth_leagues_ui_build(CLUBS,CLUB_U20,0,100));
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(dates==12 && names==24 && buttons==1);
 slots[14]=1;names=dates=buttons=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(dates==4 && names==8 && buttons==1);
 slots[14]=999;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,3,100));assert(slots[14]==0);
 YouthFixture f;int got=0;for(unsigned p=0;p<5;p++)if(youth_league_fixture(0,CLUB_U20,0,p,&f)){got=1;break;}
 assert(got && youth_league_record(&f,2,0));assert(youth_leagues_sync());YouthStanding table[16];assert(youth_league_table(0,CLUB_U20,table)==9 && table[0].points==3);
 clock_date=youth_date(2026,12,1);slots[14]=0;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(play_value!=UINT32_MAX);
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,0) && !play_calls);
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,1) && play_calls==1);
 assert(youth_leagues_ui_build(CLUBS,CLUB_U20,3,100));
 assert(youth_leagues_ui_input(CLUBS,CLUB_U20,0x7d8b,play_value,1) && play_calls==1); /* stale calendar widget */
 /* A new July creates next season's schedule, without phantom results. */
 wr16(g_mem,0xae2c92,2027);assert(youth_leagues_sync());assert(youth_league_table(0,CLUB_U20,table)==9 && !table[0].played);
 unwind_at=0x542100;assert(youth_leagues_ui_build(CLUBS,CLUB_U20,2,100));assert(rt_unwinding && cpu.esp==0x777 && cpu.eax==0xabc);
 youth_leagues_reset();free(g_mem);puts("youth calendar/table UI: database boundary, national groups, pagination, names, no phantom results, rollover and unwind passed");
}
