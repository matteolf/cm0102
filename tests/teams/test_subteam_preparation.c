/* File repair and new-game assignment, with real serializer and squad storage. */
#include "win.h"
#include "subteam_preparation.h"
#include "season_records.h"
#include "club_teams.h"
#include <assert.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;char win_game_dir[1024];static const char *selected;
const char *win_data_set_dir(void){return selected;}
static int starting_youth_fixture;
unsigned youth_team_for_club(unsigned club,int age)
{
 if(starting_youth_fixture){
  if(rd32(g_mem,club)==1)return CLUB_FIRST;
  if(age<14)return CLUB_U14;
  if(age<16)return CLUB_U16;
  if(age<18)return CLUB_U18;
  return age<20?CLUB_U20:CLUB_RESERVES;
 }
 return age<16?CLUB_U16:CLUB_RESERVES;
}
int club_team_move_guest(uint32_t club,uint32_t person,unsigned team)
{return club_team_move(rd32(g_mem,club),rd32(g_mem,person),team,(int16_t)rd16(g_mem,person+0x18));}
unsigned youth_squad_for_club(unsigned club,int age){return youth_team_for_club(club,age);}
void rt_fatal(const char *fmt,...){(void)fmt;abort();}
static void check_saved_pyramid_names(void)
{
 const uint32_t clubs=0x500000,nations=0x600000;
 wr32(g_mem,0xae23b4,clubs);wr32(g_mem,0xae235c,8);
 wr32(g_mem,0xae23a8,nations);wr32(g_mem,0xae2350,2);
 memcpy(g_mem+nations+83,"ITA",4);
 memcpy(g_mem+nations+290+83,"ARG",4);
 for(unsigned i=0;i<8;i++){
  uint32_t club=clubs+i*581;
  wr32(g_mem,club+83,i==2?nations+290:nations);
  strcpy(win_str(club+4),i==1?"AIK":i==3?"MONTAGNA PISTOIESE B":"VIRTUS BOTTEGONE");
  strcpy(win_str(club+56),i==1?"AIK":i==3?"MONTAGNA PISTOIESE B":"VIRTUS BOTTEGONE");
  wr32(g_mem,club+87,0x640000);
 }
 season_records_normalize_saved_pyramid_names();
 season_records_normalize_saved_pyramid_names();
 assert(!strcmp(win_str(clubs+4),"Virtus Bottegone")&&!strcmp(win_str(clubs+56),"Virtus Bottegone"));
 assert(!strcmp(win_str(clubs+581+4),"AIK"));
 assert(!strcmp(win_str(clubs+2*581+4),"VIRTUS BOTTEGONE"));
 assert(!strcmp(win_str(clubs+3*581+4),"Montagna Pistoiese B"));
 assert(!strcmp(win_str(clubs+4*581+4),"VIRTUS BOTTEGONE"));
 assert(rd32(g_mem,clubs+87)==0x640000 && rd32(g_mem,clubs+83)==nations);
}
int main(int argc,char **argv)
{
 assert(argc==2);selected=argv[1];char report[512];assert(season_records_prepare_subteams(selected,report,sizeof report));puts(report);
 char c[65],s[65];assert(gold_subteams_original(selected,c,s));assert(strlen(c)==64&&strlen(s)==64);
 g_mem=calloc(1,0x1000000);assert(g_mem);uint32_t staff=0x200000,first=0x300000,last=0x310000,clubs=0x500000;
 wr32(g_mem,0xae23bc,staff);wr32(g_mem,0xae2364,70);
 for(unsigned i=0;i<3;i++)wr32(g_mem,clubs+i*581,i);
 for(unsigned i=0;i<70;i++){
  uint32_t p=staff+i*110;wr32(g_mem,p,i);wr32(g_mem,p+0x61,0x400000+i*70);wr32(g_mem,p+0x39,clubs+(i<65?0:581));wr16(g_mem,p+0x18,14);g_mem[p+0x5f]=2;
  wr32(g_mem,p+4,first+i*60);wr32(g_mem,p+8,last+i*60);snprintf(win_str(first+i*60),60,"First%u",i);snprintf(win_str(last+i*60),60,"Last%u",i);
 }
 season_records_assign_subteams();
 for(unsigned i=0;i<70;i++){unsigned t;assert(club_team_assigned(i<65?0:1,i,&t)&&t==CLUB_U16);}
 assert(season_records_prepare_subteams(selected,report,sizeof report));puts(report);
 club_teams_reset();
 starting_youth_fixture=1;
 wr32(g_mem,0xae23b4,clubs);wr32(g_mem,0xae235c,3);
 wr32(g_mem,0xae2364,8);
 for(unsigned i=0;i<8;i++)wr16(g_mem,staff+i*110+0x18,i<5?13+i*2:13);
 wr32(g_mem,staff+5*110+0x39,clubs+581);
 wr32(g_mem,staff+6*110+0x61,0);
 wr32(g_mem,staff+7*110+0x39,0);
 assert(club_team_move(0,0,CLUB_FIRST,13));
 season_records_assign_starting_youth();
 const unsigned expected[]={CLUB_U14,CLUB_U16,CLUB_U18,CLUB_U20};
 for(unsigned i=0;i<4;i++){
  unsigned team;
  assert(club_team_assigned(0,i,&team)&&team==expected[i]);
  assert(club_team_matches(0,i,CLUB_FIRST,13+(int)i*2)==0);
 }
 unsigned team;
 assert(!club_team_assigned(0,4,&team)&&!club_team_assigned(1,5,&team));
 assert(!club_team_assigned(0,6,&team)&&!club_team_assigned(0,7,&team));
 assert(club_team_move(0,0,CLUB_FIRST,13));
 assert(season_records_reassign_youth(clubs+581)==0);
 assert(club_team_matches(0,0,CLUB_FIRST,13)==1);
 assert(season_records_reassign_youth(clubs)==1);
 assert(club_team_matches(0,0,CLUB_U14,13)==1);
 assert(season_records_reassign_youth(clubs)==0);
 check_saved_pyramid_names();
 club_teams_reset();free(g_mem);puts("Actual club removal, source identity and all 70 Under assignments passed");
}
