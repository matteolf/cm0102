#include "win.h"
#include "native_list.h"
#include "club_teams.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include "youth_leagues_ui.h"
#include "youth_matches.h"
#include "youth_settings.h"
#include "ui_strings.h"
#include <stdio.h>
#define STACK 0xb74450u
static int panel_bottom=519;
static uint32_t scratch,last_club,last_team,last_mode,last_season,message_club,message_team;
static const char *message;
#define PLAY_ID 0x7d8bu
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *a)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,a);if(!rt_unwinding)cpu=saved;return v;}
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
static void panel_title(int y,const char *label)
{
 snprintf(win_str(scratch),128,"%s",label);
 invoke(0x803fd0u,STACK,11,(uint32_t[]){110,(uint32_t)y,780,(uint32_t)y+35,2,0,0xc,3,rd16(g_mem,0xaebdecu),scratch,1});
}
static void centred_cell(uint32_t grid,unsigned col,unsigned row,const char *label,unsigned ink)
{
 snprintf(win_str(scratch),128,"%s",label);
 invoke(0x804100u,STACK,9,(uint32_t[]){grid,col,row,1,0,0xc,2,ink,scratch});
}
static void club_name(uint32_t id,char out[128])
{
 uint32_t n=rd32(g_mem,0xae235cu),base=rd32(g_mem,0xae23b4u);
 if(id>=n || !base || (uint64_t)base+(uint64_t)(id+1)*0x245>UINT32_MAX){snprintf(out,128,"Unavailable club");return;}
 uint32_t a[]={base+id*0x245,0,scratch+128,128,3,1};invoke(0x542100u,0,6,a);snprintf(out,128,"%s",win_str(scratch+128));
}
static int opponents_playable(const YouthFixture *f)
{
 uint32_t base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u);
 if(!base || (uint64_t)nn*2>n || f->home>=n-2*nn || f->away>=n-2*nn)return 0;
 return youth_club_playable(base+f->home*0x245u) && youth_club_playable(base+f->away*0x245u);
}
/* Match preview uses native-sized transparent label/value rows rather than
 * squeezing a single fixture into the scrolling calendar grid. */
