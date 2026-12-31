#include "club_teams.h"
#include <stdlib.h>
#include <string.h>
typedef struct { uint32_t club,staff,team; } Assignment;
static Assignment *rows;
static uint32_t count,capacity;
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint32_t hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static int compare(uint32_t c,uint32_t s,const Assignment *r){return c<r->club?-1:c>r->club?1:s<r->staff?-1:s>r->staff?1:0;}
static uint32_t find(uint32_t c,uint32_t s){uint32_t lo=0,hi=count;while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(compare(c,s,rows+m)>0)lo=m+1;else hi=m;}return lo;}
int club_staff_team_move(uint32_t c,uint32_t s,unsigned t)
{return s<0x7fffffffu && club_team_move(c,s|0x80000000u,t,0);}
unsigned club_staff_team(uint32_t c,uint32_t s)
{unsigned t;return s<0x7fffffffu && club_team_assigned(c,s|0x80000000u,&t)?t:CLUB_FIRST;}
const char *club_team_name(unsigned t){static const char *const names[]={"First team","Reserves","Under 20","Under 18","Under 16","Under 14","Juniores U19","Allievi U17","Allievi U16","Giovanissimi U15","Giovanissimi U14","Esordienti U13","Esordienti U12","Pulcini U11","Pulcini U10","Primi Calci U9","Primi Calci U8","Piccoli Amici U7","Piccoli Amici U6"};return t<CLUB_TEAMS?names[t]:"";}
int club_team_age_limit(unsigned t){static const int limits[]={0,0,20,18,16,14,21,17,16,15,14,13,12,11,10,9,8,7,6};return t<CLUB_TEAMS?limits[t]:-1;}
int club_team_eligible(unsigned t,int age){return t<CLUB_TEAMS && (t<CLUB_U20 || (age>=0 && (t>=CLUB_JUNIORES?age<=club_team_age_limit(t):age<club_team_age_limit(t))));}
void club_teams_reset(void){club_team_context_reset();free(rows);rows=NULL;count=capacity=0;}
int club_teams_reserve(uint32_t additional)
{
 if(additional>(UINT32_MAX-24u)/12u-count)return 0;
 uint32_t need=count+additional;if(need<=capacity)return 1;
 Assignment *p=realloc(rows,(size_t)need*sizeof *rows);if(!p)return 0;rows=p;capacity=need;return 1;
}
int club_team_assigned(uint32_t c,uint32_t s,unsigned *team){uint32_t i=find(c,s);if(i==count || compare(c,s,rows+i))return 0;*team=rows[i].team;return 1;}
int club_team_has_academy_history(uint32_t s)
{
 /* Rows are sorted by club then staff. Skip unrelated members of each club. */
 if(s>=0x80000000u)return 0;
 for(uint32_t i=0;i<count;){
  uint32_t c=rows[i].club,j=find(c,s);
  if(j<count&&!compare(c,s,rows+j)&&rows[j].team>=CLUB_JUNIORES)return 1;
  if(c==UINT32_MAX)break;
  i=find(c+1,0);
 }
 return 0;
}
int club_team_has_assignments(uint32_t c){uint32_t i=find(c,0);return i<count && rows[i].club==c;}
int club_team_move(uint32_t c,uint32_t s,unsigned t,int age)
{
 if(c==UINT32_MAX || s==UINT32_MAX || !club_team_eligible(t,age))return 0;
 uint32_t i=find(c,s);
 if(i<count && !compare(c,s,rows+i)){rows[i].team=t;return 1;}
 if(count==capacity){uint32_t next=capacity?capacity*2:32;if(next<capacity || next>(UINT32_MAX-24u)/12u)return 0;Assignment *p=realloc(rows,(size_t)next*sizeof *p);if(!p)return 0;rows=p;capacity=next;}
 memmove(rows+i+1,rows+i,(size_t)(count-i)*sizeof *rows);rows[i]=(Assignment){c,s,t};count++;return 1;
}
unsigned club_team_current(uint32_t c,uint32_t s,unsigned legacy,int age)
{
 unsigned t;if(!club_team_assigned(c,s,&t))return legacy<2?legacy:CLUB_FIRST;
 /* FIGC academy promotion is handled at sporting-season rollover. */
 if(t>=CLUB_JUNIORES)return t;
 if(t>=CLUB_U20 && age<0)return CLUB_RESERVES;
 while(t>=CLUB_U20 && !club_team_eligible(t,age))t=(t==CLUB_U20||t==CLUB_JUNIORES)?CLUB_RESERVES:t-1;
 return t;
}
uint32_t club_teams_tail_size(void){return count?24u+count*12u:0;}
void club_teams_tail_write(uint8_t *out)
{
 if(!count)return;
 uint32_t n=8+count*12;put32(out,1);put32(out+4,count);
 for(uint32_t i=0;i<count;i++){put32(out+8+i*12,rows[i].club);put32(out+12+i*12,rows[i].staff);put32(out+16+i*12,rows[i].team);}
 put32(out+n,n);put32(out+n+4,hash(out,n));memcpy(out+n+8,"BOSYOUTH",8);
}
int club_teams_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16 || memcmp(in+n-8,"BOSYOUTH",8))return 1;
 uint32_t bytes=get32(in+n-16);if(bytes<8 || bytes>n-16)return 0;
 uint32_t at=n-16-bytes;if(hash(in+at,bytes)!=get32(in+n-12))return 0;*base=at;return 1;
}
int club_teams_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n)return 1;
 if(base>n || n-base<24)return 0;
 const uint8_t *p=in+base;uint32_t bytes=n-base-16;
 if(get32(p)!=1 || (bytes-8)%12 || get32(p+4)!=(bytes-8)/12)return 0;
 uint32_t k=get32(p+4);Assignment *next=k?calloc(k,sizeof *next):NULL;if(k && !next)return 0;
 for(uint32_t i=0;i<k;i++){
  uint32_t c=get32(p+8+i*12),s=get32(p+12+i*12),t=get32(p+16+i*12);
  if(c==UINT32_MAX || s==UINT32_MAX || t>=CLUB_TEAMS || (i && compare(c,s,next+i-1)<=0)){free(next);return 0;}
  next[i]=(Assignment){c,s,t};
 }
 free(rows);rows=next;count=capacity=k;return 1;
}

int club_team_matches(uint32_t c,uint32_t s,unsigned team,int age)
{unsigned assigned;if(!club_team_assigned(c,s,&assigned))return -1;return club_team_current(c,s,0,age)==team;}

typedef struct {uint32_t home,away;unsigned team;} TeamContext;
static TeamContext contexts[8];static unsigned context_depth,context_suspended;
int club_team_context_push(uint32_t home,uint32_t away,unsigned team)
{if(home==UINT32_MAX || team<CLUB_U20 || team>=CLUB_TEAMS || context_depth==8)return 0;contexts[context_depth++]=(TeamContext){home,away,team};return 1;}
void club_team_context_pop(void){if(context_depth)context_depth--;}
void club_team_context_reset(void){context_depth=context_suspended=0;}
void club_team_context_suspend(int entering){if(entering)context_suspended++;else if(context_suspended)context_suspended--;}
unsigned club_team_context(uint32_t c)
{if(!context_depth || context_suspended)return 0;TeamContext *v=contexts+context_depth-1;return c==v->home || c==v->away?v->team:0;}
unsigned club_team_context_side(uint32_t c)
{return context_depth && contexts[context_depth-1].away==c?1:0;}
