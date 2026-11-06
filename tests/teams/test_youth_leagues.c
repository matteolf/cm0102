#include "youth_leagues.h"
#include "club_teams.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static void schedules(void)
{
 for(unsigned n=1;n<=33;n++){
  YouthEntrant entrants[33];for(unsigned i=0;i<n;i++)entrants[i]=(YouthEntrant){i,7};
  assert(youth_leagues_begin(2026,entrants,n));
  unsigned seen[33]={0},sum=0;
  for(uint32_t g=0;g<youth_leagues_count();g++){
   const YouthLeague *l=youth_league(g);assert(l && l->count<=16);
   if(n>1)assert(l->count>=2);
   for(unsigned i=0;i<l->count;i++){assert(!seen[l->clubs[i]]++);assert(youth_league_find(l->clubs[i])==g);sum++;}
   for(unsigned team=CLUB_U20;team<CLUB_TEAMS;team++){
    unsigned pairs[33][33]={{0}},games[33]={0};uint32_t total=0;
    for(unsigned r=0;r<youth_league_rounds(g);r++){
     unsigned today[33]={0};
     for(unsigned p=0;p<(l->count+1)/2;p++){
      YouthFixture f;if(!youth_league_fixture(g,team,r,p,&f))continue;
      assert(f.home!=f.away && f.home<33 && f.away<33);
      assert(!today[f.home]++ && !today[f.away]++);
      assert(!pairs[f.home][f.away]++);games[f.home]++;games[f.away]++;total++;
      assert(f.date%7==5 && !f.played);unsigned y,m,d;youth_date_parts(f.date,&y,&m,&d);assert(youth_date(y,m,d)==f.date);
     }
    }
    assert(total==l->count*(l->count-1));
    for(unsigned i=0;i<l->count;i++)assert(games[l->clubs[i]]==2*(l->count-1));
   }
  }
  assert(sum==n && youth_league_find(999)==YOUTH_NO_GROUP);
 }
}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t n){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(n>>(i*8));}
static void old_format(const uint8_t *in,uint32_t n)
{
 uint32_t at=16;for(uint32_t g=0;g<get32(in+8);g++)at+=8+4*get32(in+at+4);
 uint32_t k=get32(in+at);at+=4;uint8_t *old=malloc(n);assert(old);memcpy(old,in,at);put32(old,1);
 for(uint32_t i=0;i<k;i++)memcpy(old+at+i*16,in+at+i*20,16);
 uint32_t len=at+k*16,h=2166136261u;for(uint32_t i=0;i<len;i++)h=(h^old[i])*16777619u;
 put32(old+len,len);put32(old+len+4,h);memcpy(old+len+8,"BOSYLEAG",8);
 uint32_t base;assert(youth_leagues_tail_split(old,len+16,&base));assert(youth_leagues_tail_read(old,len+16,base));
 YouthFixture f;assert(youth_league_fixture(0,CLUB_U20,0,0,&f) && f.played_date==f.date);
 free(old);
}
static void results_and_save(void)
{
 YouthEntrant e[]={{1,8},{2,8},{3,9},{4,9}};assert(youth_leagues_begin(2026,e,4));
 YouthFixture f;assert(youth_league_fixture(0,CLUB_U20,0,0,&f));
 assert(youth_league_record(&f,2,1));assert(youth_league_record(&f,2,1));assert(!youth_league_record(&f,9,9));
 YouthStanding t[16];assert(youth_league_table(0,CLUB_U20,t)==2 && t[0].club==f.home && t[0].points==3 && t[1].lost==1);
 assert(youth_league_table(0,CLUB_U18,t)==2 && !t[0].points && !t[1].points);
 assert(youth_league_fixture(0,CLUB_U20,1,0,&f));assert(youth_league_record(&f,0,0));
 assert(youth_league_table(0,CLUB_U20,t)==2 && t[0].points==4 && t[1].points==1 && t[0].played==2);
 uint32_t n=youth_leagues_tail_size();uint8_t *in=malloc(n+16),*out=malloc(n);assert(in && out);
 memset(in,0xa5,n+16);youth_leagues_tail_write(in);for(unsigned i=0;i<16;i++)assert(in[n+i]==0xa5);
 uint32_t base;assert(youth_leagues_tail_split(in,n,&base) && base==0);
 youth_leagues_reset();assert(youth_leagues_tail_read(in,n,base));assert(youth_leagues_season()==2026);
 youth_leagues_tail_write(out);assert(!memcmp(in,out,n));assert(youth_league_table(0,CLUB_U20,t)==2 && t[0].points==4);
 for(uint32_t i=0;i<n;i++){uint8_t old=in[i];in[i]^=1;if(i<n-8)assert(!youth_leagues_tail_split(in,n,&base));in[i]=old;}
 /* Parser rejects malformed result/group payloads even when invoked directly. */
 uint8_t old=in[20];in[20]=17;assert(!youth_leagues_tail_read(in,n,0));in[20]=old;
 assert(youth_leagues_season()==2026 && youth_league_table(0,CLUB_U20,t)==2 && t[0].points==4);
 assert(youth_leagues_begin(2027,e,4));assert(youth_league_table(0,CLUB_U20,t)==2 && !t[0].played);
 old_format(in,n);
 free(in);free(out);
}
int main(void)
{
 assert(youth_date(2024,2,29)!=UINT32_MAX && youth_date(2026,2,29)==UINT32_MAX);
 schedules();results_and_save();
 size_t n=32000;YouthEntrant *e=malloc(n*sizeof *e);assert(e);
 for(unsigned i=0;i<n;i++)e[i]=(YouthEntrant){(uint32_t)(n-i),i%200};
 assert(youth_leagues_begin(2026,e,n));assert(youth_leagues_count()==2000 && youth_leagues_tail_size()<200000);
 for(unsigned i=1;i<=n;i++)assert(youth_league_find(i)!=YOUTH_NO_GROUP);
 e[0].club=e[1].club;assert(!youth_leagues_begin(2027,e,n));assert(youth_leagues_season()==2026);
 free(e);youth_leagues_reset();puts("youth leagues: balanced national groups, four double-round-robin schedules, byes, dates, tables, idempotent results, rollover, 32000 clubs and bounded saves passed");
}
