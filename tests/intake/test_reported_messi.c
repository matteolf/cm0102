#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
#include "historical_person_fixes.h"
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();date(2001,200);
 const char *first[]={"Francesco","Late","Leo","Missing","Failure","Lionel"};const char *last[]={"Camarda","July","Messi","Club","Retry"};const char *common[]={"","Leo Messi"};names(0,first,6);names(1,last,5);names(2,common,2);
 wr32(g_mem,STAFF_BASE+12,0x1702000+60);wr16(g_mem,STAFF_BASE+16,174);wr16(g_mem,STAFF_BASE+18,1987);wr16(g_mem,STAFF_BASE+0x18,14);wr32(g_mem,STAFF_BASE+0x1a,NATION);
 strcpy((char*)g_mem+NATION+4,"Argentina");wr32(g_mem,0xae2350,2);wr32(g_mem,NATION+290,1);strcpy((char*)g_mem+NATION+290+4,"Spain");wr32(g_mem,CLUB+83,NATION+290);strcpy((char*)g_mem+CLUB+4,"F.C. Barcellona");strcpy((char*)g_mem+CLUB+56,"Barcellona");
 wr16(g_mem,PLAYER_BASE+5,120);uint8_t original[70];memcpy(original,g_mem+PLAYER_BASE,70);
 uint8_t r[432],h[24]={0};record(r,1,"Leo","Messi",1987,174,"F.C. Barcelona C");strcpy((char*)r+300,"Argentina");strcpy((char*)r+248,"Spain");memcpy(r,gold_messi_identity,32);
 assert(intake_ledger_record(r,0));intake_ledger_seal();
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 char path[]="/tmp/reported-messi-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,432,f)==432);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 /* Timeline references a youth team unavailable in the saved club table.
  * The verified parent Barcelona must still be used. */
 char directory[]="/tmp/reported-messi-career-XXXXXX";assert(mkdtemp(directory));
 snprintf(win_game_dir,sizeof win_game_dir,"%s",directory);char timeline[1200],subdir[1200];
 snprintf(subdir,sizeof subdir,"%s/HistoricalCareers",directory);assert(!mkdir(subdir,0700));
 snprintf(timeline,sizeof timeline,"%s/HistoricalCareers/careers.tsv",directory);
 FILE *career=fopen(timeline,"w");assert(career);
 fputs("Lionel Messi\t1987\t174\tArgentina\t20000101\t20030101\tUnavailable Barcelona youth\tSpain\n",career);fclose(career);
 historical_intake_loaded();for(unsigned i=0;i<100;i++)historical_intake_reconcile_poll(rt_site_main_poll);
 assert(!strcmp(win_str(rd32(g_mem,STAFF_BASE+4)),"Lionel"));assert(!rd32(g_mem,STAFF_BASE+12));assert(rd32(g_mem,STAFF_BASE+0x39)==CLUB);
 assert(placed==1&&!regen_calls&&rd32(g_mem,0xae236c)==1&&!memcmp(original,g_mem+PLAYER_BASE,70));
 assert(rd16(g_mem,0x1800000+0x27)==2001&&rd16(g_mem,0x1800000+0x2f)==2003);
 unsigned before=placed;historical_intake_day();for(unsigned i=0;i<100;i++)historical_intake_reconcile_poll(rt_site_main_poll);assert(placed==before);
 /* A subsequent genuine free agency with existing club history is respected. */
 wr32(g_mem,STAFF_BASE+0x39,0);placed=0;date(2002,200);historical_intake_day();for(unsigned i=0;i<100;i++)historical_intake_reconcile_poll(rt_site_main_poll);assert(!placed&&!rd32(g_mem,STAFF_BASE+0x39));
 assert(!memcmp(original,g_mem+PLAYER_BASE,70));unlink(path);unlink(timeline);rmdir(subdir);rmdir(directory);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("PASS reported Messi: Lionel display, localized Barcelona initial contract, no regeneration/duplicate, attributes and later career protected");return 0;
}
