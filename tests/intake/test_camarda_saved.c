#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 strcpy((char*)g_mem+CLUB+4,"Milan");
 uint8_t r[432],h[24]={0};record(r,1,"Francesco","Camarda",2008,69,"AC Milan");
 const char *actual=getenv("CAMARDA_RECORD");
 if(actual){FILE *source=fopen(actual,"rb");assert(source&&fread(r,1,432,source)==432);fclose(source);}
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 char path[]="/tmp/camarda-2022-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,432,f)==432);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 date(2022,200);historical_intake_loaded();
 for(unsigned poll=0;poll<200;poll++)historical_intake_reconcile_poll(rt_site_main_poll);
 uint8_t key[32];memcpy(key,r,32);uint32_t id;assert(intake_ledger_find(key,&id));
 uint32_t s=STAFF_BASE+id*110;assert(rd16(g_mem,s+0x18)==14&&rd32(g_mem,s+0x39)==CLUB);
 assert(g_mem[s+0x5f]!=6&&regen_calls==1);
 unsigned team;assert(club_team_assigned(0,id,&team)&&team==CLUB_U16);
 historical_intake_loaded();
 for(unsigned poll=0;poll<200;poll++)historical_intake_reconcile_poll(rt_site_main_poll);
 assert(regen_calls==1); /* reload never duplicates the recovered identity */
 unlink(path);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("Camarda 2022: active age 14 at Milan despite AC Milan catalogue label");return 0;
}
