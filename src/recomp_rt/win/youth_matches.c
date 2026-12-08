/* Native youth fixture dispatch through the original full match engine.
 * Evidence and limits: docs/youth-match-engine.md. Original fixture ID -2 is
 * the original's detached fixture convention; native fixture identity/results
 * stay in youth_leagues. No senior fixture manager/result apply is invoked. */
#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_runtime.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include "youth_matches.h"
#include "roster_slots.h"
#include "youth_settings.h"
#include "season_records.h"
#include <stdlib.h>
#define ENGINE_SIZE 0xf63bu
#define FIXTURE_SIZE 0x4fu
#define MATCH_DAY 0xb67dc8u
#define STORE 0xde1d08u
static uint32_t active_engine,active_fixture;
static uint32_t assigned_coach(uint32_t club,unsigned team,uint32_t fallback)
{
 uint32_t assistant=rd32(g_mem,club+0xd3);
 if(assistant && rd32(g_mem,assistant+0x69) && club_staff_team(rd32(g_mem,club),rd32(g_mem,assistant))==team)return assistant;
 uint32_t data=rt_club_coach_data(club,0),count=rt_club_coach_capacity(club);
 for(uint32_t i=0;data && i<count;i++){
  uint32_t staff=rd32(g_mem,data+i*4);
  if(staff && rd32(g_mem,staff+0x39)==club && rd32(g_mem,staff+0x69) && club_staff_team(rd32(g_mem,club),rd32(g_mem,staff))==team)return staff;
 }
 return fallback;
}
static int dispatching,roster_violation;
static uint32_t match_players[2][20],match_clubs[2];
static uint32_t *pick_candidates,pick_club;static size_t pick_count;
static size_t candidates(uint32_t club,uint32_t *out,size_t room)
{if(club!=pick_club)return 0;for(size_t i=0;out && i<pick_count && i<room;i++)out[i]=pick_candidates[i];return pick_count;}
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *a)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,a);if(!rt_unwinding)cpu=saved;return v;}
static uint32_t club_ptr(uint32_t id)
{
 uint32_t b=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u);
 if(!b || (uint64_t)nn*2>n || id>=n-2*nn || (uint64_t)b+((uint64_t)id+1)*0x245>UINT32_MAX)return 0;
 uint32_t p=b+id*0x245;return rd32(g_mem,p)==id?p:0;
}
uint32_t youth_matches_today(void)
{
 unsigned y=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u);if(y<2 || y>32765)return UINT32_MAX;
 uint32_t start=youth_date(y,1,1);return day<youth_date(y+1,1,1)-start?start+day:UINT32_MAX;
}
static int available(uint32_t club,uint32_t person,unsigned team)
{
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 if(!academy_player_eligible(club,team,person))return 0;
 if(!base || person<base || (person-base)%110 || (person-base)/110>=n || !rd32(g_mem,person+0x61))return 0;
 uint32_t id=rd32(g_mem,person);if(id!=(person-base)/110 || club_team_matches(rd32(g_mem,club),id,team,(int16_t)rd16(g_mem,person+0x18))!=1)return 0;
 uint32_t d=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);int found=0;
 for(uint32_t i=0;i<cap;i++)if(rd32(g_mem,d+i*4)==person){found=1;break;}
 if(!found)return 0;
 uint32_t a[]={person};
 /* Same loan-owner exclusion as original squad availability 0x45cc3a..0x45cc6d. */
 uint32_t contract=rd32(g_mem,0xae1050u);
 if(invoke(0x4cf6d0u,contract,1,a)){
  uint32_t main=invoke(0x4cf5a0u,contract,1,a);
  if(rt_unwinding || (main && rd32(g_mem,main+4)==rd32(g_mem,club)))return 0;
 }
 if(rt_unwinding)return 0;
 if((invoke(0x62c400u,rd32(g_mem,0xb63d28u),1,a)&255)==2 || rt_unwinding)return 0;
 uint32_t away[]={person,0xae2c90u,club,0,0};return !invoke(0x7757d0u,rd32(g_mem,0xb74318u),5,away) && !rt_unwinding;
}
typedef struct {
 uint32_t club,players[20],classic[50];
 uint8_t record[YOUTH_SELECTION_SIZE],undo[YOUTH_SELECTION_SIZE];
 uint8_t *block;int undo_valid,saved,cache_changed;
} Prepared;
static int snapshot(Prepared *p,uint32_t club,unsigned team)
{
 p->club=club;YouthTactics *s=youth_tactics_get(rd32(g_mem,club),team,1);if(!s)return 0;
 if(s->tactic){p->block=malloc(YOUTH_TACTIC_SIZE);if(!p->block)return 0;memcpy(p->block,s->tactic,YOUTH_TACTIC_SIZE);}
 memcpy(p->record,s->record,YOUTH_SELECTION_SIZE);memcpy(p->undo,s->undo,YOUTH_SELECTION_SIZE);p->undo_valid=s->undo_valid;p->saved=1;return 1;
}
static void rollback(Prepared *p,unsigned team)
{
 if(!p->saved)return;
 YouthTactics *s=youth_tactics_get(rd32(g_mem,p->club),team,0);if(!s)return;
 memcpy(s->record,p->record,YOUTH_SELECTION_SIZE);memcpy(s->undo,p->undo,YOUTH_SELECTION_SIZE);s->undo_valid=p->undo_valid;
 free(s->tactic);s->tactic=p->block;p->block=NULL;
}
static int prepare(Prepared *p,unsigned team)
{
 uint32_t store=rd32(g_mem,STORE),club=p->club;int ready=1;
 for(unsigned i=0;i<20;i++){
  uint32_t a[]={club,i,team};p->players[i]=invoke(0x8968f0u,store,3,a);
  if(p->players[i] && !available(club,p->players[i],team))p->players[i]=0;
  if(rt_unwinding)return 0;
  if(i<11 && !p->players[i])ready=0;
 }
 /* Complete human selections are preserved. An incomplete XI is repicked
  * from that youth category only, with the saved formation and real players. */
 if(!ready){
  uint32_t a[]={club,team},block=invoke(0x896660u,store,2,a);if(!block || rt_unwinding)return 0;
  uint16_t masks[11];for(unsigned i=0;i<11;i++)masks[i]=rd16(g_mem,block+0x12d+i*2);
  uint32_t roster=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);
  uint32_t *pool=cap?malloc((size_t)cap*sizeof *pool):NULL;if(cap && !pool)return 0;
  size_t n=0;for(uint32_t i=0;i<cap;i++){uint32_t p=rd32(g_mem,roster+4*i);if(p && available(club,p,team))pool[n++]=p;if(rt_unwinding)break;}
  if(rt_unwinding){free(pool);return 0;}
  pick_candidates=pool;pick_count=n;pick_club=club;
  Pick pick;int count=picker_compute_from(club,team,1,masks,0,candidates,&pick);
  pick_candidates=NULL;pick_count=0;pick_club=0;free(pool);
  if(!rt_unwinding && count>=11){for(unsigned i=0;i<20;i++)p->players[i]=i<(unsigned)pick.slots?pick.staff[i]:0;}
  else count=0;
  picker_destroy(&pick);if(!count || rt_unwinding)return 0;
 }
 unsigned selected=0,overage=0,younger=0;
 int year=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u),season=day>=181+(year%4==0&&(year%100!=0||year%400==0))?year:year-1;
 for(unsigned i=0;i<20;i++){
  if(p->players[i] && !available(club,p->players[i],team))return 0;
  if(p->players[i] && team==CLUB_JUNIORES && rd16(g_mem,p->players[i]+18)<season-18 && ++overage>academy_juniores_overage_limit())return 0;
  if(p->players[i] && (team==CLUB_ACADEMY_U14||team==CLUB_ACADEMY_U15) && rd16(g_mem,p->players[i]+18)==season-12 && ++younger>5)return 0;
  if(rt_unwinding || (i<11 && !p->players[i]))return 0;
  for(unsigned j=0;p->players[i] && j<i;j++)if(p->players[j]==p->players[i])return 0;
  selected+=p->players[i]!=0;
 }
 if(selected<11)return 0;
 YouthTactics *s=youth_tactics_get(rd32(g_mem,club),team,0);if(!s)return 0;
 for(unsigned i=0;i<20;i++)youth_record_put(s->record,2+4*i,p->players[i]?rd32(g_mem,p->players[i]):UINT32_MAX);
 s->undo_valid=0;
 uint32_t captain=youth_record_id(s->record,0x52);int found=0;for(unsigned i=0;i<11;i++)if(rd32(g_mem,p->players[i])==captain)found=1;
 if(!found)youth_record_put(s->record,0x52,rd32(g_mem,p->players[1]));
 return 1;
}
static void restrict_cache(Prepared *p)
{
 for(unsigned i=0;i<50;i++){p->classic[i]=rd32(g_mem,p->club+0xd7+i*4);wr32(g_mem,p->club+0xd7+i*4,i<20?p->players[i]:0);}
 p->cache_changed=1;
}
static int busy_on_date(uint32_t group,unsigned team,uint32_t club,uint32_t today)
{
 const YouthLeague *l=youth_league(group);if(!l)return 1;
 for(unsigned r=0;r<youth_league_rounds(group);r++)for(unsigned p=0;p<(l->count+1)/2;p++){
  YouthFixture f;if(youth_league_fixture(group,team,r,p,&f) && f.played && f.played_date==today && (f.home==club || f.away==club))return 1;
 }
 return 0;
}
int youth_matches_play(const YouthFixture *fixture)
{
 if(rt_unwinding)return YOUTH_MATCH_FAILED;
 if(!fixture || !options_bool(OPT_YOUTH_LEAGUES) || fixture->team>=CLUB_ACADEMY_U13)return YOUTH_MATCH_WAIT;
 uint32_t today=youth_matches_today();YouthFixture f;
 if(!fixture || today==UINT32_MAX || !youth_league_fixture(fixture->group,fixture->team,fixture->round,fixture->pair,&f) || f.home!=fixture->home || f.away!=fixture->away || f.date!=fixture->date || f.played || f.date>today)return YOUTH_MATCH_WAIT;
 if(today<youth_date(youth_leagues_season(),7,1) || today>=youth_date(youth_leagues_season()+1,7,1))return YOUTH_MATCH_WAIT;
 if(dispatching || active_engine || rd32(g_mem,MATCH_DAY) || busy_on_date(f.group,f.team,f.home,today) || busy_on_date(f.group,f.team,f.away,today))return YOUTH_MATCH_BUSY;
 uint32_t home=club_ptr(f.home),away=club_ptr(f.away);if(!home || !away || home==away || !rd32(g_mem,STORE))return YOUTH_MATCH_FAILED;
 /* Restored schedules may predate the playable-club filter. Never start the
  * engine for those entrants, even when sync reused the same saved season. */
 if(!youth_club_playable(home) || !youth_club_playable(away) || !youth_category_enabled_for(home,f.team) || !youth_category_enabled_for(away,f.team))return YOUTH_MATCH_WAIT;
 dispatching=1;roster_violation=0;
 Prepared sides[2]={{0}};uint32_t engine=0,guest_fixture=0;int context=0,constructed=0,view=0,result=YOUTH_MATCH_FAILED;
 if(!snapshot(sides,home,f.team) || !snapshot(sides+1,away,f.team))goto done;
 if(!youth_context_begin(home,away,f.team))goto done;
 context=1;
 if(!prepare(sides,f.team) || !prepare(sides+1,f.team)){result=YOUTH_MATCH_SHORT;goto done;}
 restrict_cache(sides);restrict_cache(sides+1);
 if(!rt_club_roster_match_begin(home,away))goto done;
 view=1;for(unsigned side=0;side<2;side++){match_clubs[side]=sides[side].club;memcpy(match_players[side],sides[side].players,sizeof match_players[side]);}
 guest_fixture=rt_alloc_zero(FIXTURE_SIZE);engine=rt_alloc_zero(ENGINE_SIZE);active_engine=engine;active_fixture=guest_fixture;
 wr32(g_mem,guest_fixture,UINT32_MAX-1);wr32(g_mem,guest_fixture+4,UINT32_MAX);
 wr32(g_mem,guest_fixture+0xc,f.home);wr32(g_mem,guest_fixture+0x10,f.away);wr32(g_mem,guest_fixture+0x1c,home);wr32(g_mem,guest_fixture+0x20,away);
 wr16(g_mem,guest_fixture+0x28,rd16(g_mem,0xae2c92u));wr16(g_mem,guest_fixture+0x2a,rd16(g_mem,0xae2c90u));wr16(g_mem,guest_fixture+0x2e,UINT16_MAX);
 wr8(g_mem,guest_fixture+0x3a,2);wr8(g_mem,guest_fixture+0x40,1);wr8(g_mem,guest_fixture+0x41,1);
 for(unsigned i=0x45;i<=0x4c;i++)wr8(g_mem,guest_fixture+i,255);
 wr16(g_mem,guest_fixture+0x4d,0x59); /* nine bench places, five substitutions */
 invoke(0x6b7e50u,engine,0,NULL);if(rt_unwinding)goto done;constructed=1;
 uint32_t init[]={guest_fixture,0,0,0};uint32_t ok=invoke(0x6b7f20u,engine,4,init)&255;
 if(!ok || rt_unwinding || roster_violation || rd8(g_mem,engine)!=0)goto done; /* no quick/reputation fallback */
 uint32_t step[]={UINT32_MAX};unsigned status=0;
 for(unsigned i=0;i<32;i++){status=invoke(0x6b98c0u,engine,1,step)&255;if(rt_unwinding || roster_violation || status==2 || status==8)break;}
 if(status!=2 || rt_unwinding || roster_violation)goto done;
 unsigned h=rd8(g_mem,guest_fixture+0x43),a=rd8(g_mem,guest_fixture+0x44);if(h>99 || a>99)goto done;
 invoke(0x6b97a0u,engine,0,NULL);constructed=0;if(rt_unwinding)goto done;
 if(!youth_league_record_on(&f,h,a,today))rt_fatal("cannot save completed youth match");
 result=YOUTH_MATCH_PLAYED;
 done:
 if(constructed && !rt_unwinding)invoke(0x6b97a0u,engine,0,NULL);
 if(context)youth_context_end();
 if(view)rt_club_roster_match_end();
 for(unsigned side=0;side<2;side++){
  Prepared *p=sides+side;if(p->cache_changed)for(unsigned i=0;i<50;i++)wr32(g_mem,p->club+0xd7+i*4,p->classic[i]);
  if(result!=YOUTH_MATCH_PLAYED)rollback(p,f.team);
  free(p->block);
 }
 active_engine=active_fixture=0;dispatching=roster_violation=0;memset(match_players,0,sizeof match_players);memset(match_clubs,0,sizeof match_clubs);
 if(engine)rt_free(engine);
 if(guest_fixture)rt_free(guest_fixture);
 return result;
}
/* 0x6db500 normally chooses a human/private bank or runs the binary first/
 * reserve AI picker. For our exact active fixture, retain its field layout and
 * invoke the original manual placement (0x6dbb80) with the youth selection. */
