#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_runtime.h"
#include "youth_tactics_ui.h"
#include "youth_leagues.h"
#include "youth_matches.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static int categories=4,leagues_enabled=1;
int options_enum(OptionId id){(void)id;return categories;}
int options_bool(OptionId id){(void)id;return leagues_enabled;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {CLUB=0x20000,AWAY=0x20245,DATA=0x30000,DATA2=0x32000,STAFF=0x100000,STORE=0x600000,STACK=0x800000};
static uint32_t heap=0x900000,fallbacks,promotes,removes,undo_drops,fail_at;
static unsigned legacy[160],ui_slots[20],ui_rows,ui_items;
static int match_view_on;static unsigned placements;
int rt_club_roster_match_begin(uint32_t home,uint32_t away){assert(((home==CLUB && away==AWAY) || (home==AWAY && away==CLUB)) && !match_view_on);match_view_on=1;return 1;}
void rt_club_roster_match_end(void){assert(match_view_on);match_view_on=0;}
void f_006e0d00(void);void f_006eaea0(void);
static unsigned initialized;
static uint32_t assigned_coach_id;
uint32_t rt_club_coach_data(uint32_t club,uint32_t grow){(void)grow;return club==CLUB?0x35000:0;}
uint32_t rt_club_coach_capacity(uint32_t club){return club==CLUB?1:0;}
void o_006eaea0(void){initialized++;rt_ret_stdcall(1,5);}
void o_006e0d00(void){uint32_t self=cpu.ecx,slot=rt_arg(0);uint32_t a[]={rd32(g_mem,self+0x12),rt_arg(1),rd8(g_mem,self+0x18),slot,rt_arg(2)};Cpu saved=cpu;cpu.ecx=rd32(g_mem,self+0x23)+slot*0x1be;rt_callback(0x6eaea0,5,a);cpu=saved;placements++;rt_ret_stdcall(1,3);}
static unsigned injury=UINT32_MAX,loan=UINT32_MAX,mode,constructors,steps,destructors,auto_picks;
static uint32_t guest_fixture,guest_engine,team_count;
static int away_playable=1;
int youth_club_playable(unsigned club){return club!=AWAY || away_playable;}
int youth_leagues_sync(void){return 1;}
int picker_compute_from(uint32_t club,uint32_t team,int kind,const uint16_t *formation,uint32_t viewer,PickerRosterSource source,Pick *pick)
{
 (void)team;(void)kind;(void)formation;(void)viewer;auto_picks++;memset(pick,0,sizeof *pick);
 uint32_t pool[160];size_t n=source(club,pool,160);assert(n<=80);pick->slots=n<16?(int)n:16;
 for(int i=0;i<pick->slots;i++){assert(rd32(g_mem,pool[i])!=loan && rd32(g_mem,pool[i])!=injury);pick->staff[i]=pool[i];}
 return pick->slots;
}
void picker_destroy(Pick *p){(void)p;}
void f_006db500(void);void f_006d1cc0(void);void f_006d4a20(void);
void o_006db500(void){fallbacks++;rt_ret_stdcall(0xabc,9);}
static unsigned pick_logs;
static uint32_t logged_club,logged_opponent,logged_fixture;
void season_records_team_pick_log(uint32_t club,uint32_t opponent,uint32_t fixture)
{pick_logs++;logged_club=club;logged_opponent=opponent;logged_fixture=fixture;}
void o_006d1cc0(void){fallbacks++;rt_ret_cdecl(0xabc);}
void o_006d4a20(void){fallbacks++;rt_ret_stdcall(0xabc,0);}
static uint32_t person(unsigned i);
int picker_pick(uint32_t club,uint32_t team,int kind){(void)club;(void)team;(void)kind;return 1;}

uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=(n+15)&~15u;assert(heap<0xa00000);memset(g_mem+p,0,n);return p;}
void rt_free(uint32_t p){(void)p;}
void rt_fatal(const char *s,...){(void)s;abort();}
uint32_t rt_club_roster_data(uint32_t c,uint32_t n){assert(!n && (c==CLUB || c==AWAY));return match_view_on?c+0xd7:c==CLUB?DATA:DATA2;}
uint32_t rt_club_roster_capacity(uint32_t c){assert(c==CLUB || c==AWAY);return match_view_on?50:80;}
void rt_club_roster_promote(uint32_t c,uint32_t p){(void)c;(void)p;promotes++;}
void f_008968f0(void);
void f_00896c60(void);
void f_00896e90(void);
void f_00896fe0(void);
void f_00897250(void);
void f_008972c0(void);
void f_008973e0(void);
void f_00897590(void);
void f_008976a0(void);
void f_00897760(void);
void f_00897880(void);
void f_00897990(void);
void f_00897bb0(void);
void f_00897dc0(void);
void f_00897ee0(void);
void f_00898040(void);
void f_00898150(void);
void f_008983f0(void);
void f_008984d0(void);
void f_00896660(void);
void f_008967d0(void);
void f_005fbd00(void);
void f_004cbd20(void);
void f_00896a90(void);
void o_008968f0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00896e90(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897250(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_008972c0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008973e0(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00897590(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008976a0(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_00897760(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897880(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897990(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00897bb0(void) { fallbacks++; rt_ret_stdcall(0xabc,5); }
void o_00897dc0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897ee0(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00898040(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00898150(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_008983f0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008984d0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00896660(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_008967d0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_005fbd00(void) { fallbacks++; rt_ret_stdcall(0xabc,1); }
void o_004cbd20(void){legacy[rd32(g_mem,rt_arg(0))]=legacy[rd32(g_mem,rt_arg(0))]==2?1:2;rt_ret_stdcall(1,3);}
void o_00896c60(void){removes++;rt_ret_stdcall(1,4);}
void o_00896fe0(void){undo_drops++;rt_ret_stdcall(1,4);}
void o_00896a90(void){fallbacks++;rt_ret_stdcall(1,4);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==fail_at){rt_unwinding=1;cpu.esp=0x777000;cpu.eax=0xdead;return 0;}
 if(fn==0x7ff010){assert(a[0]<20);return ui_slots[a[0]];}
 if(fn==0x7ff270){assert(a[0]<20);ui_slots[a[0]]=a[1];return 1;}
 if(fn==0x55fba0)return 0x70000;
 if(fn==0x804100)return 0;
 if(fn==0x8040a0){if(a[9]==0x7d7)ui_rows++;return 0x70000;}
 if(fn==0x55f990){ui_items++;assert(n==18);return 0;}
 if(fn==0x53dba0){snprintf(win_str(a[1]),a[2],"Player %u",rd32(g_mem,a[0]));return 1;}
 if(fn==0x4cf6d0)return rd32(g_mem,a[0])==loan?0x700000:0;
 if(fn==0x4cf5a0){uint32_t id=rd32(g_mem,a[0]),p=0x700100;wr32(g_mem,p+4,id/80);return p;}
 if(fn==0x62c400)return rd32(g_mem,a[0])==injury?2:0;
 if(fn==0x7757d0)return 0;
 if(fn==0x6b7e50){constructors++;guest_engine=cpu.ecx;team_count=0;return guest_engine;}
 if(fn==0x6dbb80){
  uint32_t self=cpu.ecx,club=rd32(g_mem,self+0x2f),players=rd32(g_mem,self+0x23);unsigned side=rd8(g_mem,self+0x18),count=0;
  assert(rd32(g_mem,self+0x12)==guest_engine && rd32(g_mem,self+0x37)==guest_fixture);
  if(club==CLUB && youth_context_team(club)==CLUB_U20)assert(rd32(g_mem,self+0x1b)==person(assigned_coach_id));
  assert(rd32(g_mem,self+0x2b)==guest_engine+0x91e2+side*YOUTH_TACTIC_SIZE);
  for(unsigned i=0;i<20;i++){uint32_t q[]={club,i,0};uint32_t p=rt_callback(0x8968f0,3,q);if(p){assert(rd32(g_mem,p)%80>=50);Cpu saved=cpu;cpu.ecx=self;uint32_t args[]={i,p,i};assert(rt_callback(0x6e0d00,3,args)==1);cpu=saved;wr32(g_mem,players+i*0x1beu +0x69,p);count++;}}
  assert(count>=11);team_count++;return 0xa5000000u|count;
 }
 if(fn==0x6b7f20){
  assert(n==4 && a[1]==0 && a[2]==0 && a[3]==0);guest_fixture=a[0];assert(rd32(g_mem,guest_fixture)==UINT32_MAX-1 && !rd32(g_mem,guest_fixture+0x14));
  for(unsigned side=0;side<2;side++){
   uint32_t club=rd32(g_mem,guest_fixture+(side?0x20:0x1c)),other=rd32(g_mem,guest_fixture+(side?0x1c:0x20)),players=guest_engine+0x4796+side*0x22d8;
   for(unsigned i=0;i<11;i++)assert(rd32(g_mem,rd32(g_mem,club+0xd7+i*4))%80>=50);
   uint32_t args[]={guest_engine,0,club+0xd7,players,side,club,other,guest_fixture,guest_engine+0xf630+side};
   Cpu saved=cpu;cpu.ecx=guest_engine+0x9032+side*0xd0;rt_callback(0x6db500,9,args);if(rt_unwinding)return 0;cpu=saved;
  }
  if(mode==1)return 0xa5000000u;
  wr8(g_mem,guest_engine,mode==2?1:0);return 0xa5000001u;
 }
 if(fn==0x6b98c0){
  assert(n==1 && a[0]==UINT32_MAX);steps++;
  if(mode==4){Cpu saved_placement=cpu;cpu.ecx=guest_engine+0x9032;uint32_t invalid[]={0,person(0),0};unsigned before_placement=placements;assert(rt_callback(0x6e0d00,3,invalid)==0 && placements==before_placement);uint32_t direct[]={guest_engine,person(0),0,0,0};unsigned before_init=initialized;assert(rt_callback(0x6eaea0,5,direct)==0 && initialized==before_init);cpu=saved_placement;return 2;}if(mode==3)return 0;
  if(steps%2)return 0;
  uint32_t rep[]={guest_engine};rt_callback(0x6d1cc0,1,rep);Cpu saved=cpu;cpu.ecx=guest_engine;rt_callback(0x6d4a20,0,NULL);cpu=saved;
  wr8(g_mem,guest_fixture+0x43,2);wr8(g_mem,guest_fixture+0x44,1);return 2;
 }
 if(fn==0x6b97a0){destructors++;
  if(team_count==2)for(unsigned side=0;side<2;side++){uint32_t args[]={rd32(g_mem,guest_fixture+(side?0x20:0x1c)),guest_engine+0x9032+side*0xd0+0x3f,0};rt_callback(0x8984d0,3,args);}
  return 0;
 }
 if(fn==0x600c90)return 1;
 if(fn==0x4cc130)return legacy[rd32(g_mem,a[0])];
 if(fn==0x896570){assert(n==2);return 0x500000+(a[0]%3)*YOUTH_TACTIC_SIZE;}
 Cpu saved=cpu;cpu.esp-=4*(uint32_t)(n+1);uint32_t frame=cpu.esp;
 wr32(g_mem,frame,0xdeadbeef);for(int i=0;i<n;i++)wr32(g_mem,frame+4+4*(uint32_t)i,a[i]);
 switch(fn){
case 0x6eaea0:f_006eaea0();break;
case 0x6e0d00:f_006e0d00();break;
case 0x6db500:f_006db500();break;
case 0x6d1cc0:f_006d1cc0();break;
case 0x6d4a20:f_006d4a20();break;
case 0x8968f0:f_008968f0();break;
case 0x896c60:f_00896c60();break;
case 0x896e90:f_00896e90();break;
case 0x896fe0:f_00896fe0();break;
case 0x897250:f_00897250();break;
case 0x8972c0:f_008972c0();break;
case 0x8973e0:f_008973e0();break;
case 0x897590:f_00897590();break;
case 0x8976a0:f_008976a0();break;
case 0x897760:f_00897760();break;
case 0x897880:f_00897880();break;
case 0x897990:f_00897990();break;
case 0x897bb0:f_00897bb0();break;
case 0x897dc0:f_00897dc0();break;
case 0x897ee0:f_00897ee0();break;
case 0x898040:f_00898040();break;
case 0x898150:f_00898150();break;
case 0x8983f0:f_008983f0();break;
case 0x8984d0:f_008984d0();break;
case 0x896660:f_00896660();break;
case 0x8967d0:f_008967d0();break;
case 0x5fbd00:f_005fbd00();break;
case 0x4cbd20:f_004cbd20();break;
case 0x896a90:f_00896a90();break;
default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
 if(rt_unwinding)return 0;
 assert(cpu.esp==frame+(fn==0x6d1cc0?4:4*(uint32_t)(n+1)));uint32_t result=cpu.eax;cpu=saved;return result;
}
static uint32_t person(unsigned i){return STAFF+i*110;}
static void date(uint32_t serial)
{unsigned y,m,d;youth_date_parts(serial,&y,&m,&d);wr16(g_mem,0xae2c92,(uint16_t)y);wr16(g_mem,0xae2c90,(uint16_t)(serial-youth_date(y,1,1)));}
static void verify_cache(void)
{assert(!match_view_on);for(unsigned side=0;side<2;side++)for(unsigned i=0;i<50;i++)assert(rd32(g_mem,(side?AWAY:CLUB)+0xd7+i*4)==person(side*80+i));}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);cpu.esp=STACK;
 /* The sole wrapper delegates ordinary matches once and forwards the original
  * argument values to diagnostics after the callee has consumed the stack. */
 wr32(g_mem,STACK+4,0);wr32(g_mem,STACK+4+5*4,CLUB);
 wr32(g_mem,STACK+4+6*4,AWAY);wr32(g_mem,STACK+4+7*4,0x700000);
 f_006db500();assert(fallbacks==1 && pick_logs==1 && cpu.eax==0xabc && cpu.esp==STACK+40);
 assert(logged_club==CLUB && logged_opponent==AWAY && logged_fixture==0x700000);
 fallbacks=0;cpu.esp=STACK;
 wr32(g_mem,CLUB,0);wr32(g_mem,AWAY,1);wr32(g_mem,0xae23b4,CLUB);wr32(g_mem,0xae235c,2);
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,160);wr32(g_mem,0xde1d08,STORE);wr32(g_mem,STORE+0x5f5,2);wr32(g_mem,STORE+0x5fd,3);
 for(unsigned i=0;i<3;i++)memset(g_mem+0x500000+i*YOUTH_TACTIC_SIZE,(int)i,YOUTH_TACTIC_SIZE);
 for(unsigned i=0;i<160;i++){
  unsigned local=i%80,side=i/80;uint32_t club=side?AWAY:CLUB,p=person(i);wr32(g_mem,p,i);wr32(g_mem,p+0x61,0x400000+i*80);wr32(g_mem,p+0x39,club);
  wr16(g_mem,p+0x18,local<50?25:local<62?19:local<74?17:15);wr32(g_mem,(side?DATA2:DATA)+local*4,p);
  if(local<50)wr32(g_mem,club+0xd7+local*4,p);
  assert(club_team_move(side,i,local<50?CLUB_FIRST:local<62?CLUB_U20:local<74?CLUB_U18:CLUB_U16,rd16(g_mem,p+0x18)));
 }
 YouthEntrant entrants[]={{0,0},{1,0}};assert(youth_leagues_begin(2026,entrants,2));YouthFixture f;
 assert(youth_league_fixture(0,CLUB_U20,0,0,&f));date(f.date);
 /* Disabled manual categories and restored non-playable opponents never
  * allocate the engine or mutate the fixture. */
 YouthFixture disabled;assert(youth_league_fixture(0,CLUB_U14,0,0,&disabled));
 categories=1;assert(youth_matches_play(&disabled)==YOUTH_MATCH_WAIT && !constructors);
 categories=0;assert(youth_matches_play(&f)==YOUTH_MATCH_WAIT && !constructors);
 categories=4;leagues_enabled=0;assert(youth_matches_play(&f)==YOUTH_MATCH_WAIT && !constructors);leagues_enabled=1;
 uint32_t bytes=youth_leagues_tail_size();uint8_t *restored=malloc(bytes);assert(restored);youth_leagues_tail_write(restored);youth_leagues_reset();assert(youth_leagues_tail_read(restored,bytes,0));free(restored);
 away_playable=0;assert(youth_matches_play(&f)==YOUTH_MATCH_WAIT && !constructors);
 youth_matches_day();assert(!constructors);away_playable=1;
 assigned_coach_id=158;wr32(g_mem,0x35000,person(assigned_coach_id));wr32(g_mem,person(assigned_coach_id)+0x39,CLUB);wr32(g_mem,person(assigned_coach_id)+0x69,0x78000);
 assert(club_staff_team_move(0,assigned_coach_id,CLUB_U20));
 /* Complete manually selected XIs are used, including players beyond slot 50. */
 for(unsigned side=0;side<2;side++){YouthTactics *s=youth_tactics_get(side,CLUB_U20,1);for(unsigned i=0;i<11;i++)youth_record_put(s->record,2+4*i,side*80+50+i);youth_record_put(s->record,0x52,side*80+51);}
 assert(youth_matches_play(&f)==YOUTH_MATCH_PLAYED && constructors==1 && steps==2 && destructors==1 && !auto_picks && !fallbacks && !promotes);
 verify_cache();assert(!club_team_context(0) && !club_team_context(1));
 YouthStanding standings[16];assert(youth_league_table(0,CLUB_U20,standings)==2 && standings[0].points==3);
 assert(youth_matches_play(&f)==YOUTH_MATCH_WAIT && constructors==1);
 /* Current match-day ownership prevents nesting another engine. */
 YouthFixture next;assert(youth_league_fixture(0,CLUB_U18,0,0,&next));wr32(g_mem,0xb67dc8,1);assert(youth_matches_play(&next)==YOUTH_MATCH_BUSY);wr32(g_mem,0xb67dc8,0);
 /* Every failure restores the original classic working set and youth state. */
 for(unsigned bad=1;bad<=4;bad++){
  mode=bad;unsigned before=steps;assert(youth_matches_play(&next)==YOUTH_MATCH_FAILED);if(bad<3)assert(steps==before);else if(bad==3)assert(steps==before+32);else assert(steps==before+1);
  verify_cache();YouthTactics *s=youth_tactics_get(0,CLUB_U18,0);assert(s && youth_record_id(s->record,2)==UINT32_MAX && !s->tactic);assert(!club_team_context(0));
 }
 mode=0;fail_at=0x6dbb80;unsigned before=destructors;
 assert(youth_matches_play(&next)!=YOUTH_MATCH_PLAYED);assert(rt_unwinding && cpu.esp==0x777000 && cpu.eax==0xdead && destructors==before);verify_cache();assert(!club_team_context(0));
 rt_unwinding=0;fail_at=0;cpu.esp=STACK;
 assert(youth_matches_play(&next)==YOUTH_MATCH_PLAYED);verify_cache();
 YouthFixture short_team;assert(youth_league_fixture(0,CLUB_U16,0,0,&short_team));before=constructors;assert(youth_matches_play(&short_team)==YOUTH_MATCH_SHORT && constructors==before);verify_cache();
 /* Recovery fixtures cannot give a club two matches in a category on one day. */
 assert(youth_league_fixture(0,CLUB_U20,1,0,&next));date(next.date+7);
 /* Remove a selected player through a loan: scoped picker only sees eligible players. */
 loan=50;assert(youth_matches_play(&next)==YOUTH_MATCH_PLAYED);verify_cache();
 uint32_t n=youth_leagues_tail_size();uint8_t *saved=malloc(n);youth_leagues_tail_write(saved);uint32_t base;assert(youth_leagues_tail_split(saved,n,&base));youth_leagues_reset();assert(youth_leagues_tail_read(saved,n,base));assert(youth_league_fixture(0,CLUB_U20,1,0,&next) && next.played_date==youth_matches_today());free(saved);
 assert(!fallbacks && !promotes);
 /* New season, delayed fixture recovery: at most one match per club/category
  * on a day, including after a save/load of the actual played date. */
 assert(youth_leagues_begin(2027,entrants,2));assert(youth_league_fixture(0,CLUB_U20,1,0,&next));date(next.date+7);
 unsigned scheduled_before=constructors;youth_matches_day();assert(constructors==scheduled_before+2);verify_cache();
 youth_matches_day();assert(constructors==scheduled_before+2);
 n=youth_leagues_tail_size();saved=malloc(n);youth_leagues_tail_write(saved);assert(youth_leagues_tail_split(saved,n,&base));youth_leagues_reset();assert(youth_leagues_tail_read(saved,n,base));free(saved);
 youth_matches_day();assert(constructors==scheduled_before+2);
 assert(youth_matches_play(&next)==YOUTH_MATCH_BUSY);
 date(youth_matches_today()+1);injury=51;assert(youth_matches_play(&next)==YOUTH_MATCH_SHORT);injury=UINT32_MAX;
 wr16(g_mem,person(52)+0x18,20);assert(youth_matches_play(&next)==YOUTH_MATCH_SHORT);wr16(g_mem,person(52)+0x18,19);
 assert(youth_matches_play(&next)==YOUTH_MATCH_PLAYED);verify_cache();
 uint32_t outside[9]={0};rt_callback(0x6db500,9,outside);assert(fallbacks==1);
 youth_runtime_reset();youth_tactics_reset();youth_leagues_reset();club_teams_reset();free(g_mem);
 puts("youth engine adapter: original engine/placement dispatch, complete and auto-picked XIs, >50 players, isolated caches/tactics, real-result commit, failure/unwind rollback, no quick fallback, loans and save dates passed");
}
