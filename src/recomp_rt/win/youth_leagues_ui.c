#include "win.h"
#include "club_teams.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include "youth_leagues_ui.h"
#include "youth_matches.h"
#include "youth_settings.h"
#include <stdio.h>
#define STACK 0xb74450u
#define ROWS 12u
static uint32_t scratch,last_club,last_team,last_mode,last_season,message_club,message_team;
static const char *message;
#define PLAY_ID 0x7d8bu
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *a)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,a);if(!rt_unwinding)cpu=saved;return v;}
static uint32_t slot(unsigned i){return invoke(0x7ff010u,STACK,1,&i);}
static void put(unsigned i,uint32_t v){uint32_t a[]={i,v,0};invoke(0x7ff270u,STACK,3,a);}
static uint32_t display(void){return rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static uint32_t area(int y,unsigned cols,const uint8_t *weights)
{
 if(weights)memcpy(g_mem+scratch+256,weights,cols);
 uint32_t a[]={110,(uint32_t)y,780,(uint32_t)y+23,cols,weights?scratch+256:0,1,0,1,0,UINT32_MAX};return invoke(0x55fba0u,display(),11,a);
}
static void cell(uint32_t a,unsigned col,const char *s,uint32_t id,uint32_t data,unsigned font)
{
 snprintf(win_str(scratch),128,"%s",s);
 if(id){uint32_t v[]={a,col,0,1,0,1,font,rd16(g_mem,0xae3184u),scratch,id,data};invoke(0x8040a0u,STACK,11,v);}
 else{uint32_t v[]={a,col,0,1,0,1,font,rd16(g_mem,0xae3184u),scratch};invoke(0x804100u,STACK,9,v);}
}
static void club_name(uint32_t id,char out[128])
{
 uint32_t n=rd32(g_mem,0xae235cu),base=rd32(g_mem,0xae23b4u);
 if(id>=n || !base || (uint64_t)base+(uint64_t)(id+1)*0x245>UINT32_MAX){snprintf(out,128,"Unavailable club");return;}
 uint32_t a[]={base+id*0x245,1,scratch+128,128,3,1};invoke(0x542100u,0,6,a);snprintf(out,128,"%s",win_str(scratch+128));
}
static int opponents_playable(const YouthFixture *f)
{
 uint32_t base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u);
 if(!base || (uint64_t)nn*2>n || f->home>=n-2*nn || f->away>=n-2*nn)return 0;
 return youth_club_playable(base+f->home*0x245u) && youth_club_playable(base+f->away*0x245u);
}
int youth_leagues_ui_build(uint32_t club,unsigned team,unsigned mode,int top)
{
 if(mode!=2 && mode!=3 && mode!=4 && mode!=5)return 0;
 last_club=club;last_team=team;last_mode=mode;
 if(!scratch)scratch=rt_alloc_zero(272);
 if(team<CLUB_U20){cell(area(top+57,1,NULL),0,"Use the original fixtures and table screens for First team and Reserves.",0,0,1);return 1;}
 if(!youth_category_enabled(team) || !youth_club_playable(club)){cell(area(top+57,1,NULL),0,"Youth competition unavailable for this club or category.",0,0,1);return 1;}
 if(!youth_leagues_sync()){cell(area(top+57,1,NULL),0,"Youth competition unavailable for this club.",0,0,1);return 1;}
 if(last_season!=youth_leagues_season())message=NULL;
 last_season=youth_leagues_season();
 uint32_t g=youth_league_find(rd32(g_mem,club));const YouthLeague *l=youth_league(g);
 if(!l){cell(area(top+57,1,NULL),0,"No youth competition found for this club.",0,0,1);return 1;}
 uint32_t owner[]={club,0,1};int managed=invoke(0x600c90u,0,3,owner)!=0;
 YouthFixture fixtures[30];YouthStanding table[16];unsigned count=0;
 int fixture_mode=mode!=3;
 if(fixture_mode){
  for(unsigned r=0;r<youth_league_rounds(g);r++)for(unsigned p=0;p<(l->count+1)/2;p++){
   YouthFixture f;if(youth_league_fixture(g,team,r,p,&f) && (mode!=4 || f.played) && (mode!=5 || !f.played) && (f.played || opponents_playable(&f)) && (f.home==rd32(g_mem,club) || f.away==rd32(g_mem,club)) && count<30)fixtures[count++]=f;
  }
 }else count=youth_league_table(g,team,table);
 unsigned pages=count?(count+ROWS-1)/ROWS:1,page=slot(14);if(page>=pages){page=pages-1;put(14,page);}
 static const uint8_t fw[]={2,4,2,4},tw[]={5,1,1,1,1,1,1,1};
 const uint8_t *weights=fixture_mode?fw:tw;unsigned cols=fixture_mode?4:8;
 uint32_t header=area(top+57,cols,weights);
 static const char *const fh[]={"Date","Home","Result","Away"},*const th[]={"Club","P","W","D","L","GF","GA","Pts"};
 /* Original grey widget headers, matching the senior calendar/table style. */
 unsigned sum=0,at=0;for(unsigned i=0;i<cols;i++)sum+=weights[i];
 for(unsigned i=0;i<cols;i++){
  int x1=110+(int)(670u*at/sum);at+=weights[i];int x2=110+(int)(670u*at/sum);
  snprintf(win_str(scratch),128,"%s",fixture_mode?fh[i]:th[i]);
  uint32_t w[]={1,(uint32_t)x1,(uint32_t)top+57,(uint32_t)x2,(uint32_t)top+80,0,0,0x30,rd16(g_mem,0xae317eu),0,1,1,rd16(g_mem,0xae3184u),scratch,0,0,0,UINT32_MAX};
  invoke(0x55f990u,display(),18,w);
 }
 (void)header;
 for(unsigned row=0;row<ROWS && page*ROWS+row<count;row++){
  unsigned i=page*ROWS+row;uint32_t a=area(top+84+(int)row*24,cols,weights);char label[128];
  if(fixture_mode){YouthFixture *f=fixtures+i;unsigned y,m,d;youth_date_parts(f->date,&y,&m,&d);snprintf(label,sizeof label,"%02u/%02u/%u",d,m,y);cell(a,0,label,0,0,1);club_name(f->home,label);cell(a,1,label,0,0,3);if(f->played)snprintf(label,sizeof label,"%d - %d",f->home_goals,f->away_goals);else snprintf(label,sizeof label,f->date<=youth_matches_today() && managed?"Play":"Scheduled");cell(a,2,label,!f->played && f->date<=youth_matches_today() && managed?PLAY_ID:0,f->round*8+f->pair,1);club_name(f->away,label);cell(a,3,label,0,0,3);}
  else{YouthStanding *s=table+i;club_name(s->club,label);cell(a,0,label,0,0,3);uint32_t values[]={s->played,s->won,s->drawn,s->lost,s->goals_for,s->goals_against,s->points};for(unsigned j=0;j<7;j++){snprintf(label,sizeof label,"%u",values[j]);cell(a,j+1,label,0,0,1);}}
 }
 if(!count)cell(area(top+84,1,NULL),0,mode==4?"Ancora nessuna partita disputata.":mode==5?"Nessuna prossima partita.":"No opponents available in this national group.",0,0,1);
 char title[128];snprintf(title,sizeof title,"%u/%02u - G%u - %u/%u",youth_leagues_season(),(youth_leagues_season()+1)%100,g+1,page+1,pages);
 uint32_t footer=area(510,3,NULL);if(page)cell(footer,0,"Previous",0x7d75,page-1,1);cell(footer,1,title,0,0,1);if(page+1<pages)cell(footer,2,"Next",0x7d75,page+1,1);
 cell(area(484,1,NULL),0,message && message_club==club && message_team==team?message:"Both squads need eleven eligible assigned players.",0,0,1);
 return 1;
}

int youth_leagues_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t value,int managed)
{
 if(id!=PLAY_ID)return 0;
 if(!managed || !options_bool(OPT_YOUTH_LEAGUES) || !youth_category_enabled(team) || !youth_club_playable(club) || club!=last_club || team!=last_team || (last_mode!=2 && last_mode!=5) || last_season!=youth_leagues_season() || value>=30*8)return 1;
 uint32_t g=youth_league_find(rd32(g_mem,club));YouthFixture f;
 if(!youth_league_fixture(g,team,value/8,value%8,&f) || !opponents_playable(&f) || (f.home!=rd32(g_mem,club) && f.away!=rd32(g_mem,club)))return 1;
 int result=youth_matches_play(&f);if(rt_unwinding)return 1;
 message_club=club;message_team=team;
 message=result==YOUTH_MATCH_PLAYED?"Match completed.":result==YOUTH_MATCH_SHORT?"Both squads need eleven eligible assigned players.":result==YOUTH_MATCH_BUSY?"A match is active or a youth team has already played today.":result==YOUTH_MATCH_FAILED?"Youth match could not finish; no result was recorded.":"The fixture is already played or not yet due.";
 return 1;
}
