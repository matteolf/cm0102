#include "win.h"
#include "club_teams.h"
#include "club_teams_ui.h"
#include "youth_runtime.h"
#include "youth_tactics_ui.h"
#include "youth_leagues_ui.h"
#include "player_visibility.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include <stdio.h>
#define STACK 0xb74450u
#define GROUP_ID 0x7d74u
#define PAGE_ID 0x7d75u
#define MOVE_ID 0x7d76u
#define ROWS 12u
static uint32_t scratch,cache[ROWS],cache_club,press=UINT32_MAX;
static const char *error;
static int enabled(uint32_t club,unsigned t)
{return youth_category_enabled(t) && (t<CLUB_U20 || youth_club_playable(club));}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return v;}
static uint32_t slot(unsigned i){return call(0x7ff010u,STACK,1,&i);}
static void set_slot(unsigned i,uint32_t v){uint32_t a[]={i,v,0};call(0x7ff270u,STACK,3,a);}
static uint32_t display(void){return rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static int own(uint32_t club){uint32_t a[]={club,0,1};return call(0x600c90u,0,3,a)!=0;}
static uint32_t text(const char *s){snprintf(win_str(scratch),128,"%s",s);return scratch;}
static uint32_t area(int y,unsigned columns,const uint8_t *weights)
{if(weights)memcpy(g_mem+scratch+128,weights,columns);uint32_t a[]={110,(uint32_t)y,780,(uint32_t)y+23,columns,weights?scratch+128:0,1,0,1,0,UINT32_MAX};return call(0x55fba0u,display(),11,a);}
static uint32_t cell(uint32_t ar,unsigned col,const char *s,uint32_t id,uint32_t data,unsigned font)
{if(id){uint32_t a[]={ar,col,0,1,0,1,font,rd16(g_mem,0xae3184u),text(s),id==0x7d77u?0:id,data};return call(0x8040a0u,STACK,11,a);}uint32_t a[]={ar,col,0,1,0,1,font,rd16(g_mem,0xae3184u),text(s)};return call(0x804100u,STACK,9,a);}
static unsigned legacy(uint32_t club,uint32_t staff)
{uint32_t a[]={staff,club};return call(0x4cc130u,rd32(g_mem,0xae1050u),2,a)==1?CLUB_RESERVES:CLUB_FIRST;}
static unsigned member(uint32_t club,uint32_t staff)
{return club_team_current(rd32(g_mem,club),rd32(g_mem,staff),legacy(club,staff),(int16_t)rd16(g_mem,staff+0x18));}
static void move_popup(uint32_t button,unsigned row,int age)
{
 uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};
 uint32_t popup=call(0x55fba0u,display(),11,a);
 for(unsigned t=0;t<CLUB_TEAMS;t++)if(enabled(cache_club,t) && club_team_eligible(t,age)){
  uint32_t w[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),text(club_team_name(t)),0,MOVE_ID,row*8+t,popup};
  call(0x55f990u,display(),18,w);
 }
}
void club_teams_ui_build(uint32_t club,int top)
{
 if(!scratch)scratch=rt_alloc_zero(144);
 cache_club=club;memset(cache,0,sizeof cache);
 unsigned group=slot(13),page=slot(14);if(group>=CLUB_TEAMS || !enabled(club,group)){group=0;set_slot(13,0);set_slot(14,0);set_slot(15,0);page=0;}
 uint32_t ar=area(top+3,6,NULL);
 for(unsigned t=0;t<CLUB_TEAMS;t++)if(enabled(club,t))cell(ar,t,club_team_name(t),GROUP_ID,t,1);
 ar=area(top+30,4,NULL);cell(ar,0,"Squad",0x7d78,0,1);cell(ar,1,"Tactics",0x7d78,1,1);cell(ar,2,"Calendar",0x7d78,2,1);cell(ar,3,"Table",0x7d78,3,1);
 if(youth_leagues_ui_build(club,group,slot(15),top))return;
 if(youth_tactics_ui_build(club,group,slot(15),top,own(club)))return;
 uint32_t data=rt_club_roster_data(club,0),capacity=rt_club_roster_capacity(club),count=0;
 for(uint32_t i=0;i<capacity;i++){uint32_t s=rd32(g_mem,data+i*4);if(s && rd32(g_mem,s+0x61) && player_is_visible(s) && member(club,s)==group)count++;if(rt_unwinding)return;}
 unsigned pages=count?(count+ROWS-1)/ROWS:1;if(page>=pages){page=pages-1;set_slot(14,page);}
 const uint8_t weights[]={6,1,2};ar=area(top+57,3,weights);cell(ar,0,"Player",0,0,1);cell(ar,1,"Age",0,0,1);cell(ar,2,"Move to",0,0,1);
 unsigned index=0,row=0;int managed=own(club);
 for(uint32_t i=0;i<capacity && row<ROWS;i++){
  uint32_t s=rd32(g_mem,data+i*4);if(!s || !rd32(g_mem,s+0x61) || !player_is_visible(s) || member(club,s)!=group)continue;
  if(index++<page*ROWS)continue;
  cache[row]=s;int age=(int16_t)rd16(g_mem,s+0x18);
  uint32_t name[]={s,scratch,128,1};call(0x53dba0u,0,4,name);if(rt_unwinding)return;
  char label[128];snprintf(label,sizeof label,"%s",win_str(scratch));
  ar=area(top+84+(int)row*24,3,weights);cell(ar,0,label,0x7d7,s,3);
  snprintf(label,sizeof label,"%d",age);cell(ar,1,label,0,0,1);
  if(managed){uint32_t b=cell(ar,2,"Choose squad",0x7d77,row,1);move_popup(b,row,age);}
  row++;
 }
 ar=area(510,3,NULL);if(page)cell(ar,0,"Previous",PAGE_ID,page-1,1);
 char summary[100];snprintf(summary,sizeof summary,"%u players - %u/%u",count,page+1,pages);cell(ar,1,summary,0,0,1);
 if(page+1<pages)cell(ar,2,"Next",PAGE_ID,page+1,1);
 if(error)cell(area(484,1,NULL),0,error,0,0,1);
 else if(!options_enum(OPT_YOUTH_TEAMS))cell(area(484,1,NULL),0,"Under teams disabled: choose 1-4 in Options.",0,0,1);
 else if(!youth_club_playable(club))cell(area(484,1,NULL),0,"This club uses reserves: its league is not playable.",0,0,1);
}
int club_teams_ui_input(uint32_t club,uint32_t widget)
{
 uint32_t id=(uint16_t)rd32(g_mem,widget),v=rd32(g_mem,widget+0x40);
 if(id!=GROUP_ID && id!=PAGE_ID && id!=MOVE_ID && id!=0x7d78u && !(id>=0x7d80u && id<=0x7d8bu))return 0;
 uint32_t p=win_press_count();if(p==press)return 2;press=p;error=NULL;
 if(id==GROUP_ID){if(v<CLUB_TEAMS && enabled(club,v)){set_slot(13,v);set_slot(14,0);set_slot(15,0);}return 1;}
 if(!enabled(club,slot(13)))return 1;
 if(id==PAGE_ID){if(v<UINT32_MAX/ROWS)set_slot(14,v);return 1;}
 if(id==0x7d78u){if(v==0 || v==1 || v==2 || v==3 || v==4 || v==6 || v==7){set_slot(15,v);set_slot(14,0);}return 1;}
 if(id==0x7d8bu)return youth_leagues_ui_input(club,slot(13),id,v,own(club));
 if(id>=0x7d80u && id<=0x7d8au)return youth_tactics_ui_input(club,slot(13),id,v,own(club));
 if(cache_club!=club || v/8>=ROWS || v%8>=CLUB_TEAMS || !enabled(club,v%8) || !own(club))return 1;
 uint32_t staff=cache[v/8],data=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);int found=0;
 for(uint32_t i=0;i<cap;i++)if(staff && rd32(g_mem,data+i*4)==staff){found=1;break;}
 if(!found || !player_is_visible(staff) || rd32(g_mem,staff)>=rd32(g_mem,0xae2364u)){error="Player no longer available for this club.";return 1;}
 if(!club_team_move_guest(club,staff,v%8))error="Squad change rejected: check age eligibility.";
 return 1;
}
