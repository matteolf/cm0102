/* Career-only state. No catalogue or source table is written here. */
#include "club_organization.h"
#include "academy_state.h"
static AcademyYear *academy_state(uint32_t club,int year,int day,int new_game)
{
 uint32_t id=rd32(g_mem,club);for(uint32_t i=0;i<academy_count;i++)if(academies[i].club==id)return academies+i;
 if(academy_count==academy_capacity){uint32_t cap=academy_capacity?academy_capacity*2:8;void *p=realloc(academies,cap*sizeof *academies);if(!p)return NULL;academies=p;academy_capacity=cap;}
 AcademyYear *r=academies+academy_count++;*r=(AcademyYear){id,(uint32_t)(year-(day<doy(year,6,16)||(new_game&&day==doy(year,6,16)))),0,0};return r;
}
static int academy_dates(uint32_t contract,uint32_t person,int year,int day,int future)
{
 if(!contract||!person)return 0;int m,d;month_day(year,day,&m,&d);
 int season=future?year:academy_season(year,m),end=season+1;
 date_set(contract+0x25,year,future?doy(year,7,1):day);
 date_set(contract+0x2d,end,doy(end,6,30));memcpy(g_mem+person+0x46,g_mem+contract+0x2d,8);
 g_mem[contract+0x35]=(uint8_t)((g_mem[contract+0x35]&0xc0u)|2u);return 1;
}
/* 1 accepts/normalizes terms, 0 blocks premature renewal. */
int academy_contract_offer(uint32_t terms)
{
 uint32_t cb=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu),sb=rd32(g_mem,STAFF),ns=rd32(g_mem,STAFF_N);
 if(!terms||!cb||!sb)return 1;uint32_t id=rd32(g_mem,terms),cid=rd32(g_mem,terms+4);
 if(id>=ns||cid>=nc)return 1;uint32_t person=sb+id*110u,club=cb+cid*581u;
 if(!club_youth_only(club)||g_mem[person+0x5f]!=2)return 1;
 int y=rd16(g_mem,DATE+2),day=(int16_t)rd16(g_mem,DATE),m,d;month_day(y,day,&m,&d);
 uint32_t args[]={person};uint32_t current=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,args);if(rt_unwinding)return 0;
 int renewal=current&&rd32(g_mem,current+4)==cid&&rd32(g_mem,person+0x39)==club;
 int target=renewal?rd16(g_mem,current+0x2f):(m>=7?y:y-1);
 if(renewal&&(y<target||(y==target&&day<doy(y,6,1)))){
  fprintf(stderr,"recomp: academy renewal blocked: staff=%u club=%u earliest=01/06/%d\n",id,cid,target);return 0;
 }
 date_set(terms+0x25,renewal?target:y,renewal?doy(target,7,1):day);
 int end=renewal?target+1:(m>=7?y+1:y);date_set(terms+0x2d,end,doy(end,6,30));
 g_mem[terms+0x35]=(uint8_t)((g_mem[terms+0x35]&0xc0u)|2u);return 1;
}
static unsigned academy_random(unsigned limit){uint32_t a[]={limit};return limit?call(0x90cfc0u,0,1,a)%limit:0;}
static int academy_generate(uint32_t club,AcademyYear *state,int year)
{
 if(state->created>=8)return 1;
 if(!build_maps())return 0;
 uint32_t nation=rd32(g_mem,club+0x53),sb=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),used=0;
 uint32_t *people=malloc((size_t)sn*4u);if(!people)return 0;
 for(uint32_t i=0;i<sn;i++){uint32_t s=sb+i*110u;if(rd32(g_mem,s+0x1a)==nation&&string_at(rd32(g_mem,s+4))&&string_at(rd32(g_mem,s+8))&&*win_str(rd32(g_mem,s+4))&&*win_str(rd32(g_mem,s+8)))people[used++]=s;}
 if(used<2){free(people);fprintf(stderr,"recomp: academy intake deferred: club=%u insufficient local names\n",state->club);return 0;}
 unsigned want=8; /* Fixed per edition: changing settings cannot replay a saved intake. */
 intake_preference_sort_begin(rd32(g_mem,0xb74350u),sn);
 for(unsigned attempt=0;state->created<want&&attempt<256&&!rt_unwinding;attempt++){
  uint8_t r[ROW]={0};memcpy(r,"GLDACAD1",8);wr32(r,8,state->club);wr32(r,12,(uint32_t)year);wr32(r,16,state->created);
  uint32_t existing;if(intake_ledger_find(r,&existing)){state->created++;continue;}
  uint32_t a=people[academy_random(used)],b=people[academy_random(used)];
  snprintf((char*)r+32,52,"%.50s",win_str(rd32(g_mem,a+4)));snprintf((char*)r+84,52,"%.50s",win_str(rd32(g_mem,b+8)));
  char key[416];pair_key(key,(char*)r+32,(char*)r+84);if(map_get(&present,key))continue;
  int born=year-5,bd=(int)academy_random((unsigned)doy(born,6,16)+1u);
  wr16(r,188,born);wr16(r,190,bd);snprintf((char*)r+196,52,"%.50s",win_str(club+4));snprintf((char*)r+248,52,"%.50s",win_str(nation+4));memcpy(r+300,r+248,52);
  wr16(r,357,1+academy_random(10));wr16(r,359,1+academy_random(200));r[352+19]=20;r[352+25]=20;
  uint32_t pn=rd32(g_mem,PLAYER_N),ns=rd32(g_mem,STAFF_N);if(!intake_ledger_reserve(1)||!club_teams_reserve(1)||!contracts_reserve(1))break;
  uint8_t *saved=preserve_live_players(pn,ns);int inserted=insert_player(r,club,nation,5,bd);if(rt_unwinding){free(saved);break;}restore_live_players(saved,pn,ns);
  if(!inserted)break;
  uint32_t id;if(!intake_ledger_find(r,&id))rt_fatal("academy intake identity not recorded");
  uint32_t person=rd32(g_mem,STAFF)+id*110u,args[]={person};uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,args);if(rt_unwinding)break;
  if(inserted==1){academy_dates(contract,person,year,doy(year,6,16),1);if(!club_team_move(state->club,id,CLUB_ACADEMY_U6,5))rt_fatal("academy category assignment failed");}
  if(!map_put(&present,key,id+1))rt_fatal("academy name index failed");state->created++;
 }
 intake_preference_sort_end();
 free(people);fprintf(stderr,"recomp: academy intake: club=%u year=%d created=%u/%u; career only\n",state->club,year,state->created,want);return state->created==want;
}
static void academy_update_roster(uint32_t club,AcademyYear *state,int year,int day)
{
 int m,d;month_day(year,day,&m,&d);int season=academy_season(year,m);
 uint32_t sb=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),manager=rd32(g_mem,0xde1f54u);
 int rolling=state->season!=(uint32_t)season;
 for(uint32_t i=0;i<sn&&!rt_unwinding;i++){
  uint32_t s=sb+i*110u;if(g_mem[s+0x5f]!=2)continue;
  uint32_t owner=rd32(g_mem,s+0x39);
  if(owner!=club){
   unsigned old;uint32_t cb=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu);
   if(cb&&owner>=cb&&(owner-cb)%581u==0&&(owner-cb)/581u<nc&&
      club_team_assigned(state->club,i,&old)&&old>=CLUB_JUNIORES&&
      !player_sync_locked_team(owner,s))rt_fatal("cannot retain transferred academy squad");
   continue;
  }
  unsigned team=academy_category(season,rd16(g_mem,s+0x12));
  /* June's new cohort is registered for the upcoming July season. */
  unsigned old;if(club_team_assigned(state->club,i,&old)&&old==CLUB_ACADEMY_U6&&m==6&&day>=doy(year,6,16))team=CLUB_ACADEMY_U6;
  if(team==CLUB_TEAMS){
   if(rolling&&manager){uint32_t p[]={s};if(!call(0x8c1870u,manager,1,p)){uint32_t release[]={s,0,0};call(0x8c16b0u,manager,3,release);}}
   continue;
  }
  unsigned existing;
  if(!rolling&&club_team_assigned(state->club,i,&existing)&&academy_player_eligible(club,existing,s))team=existing;
  if(!club_team_move(state->club,i,team,(int16_t)rd16(g_mem,s+0x18)))continue;
  uint32_t arg[]={s};uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,arg);if(rt_unwinding)return;
  if(contract&&rd32(g_mem,contract+4)==state->club){
   int end=rd16(g_mem,contract+0x2f),ed=(int16_t)rd16(g_mem,contract+0x2d),expected=season+1;
   if(end!=expected||ed!=doy(end,6,30)){
    /* Preserve an already accepted June renewal for the next season. */
    if(!(m==6&&end==year+1&&ed==doy(end,6,30)))academy_dates(contract,s,year,day,0);
   }
  }
 }
 state->season=(uint32_t)season;
}
void academy_new_game(void)
{
 int y=rd16(g_mem,DATE+2),day=(int16_t)rd16(g_mem,DATE);uint32_t cb=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu);
 for(uint32_t i=0;i<n&&!rt_unwinding;i++){uint32_t c=cb+i*581u;if(club_youth_only(c)){AcademyYear *s=academy_state(c,y,day,1);if(s)academy_update_roster(c,s,y,day);}}
 academy_stamp=0;
}
void academy_day(void)
{
 if(loading||rt_unwinding||!season_game_on()||season_change_is_creating())return;
 int y=rd16(g_mem,DATE+2),day=(int16_t)rd16(g_mem,DATE);if(y<1900||day<0||day>=365+leap(y))return;
 uint32_t stamp=(uint32_t)y*512u+(unsigned)day+1u;if(academy_stamp==stamp)return;academy_stamp=stamp;
 uint32_t cb=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu);
 for(uint32_t i=0;i<n&&!rt_unwinding;i++){uint32_t c=cb+i*581u;if(!club_youth_only(c))continue;AcademyYear *s=academy_state(c,y,day,0);if(!s)rt_fatal("academy state allocation failed");
  academy_update_roster(c,s,y,day);if(rt_unwinding)return;
  if(day==doy(y,6,16)){
   if(s->year!=(uint32_t)y){s->year=(uint32_t)y;s->created=0;}
   if(!academy_generate(c,s,y))fprintf(stderr,"recomp: academy intake incomplete; reserved slots or canonical names unavailable\n");
  }
 }
}
