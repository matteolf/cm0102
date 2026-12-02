#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
int main(int argc,char **argv)
{
 int start_year=argc>1?atoi(argv[1]):2022;
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 strcpy((char*)g_mem+CLUB+4,"Milan");
 uint8_t r[864],h[24]={0};record(r,1,"Late","July",2030,183,"AC Milan");record(r+432,2,"Francesco","Camarda",start_year-14,69,"AC Milan");
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,2);wr32(h,16,432);wr32(h,20,crc(r,864));
 char path[]="/tmp/camarda-2022-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,864,f)==864);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 player_bytes=2*70; /* one spare slot: younger first in catalogue must not consume it */
 date(start_year,200);historical_intake_new_game();
 uint8_t key[32]={2};uint32_t id;assert(intake_ledger_find(key,&id));
 uint32_t s=STAFF_BASE+id*110;assert(rd16(g_mem,s+0x18)==14&&rd32(g_mem,s+0x39)==CLUB);
 assert(g_mem[s+0x5f]!=6&&regen_calls==1);
 unsigned team;assert(club_team_assigned(0,id,&team)&&team==CLUB_U16);
 unlink(path);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("Camarda 2022: active age 14 at Milan despite AC Milan catalogue label");return 0;
}
