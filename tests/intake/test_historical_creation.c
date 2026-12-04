#define main legacy_intake_harness_main
#include "test_runtime.c"
#undef main
#include <sys/stat.h>
static void idle_polls(unsigned n){while(n--)historical_intake_reconcile_poll(rt_site_main_poll);}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();wr16(g_mem,STAFF_BASE+18,1988);wr16(g_mem,STAFF_BASE+16,69);wr32(g_mem,STAFF_BASE+20,1);
 const char *first[]={"Old","Future"},*last[]={"Player","Child"};names(0,first,2);names(1,last,2);
 uint8_t rows[1296],h[24]={0};record(rows,1,"Old","Player",1900,69,"AC Milan");record(rows+432,2,"Future","Child",1987,69,"AC Milan");
 record(rows+864,3,"Ancient","Player",1875,69,"AC Milan");wr16(rows+864,430,1912);
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,3);wr32(h,16,432);wr32(h,20,crc(rows,sizeof rows));
 char path[]="/tmp/historical-start-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(rows,1,sizeof rows,f)==sizeof rows);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 char root[]="/tmp/career-dates-XXXXXX";assert(mkdtemp(root));snprintf(win_game_dir,sizeof win_game_dir,"%s",root);
 char timeline[1200];snprintf(timeline,sizeof timeline,"%s/HistoricalCareers",root);assert(!mkdir(timeline,0700));strcat(timeline,"/careers.tsv");f=fopen(timeline,"wb");assert(f);
 fputs("Old Player\t1900\t69\tItaly\t19600101\t19800101\tAC Milan\tItaly\nFuture Child\t1987\t69\tItaly\t19700101\t19900101\tUnavailable Club\tItaly\nFuture Child\t1987\t69\tItaly\t19900101\t20000101\tAC Milan\tItaly\n",f);fclose(f);
 uint8_t before[70];memcpy(before,g_mem+PLAYER_BASE,70);date(1970,0);historical_intake_new_game();
 assert(regen_calls==1&&rd32(g_mem,0xae236c)==2&&intake_ledger_sealed()); /* eligible historical actors appear immediately */
 historical_intake_day();idle_polls(4000);uint8_t old_key[32]={1},future_key[32]={2};uint32_t old_id,future_id;
 assert(intake_ledger_find(old_key,&old_id)&&!intake_ledger_find(future_key,&future_id));assert(regen_calls==1&&rd32(g_mem,0xae236c)==2&&!memcmp(before,g_mem+PLAYER_BASE,70));
 date(1999,69);historical_intake_day();idle_polls(4000);
 assert(intake_ledger_find(future_key,&future_id)&&future_id!=old_id&&regen_calls==2&&rd32(g_mem,0xae236c)==3);
 uint8_t ancient_key[32]={3};assert(!intake_ledger_find(ancient_key,&future_id));
 idle_polls(100);assert(regen_calls==2&&!memcmp(before,g_mem+PLAYER_BASE,70));
 unlink(timeline);snprintf(timeline,sizeof timeline,"%s/HistoricalCareers",root);rmdir(timeline);rmdir(root);
 unlink(path);intake_ledger_reset();club_teams_reset();free(g_mem);puts("PASS dated recovery and birthdays, recorded career end rejection without age cutoff, existing attributes preserved");return 0;
}
