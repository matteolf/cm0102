#include "win.h"
#include "club_teams.h"
#include "club_teams_ui.h"
#include "club_foundings.h"
#include "youth_club_screen.h"
#include "youth_runtime.h"
#include "youth_tactics_ui.h"
#include "youth_leagues_ui.h"
#include "player_visibility.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define SORT_ID 0x7d79u
#define SORT_SLOT 27u
#define DIRECTION_SLOT 28u
#define STACK 0xb74450u
#define GROUP_ID 0x7d74u
#define PAGE_ID 0x7d75u
#define MOVE_ID 0x7d76u
#define ROWS 12u
static uint32_t scratch,cache[ROWS],cache_club,press=UINT32_MAX;
static const char *error;
static int enabled(uint32_t club,unsigned t)
{return youth_category_enabled_for(club,t) && (t<CLUB_U20 || youth_club_accessible(club));}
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
{uint32_t a[]={staff,club};return (call(0x4cc130u,rd32(g_mem,0xae1050u),2,a)&0xffu)==2?CLUB_RESERVES:CLUB_FIRST;}
static unsigned member(uint32_t club,uint32_t staff)
{return player_squad_current(club,staff,legacy(club,staff));}
static void move_popup(uint32_t button,unsigned row,int age)
{
 uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};
 uint32_t popup=call(0x55fba0u,display(),11,a);
 for(unsigned t=0;t<CLUB_TEAMS;t++)if(enabled(cache_club,t) && club_team_eligible(t,age) && (t>=CLUB_U20||!player_academy_locked(cache[row]))){
  uint32_t w[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),text(club_team_name(t)),0,MOVE_ID,row*32+t,popup};
  call(0x55f990u,display(),18,w);
 }
}
typedef struct {uint32_t staff,id,team;int age;char name[128],role[128];} SquadRow;
static unsigned sort_field,sort_reverse;
static int row_compare(const void *x,const void *y)
{
 const SquadRow *a=x,*b=y;int c=0;
 if(sort_field==1)c=strcasecmp(a->name,b->name);
 else if(sort_field==2)c=(a->age>b->age)-(a->age<b->age);
 else if(sort_field==3)c=strcasecmp(a->role,b->role);
 else if(sort_field==4)c=(a->team>b->team)-(a->team<b->team);
 if(c)return sort_reverse?(c<0?1:-1):(c<0?-1:1);
 return (a->id>b->id)-(a->id<b->id);
}
typedef struct {
 unsigned club, from, until;
 const char *label;
} ClubStaffEntry;

static const ClubStaffEntry club_staff[] = {
#include "../../../packaging/club-organizations/club-staff.inc"
};

static unsigned club_info_date(void)
{
 static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 int year=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u);
 int leap=year%4==0&&(year%100!=0||year%400==0);
 unsigned month=0;
 while(month<11){
  int length=days[month]+(month==1&&leap);
  if(day<length)break;
  day-=length;
  month++;
 }
 return (unsigned)year*10000+(month+1)*100+(unsigned)day+1;
}

