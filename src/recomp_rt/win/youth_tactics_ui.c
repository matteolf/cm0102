#include "win.h"
#include "club_teams.h"
#include "youth_runtime.h"
#include "youth_tactics_ui.h"
#include "player_visibility.h"
#include "youth_settings.h"
#include <stdio.h>
#define S 0xb74450u
#define MODE 0x7d78u
#define PAGE 0x7d75u
#define CHOOSE 0x7d80u
#define SELECT 0x7d81u
#define PRESET 0x7d82u
#define AUTO 0x7d83u
#define CLEAR 0x7d84u
#define CAPTAIN 0x7d85u
#define REMOVE 0x7d86u
#define ROLE 0x7d87u
#define ORDER 0x7d88u
#define PENALTY 0x7d89u
#define UNDO 0x7d8au
#define ROWS 12u
static uint32_t scratch,players[ROWS],last_club,last_team;
static uint32_t invoke(uint32_t f,uint32_t self,int n,const uint32_t *a)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(f,n,a);if(!rt_unwinding)cpu=saved;return v;}
static uint32_t slot(unsigned i){return invoke(0x7ff010u,S,1,&i);}
static void put(unsigned i,uint32_t v){uint32_t a[]={i,v,0};invoke(0x7ff270u,S,3,a);}
static uint32_t display(void){return rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static uint32_t text(const char *s){snprintf(win_str(scratch),128,"%s",s);return scratch;}
static uint32_t area(int y,unsigned columns)
{uint32_t a[]={110,(uint32_t)y,780,(uint32_t)y+23,columns,0,1,0,1,0,UINT32_MAX};return invoke(0x55fba0u,display(),11,a);}
static uint32_t cell(uint32_t a,unsigned c,const char *s,uint32_t id,uint32_t data,unsigned font)
{if(id){uint32_t v[]={a,c,0,1,0,1,font,rd16(g_mem,0xae3184u),text(s),id==ORDER?0:id,data};return invoke(0x8040a0u,S,11,v);}uint32_t v[]={a,c,0,1,0,1,font,rd16(g_mem,0xae3184u),text(s)};return invoke(0x804100u,S,9,v);}
static void name(uint32_t person,char *out)
{if(!person){snprintf(out,128,"Empty");return;}uint32_t a[]={person,scratch,128,1};invoke(0x53dba0u,0,4,a);snprintf(out,128,"%s",win_str(scratch));}
static uint32_t store(void){return rd32(g_mem,0xde1d08u);}
static uint32_t selected(uint32_t club,unsigned team,unsigned index)
{uint32_t a[]={club,index,team};return invoke(0x8968f0u,store(),3,a);}
static unsigned paging(unsigned count)
{unsigned n=count?(count+ROWS-1)/ROWS:1,p=slot(14);if(p>=n){p=n-1;put(14,p);}uint32_t a=area(510,3);char s[64];if(p)cell(a,0,"Previous",PAGE,p-1,1);snprintf(s,sizeof s,"Page %u/%u",p+1,n);cell(a,1,s,0,0,1);if(p+1<n)cell(a,2,"Next",PAGE,p+1,1);return p;}
static void role_name(unsigned i,char *out)
{static const char *const labels[]={"Free kicks (L)","Free kicks (R)","Corners (L)","Corners (R)","Penalties","Playmaker"};snprintf(out,128,"%s - choice %u",labels[i/2],i%2+1);}
static uint32_t role_player(uint32_t club,unsigned team,unsigned role)
{if(role<10){uint32_t a[]={club,role/2,role%2,team};return invoke(0x897990u,store(),4,a);}uint32_t a[]={club,role%2,team};return invoke(0x897dc0u,store(),3,a);}
static void penalty_popup(uint32_t club,unsigned team,uint32_t button,unsigned order)
{
 uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};uint32_t popup=invoke(0x55fba0u,display(),11,a);
 for(unsigned i=0;i<=20;i++){
  char label[128];if(!i)snprintf(label,sizeof label,"Clear");else name(selected(club,team,i-1),label);
  uint32_t w[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),text(label),0,PENALTY,order*32+i,popup};
  invoke(0x55f990u,display(),18,w);
 }
}
int youth_tactics_ui_build(uint32_t club,unsigned team,unsigned mode,int top,int managed)
{
 if(mode!=1 && mode<4)return 0;
 if(!scratch)scratch=rt_alloc_zero(128);
 if(team<CLUB_U20){cell(area(top+57,1),0,"Use the original Tactics screen for First team and Reserves.",0,0,1);return 1;}
 if(!youth_category_enabled_for(club,team)){cell(area(top+57,1),0,"Youth category disabled in Setup.",0,0,1);return 1;}
 if(!youth_context_begin(club,0,team))return 1;
 last_club=club;last_team=team;memset(players,0,sizeof players);
 uint32_t bar=area(top+57,6);cell(bar,0,"Formation",managed?MODE:0,4,1);cell(bar,1,"Auto pick",managed?AUTO:0,0,1);cell(bar,2,"Roles",MODE,6,1);cell(bar,3,"Shootout",MODE,7,1);cell(bar,4,"Clear",managed?CLEAR:0,0,1);cell(bar,5,"Undo",managed?UNDO:0,0,1);
 if(mode==4){
  uint32_t n=rd32(g_mem,store()+0x5fd),ai=rd32(g_mem,store()+0x5f5),page=paging(n);
  for(unsigned r=0;r<ROWS && page*ROWS+r<n;r++){uint32_t a[]={page*ROWS+r,1};uint32_t b=invoke(0x896570u,store(),2,a);if(rt_unwinding)break;char label[128];snprintf(label,sizeof label,"%.63s",b?win_str(b):"Unavailable");cell(area(top+84+(int)r*24,1),0,label,managed?PRESET:0,ai+page*ROWS+r,1);}
 }else if(mode==5){
  uint32_t d=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club),count=0;
  for(unsigned i=0;i<cap;i++){uint32_t p=rd32(g_mem,d+i*4);if(p && rd32(g_mem,p+0x61) && player_is_visible(p) && club_team_matches(rd32(g_mem,club),rd32(g_mem,p),team,(int16_t)rd16(g_mem,p+0x18))==1)count++;}
  unsigned page=paging(count),index=0,row=0;
  for(unsigned i=0;i<cap && row<ROWS;i++){uint32_t p=rd32(g_mem,d+i*4);if(!p || !rd32(g_mem,p+0x61) || !player_is_visible(p) || club_team_matches(rd32(g_mem,club),rd32(g_mem,p),team,(int16_t)rd16(g_mem,p+0x18))!=1)continue;if(index++<page*ROWS)continue;
   char label[128];name(p,label);players[row]=p;uint32_t a=area(top+84+(int)row*24,2);cell(a,0,label,0x7d7,p,3);cell(a,1,"Select",managed?SELECT:0,row,1);row++;
  }
 }else if(mode==6){
  unsigned page=paging(12);
  for(unsigned r=0;r<ROWS && page*ROWS+r<12;r++){unsigned role=page*ROWS+r;char label[128];role_name(role,label);uint32_t a=area(top+84+(int)r*24,3);cell(a,0,label,0,0,1);uint32_t p=role_player(club,team,role);name(p,label);cell(a,1,label,p?0x7d7:0,p,3);cell(a,2,"Choose",managed?ROLE:0,role,1);}
 }else if(mode==7){
  paging(11);
  for(unsigned i=0;i<11;i++){uint32_t q[]={club,i,team};unsigned s=invoke(0x898040u,store(),3,q);char label[128];name(s<20?selected(club,team,s):0,label);uint32_t a=area(top+84+(int)i*24,2);cell(a,0,label,0,0,3);if(managed){uint32_t b=cell(a,1,"Choose",ORDER,i,1);penalty_popup(club,team,b,i);}}
 }else {
  unsigned page=paging(20);
  uint32_t captain_args[]={club,team};uint32_t captain=invoke(0x8976a0u,store(),2,captain_args);
  for(unsigned r=0;r<ROWS && page*ROWS+r<20;r++){
   unsigned index=page*ROWS+r;uint32_t p=selected(club,team,index);char label[128];uint32_t a=area(top+84+(int)r*24,5);
   snprintf(label,sizeof label,index<11?"%u":"Sub %u",index<11?index+1:index-10);cell(a,0,label,0,0,1);name(p,label);cell(a,1,label,p?0x7d7:0,p,3);
   cell(a,2,"Choose",managed?CHOOSE:0,index,1);cell(a,3,p && rd32(g_mem,p)==captain?"Captain":"C",managed && p?CAPTAIN:0,index,1);cell(a,4,"X",managed?REMOVE:0,index,1);
  }
 }
 youth_context_end();return 1;
}
int youth_tactics_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t data,int managed)
{
 if(id<CHOOSE || id>UNDO)return 0;
 if(!managed || team<CLUB_U20 || team>=CLUB_TEAMS || !youth_category_enabled_for(club,team))return 1;
 if(id==CHOOSE && data<20){put(16,data);put(19,0);put(15,5);put(14,0);return 1;}
 if(id==ROLE && data<12){put(16,data);put(19,1);put(15,5);put(14,0);return 1;}
 if(!youth_context_begin(club,0,team))return 1;
 if(id==PRESET){uint32_t a[]={club,data,team};invoke(0x8967d0u,store(),3,a);if(!rt_unwinding){put(15,1);put(14,0);}}
 if(id==AUTO)picker_pick(club,team,1);
 if(id==CLEAR){uint32_t a[]={club,team,1,0};invoke(0x896fe0u,store(),4,a);}
 if(id==UNDO){uint32_t a[]={club,team,1,1};invoke(0x896fe0u,store(),4,a);}
 if(id==CAPTAIN && data<20){uint32_t a[]={club,data,team};invoke(0x897760u,store(),3,a);}
 if(id==REMOVE && data<20){uint32_t a[]={club,data,team};invoke(0x896e90u,store(),3,a);}
 if(id==PENALTY && data/32<11 && data%32<=20){uint32_t a[]={club,data/32,(uint32_t)((int)(data%32)-1),team};invoke(0x898150u,store(),4,a);}
 if(id==SELECT && data<ROWS && last_club==club && last_team==team && players[data] && player_is_visible(players[data])){
  uint32_t p=players[data],target=slot(16);
  if(slot(19)==0 && target<20){uint32_t a[]={club,target,p,team};invoke(0x896a90u,store(),4,a);if(!rt_unwinding)put(15,1);}
  else if(slot(19)==1 && target<12){if(target<10){uint32_t a[]={club,target/2,target%2,p,team};invoke(0x897bb0u,store(),5,a);}else{uint32_t a[]={club,target%2,p,team};invoke(0x897ee0u,store(),4,a);}if(!rt_unwinding)put(15,6);}
  if(!rt_unwinding)put(14,0);
 }
 youth_context_end();return 1;
}
