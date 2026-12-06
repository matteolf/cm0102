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
unsigned youth_team_for_club(unsigned club,int age){(void)club;return age<16?CLUB_U16:CLUB_RESERVES;}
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
 check_saved_pyramid_names();
 club_teams_reset();free(g_mem);puts("Actual club removal, source identity and all 70 Under assignments passed");
}