void o_006db500(void);
RT_WRAP(006db500,youth_match_team_init)
{
 uint32_t engine=rt_arg(0),club=rt_arg(5),opponent=rt_arg(6),fixture=rt_arg(7);unsigned team=youth_context_team(club);
 if(!active_engine || engine!=active_engine || fixture!=active_fixture || !team){
  o_006db500();
  season_records_team_pick_log(club,opponent,fixture);
  return;
 }
 uint32_t self=cpu.ecx,manager=rt_arg(1),players=rt_arg(3),side=rt_arg(4),out=rt_arg(8);
 manager=assigned_coach(club,team,manager);
 if(side>1 || !players || !out){rt_ret_stdcall(0,9);return;}
 uint32_t data=manager?rd32(g_mem,manager+0x69):0;
 wr32(g_mem,self+0x1b,manager);wr32(g_mem,self+0x1f,data);wr32(g_mem,self+0x23,players);wr32(g_mem,self+0x27,rt_arg(2));
 wr8(g_mem,self+0x18,(uint8_t)side);wr8(g_mem,self+0x19,0);wr8(g_mem,self+0x1a,3);
 wr32(g_mem,self+0x12,engine);wr32(g_mem,self+0x2f,club);wr32(g_mem,self+0x33,opponent);wr32(g_mem,self+0x37,fixture);wr32(g_mem,self+0x3b,0);
 wr32(g_mem,self+6,0);wr32(g_mem,self+0xa,0);wr32(g_mem,self+0xe,0);
 for(unsigned i=0;i<3;i++)wr16(g_mem,self+2*i,data?rd16(g_mem,data+(i==0?10:i==1?8:12)):10);
 uint32_t block=engine+0x91e2+side*YOUTH_TACTIC_SIZE;wr32(g_mem,self+0x2b,block);
 uint32_t args[]={club,team};uint32_t tactic=invoke(0x896660u,rd32(g_mem,STORE),2,args);if(rt_unwinding)return;
 if(!tactic){rt_ret_stdcall(0,9);return;}memcpy(g_mem+block,g_mem+tactic,YOUTH_TACTIC_SIZE);
 uint32_t count=invoke(0x6dbb80u,self,0,NULL)&255;if(rt_unwinding)return;
 wr8(g_mem,out,(uint8_t)count);unsigned bench=count>11?count-11:0;if(bench>5)bench=5;wr8(g_mem,self+0x17,(uint8_t)bench);
 uint32_t copy[]={club,self+0x3f,team};invoke(0x8983f0u,rd32(g_mem,STORE),3,copy);
 if(!rt_unwinding){
  rt_ret_stdcall(count,9);
  if(count<11)season_records_team_pick_log(club,opponent,fixture);
 }
}
/* Every later substitution must stay within the approved match-day squad,
 * even if an original AI path tries to select another roster/virtual row. */
