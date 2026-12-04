/* Dedicated youth leagues. The circle schedule is implicit; only entrants and
 * completed results consume save space. No reputation-based result generator. */
#include "youth_leagues.h"
#include "club_teams.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
typedef struct {uint64_t key;uint32_t home,away,date;} Result;
typedef struct {uint32_t club,group;} Index;
typedef struct {
 YouthLeague *groups;Index *index;Result *results;
 uint32_t count,clubs,played,capacity;unsigned season;
} State;
static State state;
static int leap(unsigned y){return y%4==0 && (y%100!=0 || y%400==0);}
static unsigned month_days(unsigned y,unsigned m)
{static const unsigned d[]={31,28,31,30,31,30,31,31,30,31,30,31};return d[m-1]+(m==2 && leap(y));}
uint32_t youth_date(unsigned y,unsigned m,unsigned d)
{
 if(y<1 || y>32766 || m<1 || m>12 || d<1 || d>month_days(y,m))return UINT32_MAX;
 uint32_t v=(y-1)*365u+(y-1)/4-(y-1)/100+(y-1)/400;
 for(unsigned i=1;i<m;i++)v+=month_days(y,i);
 return v+d-1;
}
void youth_date_parts(uint32_t v,unsigned *y,unsigned *m,unsigned *d)
{
 unsigned lo=1,hi=32767;
 while(lo<hi){unsigned mid=lo+(hi-lo+1)/2;if(mid<=32766 && youth_date(mid,1,1)<=v)lo=mid;else hi=mid-1;}
 *y=lo;v-=youth_date(lo,1,1);*m=1;
 while(*m<12 && v>=month_days(lo,*m))v-=month_days(lo,(*m)++);
 *d=v+1;
}
static int entrant_cmp(const void *a,const void *b)
{const YouthEntrant *x=a,*y=b;if(x->nation!=y->nation)return x->nation<y->nation?-1:1;return x->club<y->club?-1:x->club>y->club;}
static int index_cmp(const void *a,const void *b)
{const Index *x=a,*y=b;return x->club<y->club?-1:x->club>y->club;}
static void release(State *s){free(s->groups);free(s->index);free(s->results);memset(s,0,sizeof *s);}
void youth_leagues_reset(void){release(&state);}
unsigned youth_leagues_season(void){return state.season;}
uint32_t youth_leagues_count(void){return state.count;}
const YouthLeague *youth_league(uint32_t g){return g<state.count?state.groups+g:NULL;}
static int build_index(State *s)
{
 s->index=s->clubs?malloc((size_t)s->clubs*sizeof *s->index):NULL;if(s->clubs && !s->index)return 0;
 uint32_t at=0;
 for(uint32_t g=0;g<s->count;g++)for(uint32_t i=0;i<s->groups[g].count;i++)s->index[at++]=(Index){s->groups[g].clubs[i],g};
 if(at!=s->clubs)return 0;
 if(at>1)qsort(s->index,at,sizeof *s->index,index_cmp);
 for(uint32_t i=1;i<at;i++)if(s->index[i-1].club==s->index[i].club)return 0;
 return 1;
}
int youth_leagues_begin(unsigned season,const YouthEntrant *input,size_t n)
{
 if(season<1 || season>32765 || n>UINT32_MAX/YOUTH_GROUP_SIZE || (n && !input))return 0;
 State next={0};next.season=season;next.clubs=(uint32_t)n;
 YouthEntrant *rows=n?malloc(n*sizeof *rows):NULL;
 next.groups=n?calloc(n,sizeof *next.groups):NULL;
 if(n && (!rows || !next.groups)){free(rows);release(&next);return 0;}
 if(n)memcpy(rows,input,n*sizeof *rows);
 if(n>1)qsort(rows,n,sizeof *rows,entrant_cmp);
 for(size_t i=0;i<n;i++)if(rows[i].club==UINT32_MAX || rows[i].nation==UINT32_MAX){free(rows);release(&next);return 0;}
 for(size_t first=0;first<n;){
  size_t end=first+1;while(end<n && rows[end].nation==rows[first].nation)end++;
  size_t number=(end-first+YOUTH_GROUP_SIZE-1)/YOUTH_GROUP_SIZE;
  /* Balance the final groups: 17 clubs become 9+8, never 16+1. */
  size_t left=end-first;
  for(size_t k=0;k<number;k++){
   YouthLeague *g=next.groups+next.count++;g->nation=rows[first].nation;
   g->count=(uint32_t)((left+number-k-1)/(number-k));
   for(uint32_t j=0;j<g->count;j++)g->clubs[j]=rows[first++].club;
   left-=g->count;
  }
 }
 free(rows);
 if(!build_index(&next)){release(&next);return 0;}
 release(&state);state=next;return 1;
}
uint32_t youth_league_find(uint32_t c)
{
 uint32_t lo=0,hi=state.clubs;
 while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(state.index[m].club<c)lo=m+1;else hi=m;}
 return lo<state.clubs && state.index[lo].club==c?state.index[lo].group:YOUTH_NO_GROUP;
}
unsigned youth_league_rounds(uint32_t g)
{const YouthLeague *l=youth_league(g);if(!l || l->count<2)return 0;return 2*((l->count+(l->count&1))-1);}
static uint64_t fixture_key(uint32_t g,unsigned t,unsigned r,unsigned p)
{return (uint64_t)g<<17 | (uint64_t)t<<12 | (uint64_t)r<<4 | p;}
static uint32_t result_at(uint64_t key)
{uint32_t lo=0,hi=state.played;while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(state.results[m].key<key)lo=m+1;else hi=m;}return lo;}
int youth_league_fixture(uint32_t g,unsigned t,unsigned round,unsigned pair,YouthFixture *out)
{
 const YouthLeague *l=youth_league(g);
 if(!out || !l || t<CLUB_U20 || t>=CLUB_TEAMS || round>=youth_league_rounds(g))return 0;
 unsigned n=l->count+(l->count&1),ring=n-1;
 if(pair>=n/2)return 0;
 unsigned r=round%ring,a=pair,b=n-1-pair;
 a=a?1+(a-1+ring-r)%ring:0;b=b?1+(b-1+ring-r)%ring:0;
 if(a>=l->count || b>=l->count)return 0; /* a bye */
 if((r%2) ^ (round>=ring)){unsigned tmp=a;a=b;b=tmp;}
 uint32_t date=youth_date(state.season,8,1);date+=(5+7-date%7)%7; /* Saturday, day zero was Monday */
 *out=(YouthFixture){g,t,round,pair,l->clubs[a],l->clubs[b],date+7*round,0,0,0,0};
 uint64_t key=fixture_key(g,t,round,pair);uint32_t i=result_at(key);
 if(i<state.played && state.results[i].key==key){out->played=1;out->home_goals=(int)state.results[i].home;out->away_goals=(int)state.results[i].away;out->played_date=state.results[i].date;}
 return 1;
}
int youth_league_record_on(const YouthFixture *f,unsigned h,unsigned a,uint32_t date)
{
 YouthFixture check;
 if(!f || h>99 || a>99 || !youth_league_fixture(f->group,f->team,f->round,f->pair,&check) || check.home!=f->home || check.away!=f->away || check.date!=f->date || date<f->date || date>=youth_date(state.season+1,7,1))return 0;
 uint64_t key=fixture_key(f->group,f->team,f->round,f->pair);uint32_t i=result_at(key);
 if(i<state.played && state.results[i].key==key)return state.results[i].home==h && state.results[i].away==a;
 if(state.played==state.capacity){uint32_t cap=state.capacity?state.capacity*2:64;if(cap<state.capacity || cap>UINT32_MAX/sizeof(Result))return 0;Result *p=realloc(state.results,(size_t)cap*sizeof *p);if(!p)return 0;state.results=p;state.capacity=cap;}
 memmove(state.results+i+1,state.results+i,(size_t)(state.played-i)*sizeof *state.results);
 state.results[i]=(Result){key,h,a,date};state.played++;return 1;
}
int youth_league_record(const YouthFixture *f,unsigned h,unsigned a)
{return f?youth_league_record_on(f,h,a,f->date):0;}
static int standing_cmp(const void *a,const void *b)
{
 const YouthStanding *x=a,*y=b;
 if(x->points!=y->points)return x->points>y->points?-1:1;
 int dx=(int)x->goals_for-(int)x->goals_against,dy=(int)y->goals_for-(int)y->goals_against;
 if(dx!=dy)return dx>dy?-1:1;
 if(x->goals_for!=y->goals_for)return x->goals_for>y->goals_for?-1:1;
 return x->club<y->club?-1:x->club>y->club;
}
unsigned youth_league_table_view(uint32_t g,unsigned t,unsigned venue,YouthStanding out[YOUTH_GROUP_SIZE])
{
 const YouthLeague *l=youth_league(g);if(!l || t<CLUB_U20 || t>=CLUB_TEAMS || venue>2 || !out)return 0;
 memset(out,0,YOUTH_GROUP_SIZE*sizeof *out);for(unsigned i=0;i<l->count;i++)out[i].club=l->clubs[i];
 for(unsigned r=0;r<youth_league_rounds(g);r++)for(unsigned p=0;p<(l->count+1)/2;p++){
  YouthFixture f;if(!youth_league_fixture(g,t,r,p,&f) || !f.played)continue;
  YouthStanding *h=NULL,*a=NULL;
  for(unsigned i=0;i<l->count;i++){if(out[i].club==f.home)h=out+i;if(out[i].club==f.away)a=out+i;}
  if(!h || !a)return 0;
  if(venue!=2){h->played++;h->goals_for+=(unsigned)f.home_goals;h->goals_against+=(unsigned)f.away_goals;
   if(f.home_goals==f.away_goals){h->drawn++;h->points++;}else if(f.home_goals>f.away_goals){h->won++;h->points+=3;}else h->lost++;}
  if(venue!=1){a->played++;a->goals_for+=(unsigned)f.away_goals;a->goals_against+=(unsigned)f.home_goals;
   if(f.home_goals==f.away_goals){a->drawn++;a->points++;}else if(f.away_goals>f.home_goals){a->won++;a->points+=3;}else a->lost++;}
 }
 qsort(out,l->count,sizeof *out,standing_cmp);return l->count;
}
unsigned youth_league_table(uint32_t g,unsigned t,YouthStanding out[YOUTH_GROUP_SIZE])
{return youth_league_table_view(g,t,0,out);}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint32_t hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
uint32_t youth_leagues_tail_size(void)
{
 if(!state.season)return 0;
 uint64_t n=36u+(uint64_t)state.count*8+(uint64_t)state.clubs*4+(uint64_t)state.played*20;
 if(n>UINT32_MAX)abort();
 return (uint32_t)n;
}
void youth_leagues_tail_write(uint8_t *out)
{
 if(!state.season)return;
 put32(out,3);put32(out+4,state.season);put32(out+8,state.count);put32(out+12,state.clubs);uint32_t at=16;
 for(uint32_t g=0;g<state.count;g++){const YouthLeague *l=state.groups+g;put32(out+at,l->nation);put32(out+at+4,l->count);at+=8;for(unsigned i=0;i<l->count;i++,at+=4)put32(out+at,l->clubs[i]);}
 put32(out+at,state.played);at+=4;
 for(uint32_t i=0;i<state.played;i++,at+=20){Result *r=state.results+i;put32(out+at,(uint32_t)r->key);put32(out+at+4,(uint32_t)(r->key>>32));put32(out+at+8,r->home);put32(out+at+12,r->away);put32(out+at+16,r->date);}
 put32(out+at,at);put32(out+at+4,hash(out,at));memcpy(out+at+8,"BOSYLEAG",8);
}
int youth_leagues_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16 || memcmp(in+n-8,"BOSYLEAG",8))return 1;
 uint32_t bytes=get32(in+n-16);if(bytes<20 || bytes>n-16)return 0;
 uint32_t at=n-16-bytes;if(hash(in+at,bytes)!=get32(in+n-12))return 0;*base=at;return 1;
}
int youth_leagues_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(n==base)return 1;
 if(base>n || n-base<36)return 0;
 const uint8_t *p=in+base;uint32_t end=n-base-16,at=16;State next={0};
 unsigned version=get32(p);if(version!=1 && version!=2 && version!=3)return 0;
 unsigned row_size=version==1?16:20;
 next.season=get32(p+4);next.count=get32(p+8);next.clubs=get32(p+12);
 if(next.season<1 || next.season>32765 || next.count>(end-20)/12 || (uint64_t)next.clubs>(uint64_t)next.count*YOUTH_GROUP_SIZE || next.clubs<next.count)return 0;
 next.groups=next.count?calloc(next.count,sizeof *next.groups):NULL;if(next.count && !next.groups)return 0;
 uint64_t clubs=0;
 for(uint32_t g=0;g<next.count;g++){
  if(end-at<8)goto bad;
  YouthLeague *l=next.groups+g;l->nation=get32(p+at);l->count=get32(p+at+4);at+=8;
  if(l->nation==UINT32_MAX || !l->count || l->count>YOUTH_GROUP_SIZE || l->count>(end-at)/4)goto bad;
  for(unsigned i=0;i<l->count;i++,at+=4){l->clubs[i]=get32(p+at);if(l->clubs[i]==UINT32_MAX)goto bad;}
  clubs+=l->count;
 }
 if(clubs!=next.clubs || !build_index(&next) || end-at<4)goto bad;
 next.played=next.capacity=get32(p+at);at+=4;if(next.played!=(end-at)/row_size || (end-at)%row_size)goto bad;
 next.results=next.played?calloc(next.played,sizeof *next.results):NULL;if(next.played && !next.results)goto bad;
 for(uint32_t i=0;i<next.played;i++,at+=row_size){Result *r=next.results+i;r->key=get32(p+at)|(uint64_t)get32(p+at+4)<<32;if(version<3)r->key=((r->key>>16)<<17)|(r->key&65535u);r->home=get32(p+at+8);r->away=get32(p+at+12);r->date=version>=2?get32(p+at+16):0;if(r->home>99 || r->away>99 || (i && r->key<=next.results[i-1].key))goto bad;}
 /* Validate keys against the actual implicit schedule before publishing state. */
 State old=state;state=next;
 for(uint32_t i=0;i<next.played;i++){
  uint64_t key=next.results[i].key;uint32_t g=(uint32_t)(key>>17);unsigned t=(unsigned)((key>>12)&31),r=(unsigned)((key>>4)&255),pair=(unsigned)(key&15);YouthFixture f;
  if((key>>49) || !youth_league_fixture(g,t,r,pair,&f)){state=old;goto bad;}
  if(version==1)next.results[i].date=f.date;
  if(next.results[i].date<f.date || next.results[i].date>=youth_date(next.season+1,7,1)){state=old;goto bad;}
 }
 release(&old);return 1;
 bad:release(&next);return 0;
}