static void club_identity_info(unsigned organization,int top)
{
 int ponte=organization==ORG_YOUTH_ONLY;
 unsigned identity=ponte?VERIFIED_PONTE:VERIFIED_CHIESINA;
 const VerifiedClub *data=verified_clubs+identity;
 char line[128];
 snprintf(line,sizeof line,"%s - founded 1 July %u",ponte?"Youth-only club":"Amateur club",data->founding_year);
 cell(area(top+57,1,NULL),0,line,0,0,1);
 snprintf(line,sizeof line,"%s (PT), Italy",data->city);
 cell(area(top+84,1,NULL),0,line,0,0,1);
 snprintf(line,sizeof line,"%s%s%s",data->ground,data->secondary_ground?" / ":"",data->secondary_ground?data->secondary_ground:"");
 cell(area(top+111,1,NULL),0,line,0,0,1);
 cell(area(top+138,1,NULL),0,ponte?"Home: white and red / Away: blue":"Home: maroon / Away: white",0,0,1);
 unsigned when=club_info_date();
 int y=top+165;
 for(size_t i=0;i<sizeof club_staff/sizeof *club_staff;i++){
  const ClubStaffEntry *entry=club_staff+i;
  if(entry->club!=identity||when<entry->from||when>=entry->until)continue;
  cell(area(y,1,NULL),0,entry->label,0,0,1);
  y+=25;
 }
}
static ClubFounding club_lifecycle(uint32_t club)
{
 uint32_t nation=rd32(g_mem,club+0x53),base=rd32(g_mem,0xae23a8u),count=rd32(g_mem,0xae2350u);
 const char *code=NULL;
 if(base&&nation>=base&&(nation-base)%290u==0&&(nation-base)/290u<count)
  code=win_str(nation+83);
 return club_founding(win_str(club+4),code);
}
static void club_lifecycle_info(ClubFounding found,int top)
{
 char line[128];
 if(found.date){
  snprintf(line,sizeof line,"Fondazione: %02u/%02u/%04u",found.date%100u,found.date/100u%100u,found.date/10000u);
  cell(area(top+57,1,NULL),0,line,0,0,1);
 }
 if(found.end){
  if(found.end<10000u)snprintf(line,sizeof line,"Cessazione documentata: %u (anno)",found.end);
  else snprintf(line,sizeof line,"Cessazione documentata: %02u/%02u/%04u",found.end%100u,found.end/100u%100u,found.end/10000u);
  cell(area(top+84,1,NULL),0,line,0,0,1);
 }
}
void club_teams_ui_build(uint32_t club,int top)
{
 if(!scratch)scratch=rt_alloc_zero(144);
 cache_club=club;memset(cache,0,sizeof cache);
 unsigned group=slot(13),page=slot(14);if(group>CLUB_TEAMS || (group<CLUB_TEAMS && !enabled(club,group))){group=club_youth_only(club)?CLUB_JUNIORES:0;set_slot(13,group);set_slot(14,0);set_slot(15,0);page=0;}
 uint32_t ar;
 if(club_youth_only(club)){
  ar=area(top+3,2,NULL);
  uint32_t button=cell(ar,0,group<CLUB_TEAMS?club_team_name(group):"All squads",0x7d77u,0,1);
  uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};
  uint32_t popup=call(0x55fba0u,display(),11,a);
  for(unsigned t=CLUB_JUNIORES;t<CLUB_TEAMS;t++){
   uint32_t w[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),text(club_team_name(t)),0,GROUP_ID,t,popup};
   call(0x55f990u,display(),18,w);
  }
  cell(ar,1,"All squads",GROUP_ID,CLUB_TEAMS,1);
 }else{
  ar=area(top+3,7,NULL);
  for(unsigned t=0;t<CLUB_JUNIORES;t++)if(enabled(club,t))cell(ar,t,club_team_name(t),GROUP_ID,t,1);
  cell(ar,6,"All squads",GROUP_ID,CLUB_TEAMS,1);
 }
 unsigned organization=club_organization(club);
 ClubFounding found=club_lifecycle(club);
 int information=organization!=ORG_NATIVE||found.date||found.end;
 ar=area(top+30,information?5:4,NULL);cell(ar,0,"Squad",0x7d78,0,1);cell(ar,1,"Tactics",0x7d78,1,1);cell(ar,2,"Calendar",0x7d78,2,1);cell(ar,3,"Table",0x7d78,3,1);
 if(information){
  cell(ar,4,"Information",0x7d78,8,1);
  if(slot(15)==8){
   if(organization!=ORG_NATIVE)club_identity_info(organization,top);
   else club_lifecycle_info(found,top);
   return;
  }
 }
 if(group<CLUB_TEAMS && youth_leagues_ui_build(club,group,slot(15),top))return;
 if(group<CLUB_TEAMS && youth_tactics_ui_build(club,group,slot(15),top,own(club)))return;
 uint32_t data=rt_club_roster_data(club,0),capacity=rt_club_roster_capacity(club),count=0;
 SquadRow *rows=capacity?calloc(capacity,sizeof *rows):NULL;
 if(capacity && !rows)return;
 for(uint32_t i=0;i<capacity;i++){
  uint32_t person=rd32(g_mem,data+i*4);if(!person || !rd32(g_mem,person+0x61) || !player_is_visible(person))continue;
  unsigned team=member(club,person);if(rt_unwinding){free(rows);return;}if(group<CLUB_TEAMS && team!=group)continue;
  SquadRow *r=rows+count++;r->staff=person;r->id=rd32(g_mem,person);r->team=team;r->age=(int16_t)rd16(g_mem,person+0x18);
  uint32_t name[]={person,scratch,128,1};call(0x53dba0u,0,4,name);if(rt_unwinding){free(rows);return;}snprintf(r->name,sizeof r->name,"%s",win_str(scratch));
  uint32_t role[]={rd32(g_mem,person+0x61),scratch,128,1};call(0x53ee50u,0,4,role);if(rt_unwinding){free(rows);return;}snprintf(r->role,sizeof r->role,"%s",win_str(scratch));
 }
 sort_field=slot(SORT_SLOT);sort_reverse=slot(DIRECTION_SLOT)!=0;
 if(sort_field>0 && sort_field<=4 && count>1)qsort(rows,count,sizeof *rows,row_compare);
 unsigned pages=count?(count+ROWS-1)/ROWS:1;if(page>=pages){page=pages-1;set_slot(14,page);}
 const uint8_t weights[]={5,1,3,2,3};ar=area(top+57,5,weights);
 const char *headers[]={"Player","Age","Position","Squad","Move to"};
 for(unsigned c=0;c<5;c++){char h[64];snprintf(h,sizeof h,"%s%s",headers[c],sort_field==c+1?(sort_reverse?" v":" ^"):"");cell(ar,c,h,c<4?SORT_ID:0,c+1,1);}
 int managed=own(club);
 for(unsigned row=0;row<ROWS && page*ROWS+row<count;row++){
  SquadRow *r=rows+page*ROWS+row;cache[row]=r->staff;
  ar=area(top+84+(int)row*24,5,weights);cell(ar,0,r->name,0x7d7,r->staff,3);
  char label[32];snprintf(label,sizeof label,"%d",r->age);cell(ar,1,label,0,0,1);
  cell(ar,2,r->role,0,0,1);cell(ar,3,club_team_name(r->team),0,0,1);
  if(managed){uint32_t button=cell(ar,4,"Choose squad",0x7d77,row,1);move_popup(button,row,r->age);}
 }
 free(rows);
 ar=area(510,3,NULL);if(page)cell(ar,0,"Previous",PAGE_ID,page-1,1);
 char summary[100];snprintf(summary,sizeof summary,"%u players - %u/%u",count,page+1,pages);cell(ar,1,summary,0,0,1);
 if(page+1<pages)cell(ar,2,"Next",PAGE_ID,page+1,1);
 if(error)cell(area(484,1,NULL),0,error,0,0,1);
 else if(!club_youth_only(club)&&!options_enum(OPT_YOUTH_TEAMS))cell(area(484,1,NULL),0,"Under teams disabled: choose 1-4 in Options.",0,0,1);
 else if(!youth_club_accessible(club))cell(area(484,1,NULL),0,"This club uses reserves: its league is not playable.",0,0,1);
}
int club_teams_ui_input(uint32_t club,uint32_t widget)
{
 uint32_t id=(uint16_t)rd32(g_mem,widget),v=rd32(g_mem,widget+0x40);
 if(id!=SORT_ID && id!=GROUP_ID && id!=PAGE_ID && id!=MOVE_ID && id!=0x7d78u && !(id>=0x7d80u && id<=0x7d8bu))return 0;
 uint32_t p=win_press_count();if(p==press)return 2;press=p;error=NULL;
 if(id==GROUP_ID){if(v<CLUB_TEAMS && enabled(club,v)){if(club_youth_only(club)||!youth_club_playable(club)){set_slot(13,v);set_slot(14,0);set_slot(15,0);return 1;}youth_club_open(club,v);return 3;}if(v==CLUB_TEAMS){set_slot(13,v);set_slot(14,0);set_slot(15,0);}return 1;}
 if(slot(13)!=CLUB_TEAMS && !enabled(club,slot(13)))return 1;
 if(id==SORT_ID){if(v>=1 && v<=4){set_slot(DIRECTION_SLOT,slot(SORT_SLOT)==v?!slot(DIRECTION_SLOT):0);set_slot(SORT_SLOT,v);set_slot(14,0);}return 1;}
 if(id==PAGE_ID){if(v<UINT32_MAX/ROWS)set_slot(14,v);return 1;}
 if(id==0x7d78u){if(v==0 || v==1 || v==2 || v==3 || v==4 || v==6 || v==7 || v==8){set_slot(15,v);set_slot(14,0);}return 1;}
 if(id==0x7d8bu)return youth_leagues_ui_input(club,slot(13),id,v,own(club));
 if(id>=0x7d80u && id<=0x7d8au)return youth_tactics_ui_input(club,slot(13),id,v,own(club));
 if(cache_club!=club || v/32>=ROWS || v%32>=CLUB_TEAMS || !enabled(club,v%32) || !own(club))return 1;
 uint32_t staff=cache[v/32],data=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);int found=0;
 for(uint32_t i=0;i<cap;i++)if(staff && rd32(g_mem,data+i*4)==staff){found=1;break;}
 if(!found || !player_is_visible(staff) || rd32(g_mem,staff)>=rd32(g_mem,0xae2364u)){error="Player no longer available for this club.";return 1;}
 if(!club_team_move_guest(club,staff,v%32))error="Squad change rejected: check age eligibility.";
 return 1;
}