static void match_preview(uint32_t club,unsigned team,const YouthFixture *f,int top,int managed)
{
 char home[128],away[128],line[128];club_name(f->home,home);club_name(f->away,away);
 uint32_t base=rd32(g_mem,0xae23b4u);unsigned y,m,d;youth_date_parts(f->date,&y,&m,&d);
 /* Same 110..360 / 530..780 top strip and 20px controls as 0x45ccf0. */
 snprintf(line,sizeof line,"%02u/%02u/%u",d,m,y);
 uint32_t ar=invoke(0x55fba0u,display(),11,(uint32_t[]){110,(uint32_t)top,360,(uint32_t)top+20,1,0,1,0,1,0,UINT32_MAX});
 native_list_styled_cell(scratch,ar,0,0,line,0,0,1,rd16(g_mem,0xae317eu),rd16(g_mem,0xae3184u));
 snprintf(line,sizeof line,"%.58s - %.58s",home,away);panel_title(top+25,line);
 const char *labels[]={ui_text("Competition","Competizione"),ui_text("Venue","Campo"),ui_text("Status","Stato")};
 unsigned font=3;uint32_t height=invoke(0x5e5cd0u,0,1,&font);if(!height)height=18;
 g_mem[scratch+256]=3;g_mem[scratch+257]=5;
 int first=top+65;unsigned rows=panel_bottom>first+16?(unsigned)(panel_bottom-first-16)/height:1;if(!rows)rows=1;
 uint32_t details=invoke(0x55fba0u,display(),11,(uint32_t[]){110,(uint32_t)first,780,(uint32_t)panel_bottom,2,scratch+256,rows,0,2,0,UINT32_MAX});
 native_list_cell(scratch,details,0,0,ui_text("Home","Casa"),0,0,3);
 native_list_cell(scratch,details,1,0,home,0x7d5u,base+f->home*581u,3);
 native_list_cell(scratch,details,0,1,ui_text("Away","Trasferta"),0,0,3);
 native_list_cell(scratch,details,1,1,away,0x7d5u,base+f->away*581u,3);
 for(unsigned i=0;i<3;i++){
  native_list_cell(scratch,details,0,i+2,labels[i],0,0,3);
  if(i==0)snprintf(line,sizeof line,"%s %s",ui_text("League","Campionato"),club_team_name(team));
  else if(i==1)snprintf(line,sizeof line,"%s",f->home==rd32(g_mem,club)?ui_text("Home","Casa"):ui_text("Away","Trasferta"));
  else if(f->played)snprintf(line,sizeof line,"%d - %d",f->home_goals,f->away_goals);
  else snprintf(line,sizeof line,"%s",ui_text("To be played","Da disputare"));
  native_list_cell(scratch,details,1,i+2,line,0,0,3);
 }
 uint32_t key=f->round*8+f->pair;int playable=!f->played && f->date<=youth_matches_today() && managed;
 ar=invoke(0x55fba0u,display(),11,(uint32_t[]){530,(uint32_t)top,780,(uint32_t)top+20,1,0,1,0,1,0,UINT32_MAX});
 native_list_styled_cell(scratch,ar,0,0,playable?ui_text("Play match","Gioca partita"):ui_text("Match details","Dettagli partita"),playable?PLAY_ID:0x7de3u,key,1,rd16(g_mem,0xae317eu),rd16(g_mem,0xae3184u));
 if(message && message_club==club && message_team==team)cell(area(top+65+6*height,1,NULL),0,message,0,0,2);
}
static int build(uint32_t club,unsigned team,unsigned mode,int top,int whole,unsigned filter)
{
 if(mode!=2 && mode!=3 && mode!=4 && mode!=5 && mode!=6 && mode!=7)return 0;
 last_club=club;last_team=team;last_mode=mode;
 if(!scratch)scratch=rt_alloc_zero(272);
 if(team<CLUB_U20){cell(area(top+57,1,NULL),0,"Use the original fixtures and table screens for First team and Reserves.",0,0,2);return 1;}
 if(!youth_category_enabled_for(club,team) || !youth_club_playable(club)){cell(area(top+57,1,NULL),0,ui_text("Youth competition unavailable for this club or category.","Campionato non disponibile per questa squadra o categoria."),0,0,2);return 1;}
 if(team>=CLUB_ACADEMY_U13){cell(area(top+57,1,NULL),0,ui_text("Grassroots: squad and training. Small-sided matches are not simulated.","Attivita di base: rosa e allenamento. Partite a ranghi ridotti non simulate."),0,0,2);return 1;}
 if(!youth_leagues_sync()){cell(area(top+57,1,NULL),0,ui_text("Youth competition unavailable for this club.","Campionato Under non disponibile per questa squadra."),0,0,2);return 1;}
 if(last_season!=youth_leagues_season())message=NULL;
 last_season=youth_leagues_season();
 uint32_t g=youth_league_find(rd32(g_mem,club));const YouthLeague *l=youth_league(g);
 if(!l){cell(area(top+57,1,NULL),0,"No youth competition found for this club.",0,0,2);return 1;}
 uint32_t owner[]={club,0,1};int managed=invoke(0x600c90u,0,3,owner)!=0;
 YouthFixture fixtures[240];YouthStanding table[16];unsigned count=0;
 int fixture_mode=mode!=3;
 if(fixture_mode){
  for(unsigned r=0;r<youth_league_rounds(g);r++)for(unsigned p=0;p<(l->count+1)/2;p++){
   YouthFixture f;if(youth_league_fixture(g,team,r,p,&f) && ((mode!=4 && mode!=6) || f.played) && (mode!=5 || !f.played) && (f.played || opponents_playable(&f)) && (whole || f.home==rd32(g_mem,club) || f.away==rd32(g_mem,club)) && count<240)fixtures[count++]=f;
  }
 }else count=youth_league_table_view(g,team,filter,table);
 /* Next match is the nearest pending fixture, not another full calendar. */
 if((mode==5 || mode==6) && count){unsigned next=0;for(unsigned i=1;i<count;i++)if(mode==5?fixtures[i].date<fixtures[next].date:fixtures[i].played_date>fixtures[next].played_date)next=i;fixtures[0]=fixtures[next];count=1;}

 if(!whole && (mode==5||mode==6)){
  if(count)match_preview(club,team,fixtures,top,managed);
  else cell(area(top+65,1,NULL),0,mode==5?ui_text("No upcoming match.","Nessuna prossima partita."):ui_text("No matches played yet.","Ancora nessuna partita disputata."),0,0,3);
  return 1;
 }
 /* Use one native scrolling grid, as the senior fixtures panel does. */
 put(14,0);
 static const uint8_t fw[]={5,10,2,1,12,3},afw[]={3,8,2,8,8,3},tw[]={4,2,16,0,4,4,4,4,4,4,4};
 const uint8_t *weights=fixture_mode?(whole?afw:fw):tw;unsigned cols=fixture_mode?6:11;
 const char *afh[]={ui_text("Date","Data"),ui_text("Home","Casa"),"",ui_text("Away","Trasferta"),ui_text("Competition","Competizione"),ui_text("Result","Risultato")};
 const char *th[]={"","","","",ui_text("P","Gio"),ui_text("W","Vin"),ui_text("D","Par"),ui_text("L","Per"),ui_text("F","Fat"),ui_text("A","Sub"),ui_text("Pts","Pti")};
 int grid_top=whole&&fixture_mode?top+79:top+65;
 unsigned font=3;uint32_t height=invoke(0x5e5cd0u,0,1,&font);if(!height)height=18;
 unsigned visible=panel_bottom>grid_top+16?(unsigned)(panel_bottom-grid_top-16)/height:1;if(!visible)visible=1;
 /* Native league tables stop after their entries, instead of stretching a
  * short group over the full panel. One header row, then real font-height rows. */
 int grid_bottom=panel_bottom;
 if(!fixture_mode && count+1<visible){visible=count+1;grid_bottom=grid_top+16+(int)(visible*height);}
 memcpy(g_mem+scratch+256,weights,cols);
 uint32_t grid=invoke(0x55fba0u,display(),11,(uint32_t[]){110,(uint32_t)grid_top,780,(uint32_t)grid_bottom,cols,scratch+256,visible,0,2,0,UINT32_MAX});
 if(!fixture_mode)for(unsigned i=4;i<cols;i++)native_list_styled_cell(scratch,grid,i,0,th[i],0,0,1,rd16(g_mem,0xae317eu),rd16(g_mem,0xae3184u));
 else if(whole)for(unsigned i=0;i<cols;i++)native_list_header(display(),scratch,i,afh[i],top+57,cols,weights);
 for(unsigned row=0;row<count && !rt_unwinding;row++){
  char label[128];
  if(fixture_mode){
   YouthFixture *f=fixtures+row;unsigned y,m,d;youth_date_parts(f->date,&y,&m,&d);
   static const char *week_en[]={"Mon","Tue","Wed","Thu","Fri","Sat","Sun"},*week_it[]={"Lun","Mar","Mer","Gio","Ven","Sab","Dom"};
   static const char *month_en[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},*month_it[]={"Gen","Feb","Mar","Apr","Mag","Giu","Lug","Ago","Set","Ott","Nov","Dic"};
   snprintf(label,sizeof label,"%s %u %s",ui_text(week_en[f->date%7],week_it[f->date%7]),d,ui_text(month_en[m-1],month_it[m-1]));
   native_list_styled_cell(scratch,grid,0,row,label,0x7de3u,f->round*8+f->pair,1,rd16(g_mem,0xaebe04u),rd16(g_mem,0xae3184u));
   int home=f->home==rd32(g_mem,club);club_name(whole?f->home:home?f->away:f->home,label);
   native_list_cell(scratch,grid,1,row,label,0x7d5u,rd32(g_mem,0xae23b4u)+(whole?f->home:home?f->away:f->home)*581u,3);
   if(!whole){
    YouthStanding rank[16];unsigned nr=youth_league_table(g,team,rank),opponent=home?f->away:f->home;label[0]=0;
    for(unsigned r=0;r<nr;r++)if(rank[r].club==opponent){snprintf(label,sizeof label,"%u",r+1);break;}
    native_list_styled_cell(scratch,grid,2,row,label,0,0,2,0,rd16(g_mem,0xaebdecu));
   }
   centred_cell(grid,whole?2:3,row,whole?"-":home?ui_text("H","C"):ui_text("A","T"),rd16(g_mem,0xaebde8u));
   if(whole){club_name(f->away,label);native_list_cell(scratch,grid,3,row,label,0x7d5u,rd32(g_mem,0xae23b4u)+f->away*581u,3);}
   int playable=(mode==2||mode==5)&&!f->played && f->date<=youth_matches_today() && managed && (f->home==rd32(g_mem,club)||f->away==rd32(g_mem,club));
   if(f->played)snprintf(label,sizeof label,"%d - %d",whole||home?f->home_goals:f->away_goals,whole||home?f->away_goals:f->home_goals);
   else snprintf(label,sizeof label,"%s",playable?ui_text("Play","Gioca"):"-");
   native_list_styled_cell(scratch,grid,5,row,label,playable?PLAY_ID:f->played?0x7de3u:0,f->round*8+f->pair,1,rd16(g_mem,0xae3192u),rd16(g_mem,0xae3184u));
   snprintf(label,sizeof label,"%s %s",ui_text("League","Campionato"),club_team_name(team));native_list_styled_cell(scratch,grid,4,row,label,0,0,2,0,rd16(g_mem,0xaebdecu));
  }else{
   YouthStanding *r=table+row;snprintf(label,sizeof label,"%u%s",row+1,ui_text(".","\xb0"));native_list_styled_cell(scratch,grid,0,row+1,label,0,0,1,rd16(g_mem,0xaebe04u),rd16(g_mem,0xae3184u));
   club_name(r->club,label);native_list_styled_cell(scratch,grid,2,row+1,label,0x7d5u,rd32(g_mem,0xae23b4u)+r->club*581u,3,0,rd16(g_mem,r->club==rd32(g_mem,club)?0xaebdecu:0xae3184u));
   uint32_t values[]={r->played,r->won,r->drawn,r->lost,r->goals_for,r->goals_against,r->points};
   for(unsigned j=0;j<7;j++){
    snprintf(label,sizeof label,"%u",values[j]);
    if(j==6)native_list_styled_cell(scratch,grid,j+4,row+1,label,0,0,1,rd16(g_mem,0xae3192u),rd16(g_mem,0xae3184u));
    else centred_cell(grid,j+4,row+1,label,rd16(g_mem,0xae3184u));
   }
  }
 }
 if(!count)cell(area(top+100,1,NULL),0,(mode==4||mode==6)?"Ancora nessuna partita disputata.":mode==5?"Nessuna prossima partita.":"No opponents available in this national group.",0,0,2);
 char title[128];if(fixture_mode)snprintf(title,sizeof title,"%s %u/%02u",ui_text("Season","Stagione"),youth_leagues_season(),(youth_leagues_season()+1)%100);else snprintf(title,sizeof title,"%s",ui_text("League Table","Classifica Campionato"));
 panel_title(top+25,message && message_club==club && message_team==team?message:title);
 if(fixture_mode&&!whole&&mode==2){
  /* Native season/organise strip. No archived season or youth friendly API
   * exists yet: keep those controls disabled rather than dispatching seniors. */
  const char *controls[]={ui_text("<< Season","<< Stagione"),ui_text("Season >>","Stagione >>"),ui_text("Cancel","Annulla"),ui_text("Arrange","Organizza")};
  const unsigned x[]={110,235,530,655},right[]={235,360,655,780};
  for(unsigned i=0;i<4;i++){
   snprintf(win_str(scratch),128,"%s",controls[i]);
   uint32_t a[]={1,x[i],(uint32_t)top,right[i],(uint32_t)top+20,0,0,0x30,rd16(g_mem,0xae317eu),0,0xc,1,rd16(g_mem,0xae3184u),scratch,0,0,0,UINT32_MAX};
   invoke(0x55f990u,display(),18,a);
  }
 }
 return 1;
}