void o_006e0d00(void);
RT_WRAP(006e0d00,youth_match_player_placement)
{
 uint32_t self=cpu.ecx;
 if(!active_engine || rd32(g_mem,self+0x12)!=active_engine){o_006e0d00();return;}
 uint32_t club=rd32(g_mem,self+0x2f),person=rt_arg(1);int allowed=0;
 for(unsigned side=0;side<2;side++)if(club==match_clubs[side])for(unsigned i=0;i<20;i++)if(person && person==match_players[side][i])allowed=1;
 if(!allowed || rt_arg(0)>=20){roster_violation=1;rt_ret_stdcall(0,3);return;}
 o_006e0d00();
}
/* Cover direct AI calls to MATCH_PLAYER::init too, not just the manager's
 * placement helper. A rejected attempt invalidates the entire result. */
void o_006eaea0(void);
RT_WRAP(006eaea0,youth_match_player_init)
{
 if(!active_engine || rt_arg(0)!=active_engine){o_006eaea0();return;}
 uint32_t person=rt_arg(1),side=rt_arg(2);int allowed=0;
 uint32_t first=active_engine+0x4796+side*0x22d8,row=cpu.ecx;
 if(side<2 && rt_arg(3)<20 && row>=first && (row-first)%0x1be==0 && row-first<20*0x1be)for(unsigned i=0;i<20;i++)if(person && person==match_players[side][i])allowed=1;
 if(!allowed){roster_violation=1;rt_ret_stdcall(0,5);return;}
 o_006eaea0();
}
void o_006d1cc0(void);
RT_WRAP(006d1cc0,youth_skip_senior_reputation)
{if(active_engine && rt_arg(0)==active_engine){rt_ret_cdecl(0);return;}o_006d1cc0();}
void o_006d4a20(void);
RT_WRAP(006d4a20,youth_skip_senior_referee_record)
{if(active_engine && cpu.ecx==active_engine){rt_ret_stdcall(0,0);return;}o_006d4a20();}
void youth_matches_day(void)
{
 if(rt_unwinding || rd32(g_mem,MATCH_DAY) || active_engine || !youth_leagues_sync())return;
 uint32_t today=youth_matches_today();if(today==UINT32_MAX || today%7!=5)return;
 for(uint32_t g=0;g<youth_leagues_count() && !rt_unwinding;g++){
  const YouthLeague *l=youth_league(g);uint8_t busy[CLUB_TEAMS-CLUB_U20][16]={{0}};
  unsigned active=0;
  for(unsigned i=0;i<l->count;i++){uint32_t club=club_ptr(l->clubs[i]);if(club && youth_club_playable(club))active++;}
  if(active<2)continue; /* Old saves can contain entire inactive groups. */
  for(unsigned t=CLUB_U20;t<CLUB_TEAMS && !rt_unwinding;t++)for(unsigned r=0;r<youth_league_rounds(g) && !rt_unwinding;r++)for(unsigned p=0;p<(l->count+1)/2 && !rt_unwinding;p++){
   YouthFixture f;if(!youth_league_fixture(g,t,r,p,&f) || f.played || f.date>today)continue;
   uint32_t home=club_ptr(f.home),away=club_ptr(f.away);
   if(!home || !away || !youth_club_playable(home) || !youth_club_playable(away) || !youth_category_enabled_for(home,t) || !youth_category_enabled_for(away,t) || t>=CLUB_ACADEMY_U13)continue;
   unsigned h=0,a=0;while(h<l->count && l->clubs[h]!=f.home)h++;while(a<l->count && l->clubs[a]!=f.away)a++;
   if(h==l->count || a==l->count || busy[t-CLUB_U20][h] || busy[t-CLUB_U20][a])continue;
   busy[t-CLUB_U20][h]=busy[t-CLUB_U20][a]=1;
   (void)youth_matches_play(&f);
  }
 }
}
