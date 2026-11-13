/* Native widget services doubled; real youth fixtures/tables are exercised. */
#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_leagues.h"
#include "youth_leagues_ui.h"
#include "youth_matches.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
enum {CLUB=0x20000,DISPLAY=0x600000,STACK=0x100000,S=0xb74450,NODE=0x300000};
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static RtFn functions[4];static unsigned function_count,depth,categories=4,club_count=8;
static uint32_t callbacks[8][5],slots[8][20],heap=0x700000;
static uint32_t unwind_at;
static unsigned bars,dates,links,rank_cells,points_cells,prints,opened,opened_team;
static char heading[256];
int options_bool(OptionId id){(void)id;return 1;}
int options_enum(OptionId id){(void)id;return categories;}
int youth_club_playable(unsigned club){return club>=CLUB&&club<CLUB+club_count*581u;}
int youth_leagues_sync(void){return 1;}
uint32_t youth_matches_today(void){return youth_date(2026,12,1);}
int youth_matches_play(const YouthFixture *f){assert(f->team==slots[depth][1]);return YOUTH_MATCH_SHORT;}
void youth_club_open(uint32_t c,unsigned t){opened=c;opened_team=t;}
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;assert(heap<0x900000);return p;}
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=win_static_alloc(n);memset(g_mem+p,0,n);return p;}
uint32_t rt_host_fn(const char *name,RtFn fn)
{(void)name;for(unsigned i=0;i<function_count;i++)if(functions[i]==fn)return 0x63000000+i*4;assert(function_count<4);functions[function_count]=fn;return 0x63000000+function_count++*4;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==unwind_at){rt_unwinding=1;cpu.esp=0x888;return 0;}
 switch(fn){
 case 0x7fe600:{assert(n==5&&depth<6);depth++;memcpy(callbacks[depth],a,20);memset(slots[depth],0,sizeof slots[depth]);uint32_t node=NODE+depth*0x400;wr32(g_mem,node+0x1f4,depth>1?node-0x400:0);wr32(g_mem,S+0x7e2,node);return 1;}
 case 0x7ff010:assert(a[0]<20);return slots[depth][a[0]];
 case 0x7ff270:assert(a[0]<20);slots[depth][a[0]]=a[1];return 1;
 case 0x41c0d0:return 1;
 case 0x803f30:assert(n==3&&a[0]==0x001f);snprintf(heading,sizeof heading,"%s",win_str(a[2]));return 1;
 case 0x75db00:case 0x5edcc0:assert(n==2);return 1;
 case 0x5ed780:{assert(n==6&&a[1]==9&&a[2]==slots[depth][2]&&!a[5]);assert(rd32(g_mem,a[3])==80&&rd32(g_mem,a[4])==545);bars++;
  const char *labels[]={"Classifica","Risultati","Calendario","Programma","Statistiche Squadre","Statistiche Giocatore","Statistiche Arbitri","Premi","Storia"};
  for(unsigned i=0;i<9;i++){uint32_t p=a[0]+i*0xd4;assert(!strcmp(win_str(p+4),labels[i]));assert(rd32(g_mem,p+0xcc)==0x7de0&&rd32(g_mem,p+0xd0)==i+1);}return 1;}
 case 0x5ed300:assert(n==11&&!strncmp(win_str(a[8]+4),"Visualizza",10));return 1;
 case 0x55f990:assert(n==18);return 1;
 case 0x55fba0:assert(n==11);return 7;
 case 0x803fd0:assert(n==11);return 1;
 case 0x8040a0:assert(n==11);if(a[9]==0x7de3&&a[1]==0)dates++;if(a[9]==0x7d5){links++;assert(a[10]>=CLUB&&a[10]<CLUB+club_count*581u);}return 1;
 case 0x804100:assert(n==9);if(a[1]==0&&a[4]==0x001f){if(strchr(win_str(a[8]),' '))dates++;else rank_cells++;}if(a[1]==8&&a[4]==0x4008)points_cells++;return 1;
 case 0x542100:assert(n==6);snprintf(win_str(a[2]),a[3],"Club %u",rd32(g_mem,a[0]));return 1;
 case 0x600c90:return 1;
 case 0x84c830:assert(n==3&&a[1]>1&&strstr(win_str(rd32(g_mem,a[0])),club_team_name(slots[depth][1])));prints++;return 1;
 case 0x7615d0:return 0;
 case 0x7643d0:return 0xfffffffeu;
 default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
}
static void frame(unsigned which,unsigned arg)
{
 cpu=(Cpu){.esp=STACK,.ebx=91};wr32(g_mem,STACK,0x40000000);wr32(g_mem,STACK+4,arg);
 functions[(callbacks[depth][which]-0x63000000)/4]();if(rt_unwinding)assert(cpu.esp==0x888);else assert(cpu.esp==STACK+4&&cpu.ebx==91);
}
static void click(unsigned id,unsigned value){uint32_t w=DISPLAY+0xba95eu+8;wr16(g_mem,w,id);wr32(g_mem,w+0x40,value);frame(1,0);}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);wr32(g_mem,0x9eb2dc,4);wr32(g_mem,0xb74c4c,DISPLAY);wr32(g_mem,0xae23b4,CLUB);wr32(g_mem,0xae235c,10);wr32(g_mem,0xae2350,1);
 wr16(g_mem,0xae3184,0xffff);wr16(g_mem,0xaebdec,0xffe0);wr16(g_mem,0xae317e,0x8410);
 YouthEntrant entrants[8];for(unsigned i=0;i<8;i++){wr32(g_mem,CLUB+i*581,i);entrants[i]=(YouthEntrant){i,0};}
 assert(youth_leagues_begin(2026,entrants,8));
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
  YouthFixture f;assert(youth_league_fixture(0,t,0,0,&f)&&youth_league_record(&f,t,0));
  youth_competition_open(CLUB,t);assert(slots[depth][1]==t);frame(0,0);assert(strstr(heading,club_team_name(t)));
  assert(rank_cells>=8&&points_cells>=8);dates=links=0;
  click(0x7de0,3);frame(0,0);assert(dates==56&&links==112);
  click(0x7de3,0);assert(slots[depth][2]==10);frame(0,0);click(0xfffe,0);assert(slots[depth][2]==3); /* whole league, not just parent's matches */
  for(unsigned view=1;view<=9;view++){click(0x7de0,view);frame(0,0);assert(slots[depth][2]==view);}
  click(0x7de0,1);click(0x7de2,0);assert(slots[depth][3]==1);click(0x7de1,0);
  click(0x7d5,CLUB+581);assert(opened==CLUB+581&&opened_team==t);
  unsigned saved_depth=depth;categories=0;frame(1,0);assert(cpu.eax==0xfffffffeu&&depth==saved_depth);categories=4;
 }
 assert(depth==4&&prints==4&&bars==48);depth--;assert(slots[depth][1]==CLUB_U16);
 club_count=16;depth=0;wr32(g_mem,0xae235c,18);YouthEntrant largest[16];
 for(unsigned i=0;i<16;i++){wr32(g_mem,CLUB+i*581,i);largest[i]=(YouthEntrant){i,0};}
 assert(youth_leagues_begin(2026,largest,16));youth_competition_open(CLUB,CLUB_U20);dates=links=0;click(0x7de0,3);frame(0,0);
 assert(dates==240&&links==480);click(0x7de1,0);assert(prints==5);
 youth_under_calendar_print(CLUB,CLUB_U20);assert(prints==6);
 unwind_at=0x803f30;frame(0,0);assert(rt_unwinding);rt_unwinding=0;unwind_at=0x7ff010;frame(1,0);assert(rt_unwinding);rt_unwinding=0;unwind_at=0;
 youth_leagues_reset();free(g_mem);puts("PASS four Under categories: native nine-tab frame, complete fixtures, styles, print, links and independent nested state");
}