int youth_leagues_ui_build(uint32_t club,unsigned team,unsigned mode,int top)
{panel_bottom=519;return build(club,team,mode,top,0,0);}
int youth_leagues_ui_build_panel(uint32_t club,unsigned team,unsigned mode,int top,int bottom)
{panel_bottom=bottom;return build(club,team,mode,top,0,0);}
int youth_leagues_competition_build(uint32_t club,unsigned team,unsigned mode,int top,unsigned filter)
{panel_bottom=519;return build(club,team,mode,top,1,filter);}

int youth_leagues_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t value,int managed)
{
 if(id!=PLAY_ID)return 0;
 if(!managed || !options_bool(OPT_YOUTH_LEAGUES) || !youth_category_enabled_for(club,team) || !youth_club_playable(club) || club!=last_club || team!=last_team || (last_mode!=2 && last_mode!=5) || last_season!=youth_leagues_season() || value>=30*8)return 1;
 uint32_t g=youth_league_find(rd32(g_mem,club));YouthFixture f;
 if(!youth_league_fixture(g,team,value/8,value%8,&f) || !opponents_playable(&f) || (f.home!=rd32(g_mem,club) && f.away!=rd32(g_mem,club)))return 1;
 int result=youth_matches_play(&f);if(rt_unwinding)return 1;
 message_club=club;message_team=team;
 message=result==YOUTH_MATCH_PLAYED?ui_text("Match completed.","Partita completata."):result==YOUTH_MATCH_SHORT?ui_text("Both squads need eleven eligible assigned players.","Servono undici giocatori idonei per squadra."):result==YOUTH_MATCH_BUSY?"A match is active or a youth team has already played today.":result==YOUTH_MATCH_FAILED?"Youth match could not finish; no result was recorded.":"The fixture is already played or not yet due.";
 return 1;
}
