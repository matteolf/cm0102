/* Native competition chrome for each Under category. Dedicated fixture/table
 * data never masquerade as senior competition IDs or first/reserve bank IDs. */
#include "win.h"
#include "club_teams.h"
#include "youth_club_screen.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include "youth_leagues_ui.h"
#include "youth_settings.h"
#include "ui_strings.h"
#include "native_list.h"
#define S 0xb74450u
#define TAB_ID 0x7de0u
#define PRINT_ID 0x7de1u
#define VIEW_ID 0x7de2u
#define ITEM 0xd4u
static uint32_t scratch,print_data;
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *a)
{return native_list_call(fn,self,n,a);}
static uint32_t slot(unsigned n){return call(0x7ff010u,S,1,&n);}
static void put(unsigned n,uint32_t v){uint32_t a[]={n,v,0};call(0x7ff270u,S,3,a);}
static uint32_t disp(void){return rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static uint32_t text(const char *s){win_put_str(scratch,s,256);return scratch;}
static int available(uint32_t club,unsigned team)
{return club&&team>=CLUB_U20&&team<CLUB_TEAMS&&youth_category_enabled_for(club,team)&&youth_club_playable(club);}
static void title(char out[256],uint32_t club,unsigned team)
{
 const char *country="";uint32_t nation=rd32(g_mem,club+0x53);
 if(nation)country=win_str(nation+4);
 snprintf(out,256,"%s %s - %.100s",ui_text("League","Campionato"),club_team_name(team),country);
}
static void label(const char *s,int y)
{
 uint32_t a[]={110,(uint32_t)y,780,(uint32_t)y+25,1,0,1,3,rd16(g_mem,0xaebdecu),text(s),0};
 call(0x803fd0u,S,11,a);
}
static void empty_grid(unsigned view)
{
 static const uint8_t pw[]={12,2,2,2,2,2},rw[]={12,2,2,2},hw[]={4,12,12};
 const uint8_t *weights=view==7?rw:view>=8?hw:pw;unsigned cols=view==7?4:view>=8?3:6;
 const char *players[]={ui_text("Player","Giocatore"),ui_text("Apps","Pres."),ui_text("Goals","Gol"),"Assist",ui_text("MoM","U.P."),ui_text("Av R","M Voto")};
 const char *refs[]={ui_text("Referee","Arbitro"),ui_text("Apps","Pres."),ui_text("Yellow","Gialli"),ui_text("Red","Rossi")};
 const char *hist[]={ui_text("Season","Stagione"),ui_text("Winner","Vincitore"),ui_text("Runner-up","Secondo")};
 const char **head=view==7?refs:view>=8?hist:players;
 memcpy(g_mem+scratch+256,weights,cols);
 for(unsigned i=0;i<cols;i++)native_list_header(disp(),scratch,i,head[i],174,cols,weights);
 (void)native_list_area(disp(),scratch+256,196,519,cols,20);
 label(ui_text("No records available.","Nessun dato disponibile."),215);
}
static void honours(uint32_t club,unsigned team,unsigned view)
{
 YouthStanding rows[16];uint32_t g=youth_league_find(rd32(g_mem,club));const YouthLeague *l=youth_league(g);
 unsigned n=youth_league_table(g,team,rows);int complete=l&&n>1;
 for(unsigned i=0;i<n;i++)if(rows[i].played!=2*(n-1))complete=0;
 if(!complete){empty_grid(view);return;}
 static const uint8_t weights[]={4,12,12};memcpy(g_mem+scratch+256,weights,3);
 const char *headers[]={ui_text("Season","Stagione"),ui_text("Winner","Vincitore"),ui_text("Runner-up","Secondo")};
 for(unsigned i=0;i<3;i++)native_list_header(disp(),scratch,i,headers[i],174,3,weights);
 uint32_t grid=native_list_area(disp(),scratch+256,196,519,3,20);char value[128];
 snprintf(value,sizeof value,"%u/%02u",youth_leagues_season(),(youth_leagues_season()+1)%100);
 native_list_cell(scratch,grid,0,0,value,0,0,2);
 uint32_t base=rd32(g_mem,0xae23b4u);
 for(unsigned i=0;i<2;i++){
  uint32_t p=base+rows[i].club*581u,a[]={p,0,scratch+512,128,3,1};call(0x542100u,0,6,a);
  native_list_cell(scratch,grid,i+1,0,win_str(scratch+512),0x7d5u,p,2);
 }
}
static void match_detail(uint32_t club,unsigned team,uint32_t key)
{
 YouthFixture f;uint32_t g=youth_league_find(rd32(g_mem,club));
 if(!youth_league_fixture(g,team,key/8,key%8,&f)){label(ui_text("Match unavailable.","Partita non disponibile."),174);return;}
 char home[128],away[128],line[256];uint32_t base=rd32(g_mem,0xae23b4u),a[]={base+f.home*581u,0,scratch+512,128,3,1};
 call(0x542100u,0,6,a);snprintf(home,sizeof home,"%s",win_str(scratch+512));a[0]=base+f.away*581u;call(0x542100u,0,6,a);snprintf(away,sizeof away,"%s",win_str(scratch+512));
 snprintf(line,sizeof line,"%.100s - %.100s",home,away);label(line,174);
 unsigned y,m,d;youth_date_parts(f.played?f.played_date:f.date,&y,&m,&d);snprintf(line,sizeof line,"%02u/%02u/%u",d,m,y);label(line,209);
 if(f.played)snprintf(line,sizeof line,"%d - %d",f.home_goals,f.away_goals);else snprintf(line,sizeof line,"%s",ui_text("To be played","Da disputare"));label(line,244);
}
static void build(void)
{
 uint32_t club=slot(0);unsigned team=slot(1),view=slot(2);if(rt_unwinding)return;
 if(!available(club,team)){rt_ret_cdecl(0xfffffffeu);return;}
 if(!scratch)scratch=win_static_alloc(3072);
 uint32_t ch=(uint16_t)rd16(g_mem,S+0x382au),node=ch<16?rd32(g_mem,S+ch*0x300u+0x7e2u):0,prev=node?rd32(g_mem,node+0x1f4):0;
 call(0x41c0d0u,0,1,(uint32_t[]){prev?prev+0x1fc:0});
 char heading[256];title(heading,club,team);
 call(0x803f30u,S,3,(uint32_t[]){0x001fu,rd16(g_mem,0xae3184u),text(heading)});
 call(0x75db00u,0,2,(uint32_t[]){4,0});
 static const char *en[]={"Table","Results","Fixtures","Schedule","Team Stats","Player Stats","Referee Stats","Awards","History"};
 static const char *it[]={"Classifica","Risultati","Calendario","Programma","Statistiche Squadre","Statistiche Giocatore","Statistiche Arbitri","Premi","Storia"};
 uint32_t items=scratch+768;
 for(unsigned i=0;i<9;i++){uint32_t at=items+i*ITEM;memset(g_mem+at,0,ITEM);wr16(g_mem,at,0xffff);win_put_str(at+4,ui_text(en[i],it[i]),0xc8);wr32(g_mem,at+0xcc,TAB_ID);wr32(g_mem,at+0xd0,i+1);}
 wr32(g_mem,scratch+660,80);wr32(g_mem,scratch+664,545);
 call(0x5ed780u,0,6,(uint32_t[]){items,9,view,scratch+660,scratch+664,0});
 /* Native print button and View control, matching the senior frame. */
 uint32_t print=text(ui_text("Print","Stampa"));
 call(0x55f990u,disp(),18,(uint32_t[]){1,700,16,785,36,0,0,0x30,rd16(g_mem,0xae317eu),0,0xc,1,rd16(g_mem,0xae3184u),print,0,PRINT_ID,0,UINT32_MAX});
 uint32_t item=scratch+2816;memset(g_mem+item,0,ITEM);wr16(g_mem,item,0xffff);win_put_str(item+4,(view!=1&&view!=5)?ui_text("View","Visualizza"):slot(3)==1?ui_text("View: Home","Visualizza: Casa"):slot(3)==2?ui_text("View: Away","Visualizza: Trasferta"):ui_text("View: Overall","Visualizza: Totale"),0xc8);wr32(g_mem,item+0xcc,(view==1||view==5)?VIEW_ID:0);
 call(0x5ed300u,0,11,(uint32_t[]){110,122,250,143,2,2,1,1,item,0,0});
 if(view==10)match_detail(club,team,slot(4));
 else if(!youth_leagues_sync()){label(ui_text("Competition unavailable.","Campionato non disponibile."),174);}
 else if(view<=4||view==5){
  unsigned mode=view==1||view==5?3:view==2?4:view==3?2:7;
  youth_leagues_competition_build(club,team,mode,110,slot(3));
 }else if(view>=8)honours(club,team,view);
 else empty_grid(view);
 call(0x5edcc0u,0,2,(uint32_t[]){1,0});
 if(!rt_unwinding)rt_ret_cdecl(0);
}
static void print_view(uint32_t club,unsigned team,unsigned view,unsigned filter,int only_club,uint32_t key)
{
 /* Reuse the existing native PDF print job with Under data only. */
 if(!print_data)print_data=win_static_alloc(65536);
 char heading[256];title(heading,club,team);
 uint32_t lines=print_data,texts=print_data+1024;unsigned n=0;
 win_put_str(texts,heading,256);wr32(g_mem,lines+4*n++,texts);texts+=256;
 YouthStanding rows[16];uint32_t g=youth_league_find(rd32(g_mem,club));unsigned count=youth_league_table_view(g,team,filter,rows);
 if(view==1||view==5){
  win_put_str(texts,"Club                    P W D L GF GA Pts",256);wr32(g_mem,lines+4*n++,texts);texts+=256;
  for(unsigned i=0;i<count;i++){
   uint32_t p=rd32(g_mem,0xae23b4u)+rows[i].club*581u,a[]={p,0,scratch+512,128,3,1};call(0x542100u,0,6,a);
   snprintf(win_str(texts),256,"%-24.24s %u %u %u %u %u %u %u",win_str(scratch+512),rows[i].played,rows[i].won,rows[i].drawn,rows[i].lost,rows[i].goals_for,rows[i].goals_against,rows[i].points);
   wr32(g_mem,lines+4*n++,texts);texts+=256;
  }
 }else if(view>=2&&view<=4){
  const YouthLeague *league=youth_league(g);
  for(unsigned r=0;league&&r<youth_league_rounds(g);r++)for(unsigned p=0;p<(league->count+1)/2;p++){
   YouthFixture f;if(!youth_league_fixture(g,team,r,p,&f)||(view==2&&!f.played)||(only_club&&f.home!=rd32(g_mem,club)&&f.away!=rd32(g_mem,club)))continue;
   char home[128],away[128],score[32];uint32_t base=rd32(g_mem,0xae23b4u),a[]={base+f.home*581u,0,scratch+512,128,3,1};call(0x542100u,0,6,a);snprintf(home,sizeof home,"%s",win_str(scratch+512));
   a[0]=base+f.away*581u;call(0x542100u,0,6,a);snprintf(away,sizeof away,"%s",win_str(scratch+512));
   unsigned y,m,d;youth_date_parts(f.date,&y,&m,&d);if(f.played)snprintf(score,sizeof score,"%d-%d",f.home_goals,f.away_goals);else strcpy(score,"---");
   snprintf(win_str(texts),256,"%02u/%02u/%u %-24.24s - %-24.24s %s",d,m,y,home,away,score);wr32(g_mem,lines+4*n++,texts);texts+=256;
  }
 }else if(view==10){
  YouthFixture f;
  if(youth_league_fixture(g,team,key/8,key%8,&f)){
   char home[128],away[128],score[32];uint32_t base=rd32(g_mem,0xae23b4u),a[]={base+f.home*581u,0,scratch+512,128,3,1};call(0x542100u,0,6,a);snprintf(home,sizeof home,"%s",win_str(scratch+512));a[0]=base+f.away*581u;call(0x542100u,0,6,a);snprintf(away,sizeof away,"%s",win_str(scratch+512));
   unsigned y,m,d;youth_date_parts(f.played?f.played_date:f.date,&y,&m,&d);if(f.played)snprintf(score,sizeof score,"%d-%d",f.home_goals,f.away_goals);else strcpy(score,"---");
   snprintf(win_str(texts),256,"%02u/%02u/%u %.70s - %.70s %s",d,m,y,home,away,score);wr32(g_mem,lines+4*n++,texts);
  }
 }else{win_put_str(texts,ui_text("No records available.","Nessun dato disponibile."),256);wr32(g_mem,lines+4*n++,texts);}
 call(0x84c830u,0,3,(uint32_t[]){lines,n,80});
}
static void input(void)
{
 uint32_t club=slot(0);unsigned team=slot(1);if(rt_unwinding)return;
 if(!available(club,team)){rt_ret_cdecl(0xfffffffeu);return;}
 uint32_t arg=rt_arg(0);int clicked=(int16_t)arg;uint32_t id=0,value=0;
 if(clicked>=0&&clicked<1200){uint32_t w=disp()+0xba95eu+8+(uint32_t)clicked*0x18cu;id=rd16(g_mem,w);value=rd32(g_mem,w+0x40);}
 if(id==0x7de3u){YouthFixture f;if(youth_league_fixture(youth_league_find(rd32(g_mem,club)),team,value/8,value%8,&f)){put(5,slot(2));put(4,value);put(2,10);}rt_ret_cdecl(0xfffffff5u);return;}
 if(id==0xfffeu&&slot(2)==10){put(2,slot(5));rt_ret_cdecl(0xfffffff5u);return;}
 if(id==TAB_ID&&value>=1&&value<=9){put(2,value);put(14,0);rt_ret_cdecl(0xfffffff5u);return;}
 if(id==0x7d5u){youth_club_open(value,team);rt_ret_cdecl(0);return;}
 if(id==PRINT_ID){print_view(club,team,slot(2),slot(3),0,slot(4));if(!rt_unwinding)rt_ret_cdecl(0xfffffff5u);return;}
 if(id==VIEW_ID){if(slot(2)==1||slot(2)==5)put(3,(slot(3)+1)%3);rt_ret_cdecl(0xfffffff5u);return;}
 if(id==0x7d8bu){int managed=call(0x600c90u,0,3,(uint32_t[]){club,0,1})!=0;youth_leagues_ui_input(club,team,id,value,managed);if(!rt_unwinding)rt_ret_cdecl(0xfffffff5u);return;}
 uint32_t result=call(0x7615d0u,0,1,&arg);if(!result&&!rt_unwinding)result=call(0x7643d0u,0,1,&arg);
 if(!rt_unwinding)rt_ret_cdecl(result);
}
static int open_screen(uint32_t club,unsigned team)
{
 if(!available(club,team))return 0;
 if(!scratch)scratch=win_static_alloc(3072);
 uint32_t a[]={rt_host_fn("youth_competition_build",build),rt_host_fn("youth_competition_input",input),0,0,0};
 if(!call(0x7fe600u,S,5,a)||rt_unwinding)return 0;
 put(0,club);put(1,team);put(2,1);return 1;
}

void youth_competition_open(uint32_t club,unsigned team){(void)open_screen(club,team);}
void youth_competition_open_fixture(uint32_t club,unsigned team,uint32_t key)
{
 YouthFixture f;if(!available(club,team)||!youth_league_fixture(youth_league_find(rd32(g_mem,club)),team,key/8,key%8,&f))return;
 if(open_screen(club,team)){put(5,3);put(4,key);put(2,10);}
}

void youth_under_calendar_print(uint32_t club,unsigned team)
{
 if(!available(club,team))return;
 if(!scratch)scratch=win_static_alloc(3072);
 print_view(club,team,3,0,1,0);
}
