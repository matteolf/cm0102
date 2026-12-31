/* Route newly signed Prospect/Youngster contracts after the native signing has
 * completed. Renewals and unsuccessful/deferred offers do not change squads.
 * Native evidence: 0x4cf720, 0x4d01e0 and 0x867ef0 (see research note). */
#include "win.h"
#include "club_teams.h"
#include "youth_runtime.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include "season_change.h"
#include "player_visibility.h"

typedef struct {uint32_t manager,person,club;int arrival,academy;} Signing;
static int readable(uint32_t p){return p>=0x10000u&&p<0xfff00000u;}
static uint32_t call(uint32_t fn,uint32_t manager,uint32_t person)
{
 Cpu saved=cpu;cpu.ecx=manager;uint32_t result=rt_callback(fn,1,&person);
 if(!rt_unwinding)cpu=saved;
 return result;
}
static Signing before(int loan)
{
 Signing s={0};uint32_t terms=rt_arg(0);
 if(season_change_is_creating()||!readable(terms))return s;
 uint32_t id=rd32(g_mem,terms),club=rd32(g_mem,terms+4);
 uint32_t staff=rd32(g_mem,0xae23bcu),clubs=rd32(g_mem,0xae23b4u);
 if(!staff||!clubs||id>=rd32(g_mem,0xae2364u)||club>=rd32(g_mem,0xae235cu))return s;
 s.manager=cpu.ecx;s.person=staff+id*110u;s.club=clubs+club*581u;
 unsigned status=g_mem[terms+0x4f]>>4;
 s.academy=player_academy_locked(s.person);
 if((!s.academy&&status!=5&&status!=6)||!rd32(g_mem,s.person+0x61)||!player_is_visible(s.person))return (Signing){0};
 if(s.academy){
  uint32_t previous=rd32(g_mem,s.person+0x39);unsigned old;
  if(club_youth_only(previous)&&(!club_team_assigned(rd32(g_mem,previous),id,&old)||old<CLUB_JUNIORES)){
   int age=player_exact_age(s.person);unsigned team=CLUB_ACADEMY_U6-(unsigned)(age-5);
   if(!club_team_move(rd32(g_mem,previous),id,team,age))rt_fatal("cannot retain academy origin");
  }
 }
 uint32_t contract=call(loan?0x4cf6d0u:0x4cf5a0u,s.manager,s.person);
 if(rt_unwinding)return s;
 s.arrival=!readable(contract)||rd32(g_mem,contract+4)!=club;
 return s;
}
static void arrived(Signing s,int loan)
{
 if(rt_unwinding||!s.arrival)return;
 uint32_t contract=call(loan?0x4cf6d0u:0x4cf5a0u,s.manager,s.person);
 if(rt_unwinding||!readable(contract)||rd32(g_mem,contract)!=rd32(g_mem,s.person)||
    rd32(g_mem,contract+4)!=rd32(g_mem,s.club))return;
 unsigned status=g_mem[contract+0x4f]>>4;
 if(s.academy&&rd32(g_mem,s.person+0x39)==s.club){
  if(!player_sync_locked_team(s.club,s.person))rt_fatal("cannot retain acquired academy player");
  return;
 }
 if(status!=5&&status!=6)return;
 int age=(int16_t)rd16(g_mem,s.person+0x18);unsigned team=CLUB_RESERVES;
 if(age>=0&&age<20&&youth_club_playable(s.club))
  for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++)
   if(youth_category_enabled_for(s.club,t)&&club_team_eligible(t,age)&&academy_player_eligible(s.club,t,s.person))team=t;
 int ok=club_team_move_guest(s.club,s.person,team);
 if(!rt_unwinding)fprintf(stderr,"recomp: prospect arrival: staff=%u club=%u status=%u age=%d team=%s %s\n",
   rd32(g_mem,s.person),rd32(g_mem,s.club),status,age,club_team_name(team),ok?"assigned":"not assigned");
}
void o_004cf720(void);
RT_WRAP(004cf720, prospect_sign_contract)
{
 Signing s=before(0);if(rt_unwinding)return;
 o_004cf720();if(rt_unwinding||!cpu.eax)return;
 Cpu result=cpu;arrived(s,0);if(!rt_unwinding)cpu=result;
}
void o_004d01e0(void);
RT_WRAP(004d01e0, prospect_sign_loan)
{
 Signing s=before(1);if(rt_unwinding)return;
 o_004d01e0();if(rt_unwinding)return;
 /* The native loan signer has no reliable success return. Verify the stored
  * destination contract and the complete roster through the normal move API. */
 Cpu result=cpu;arrived(s,1);if(!rt_unwinding)cpu=result;
}
