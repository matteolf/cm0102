#define main legacy_intake_harness_main
#include "test_runtime.c"
#undef main
static void idle_polls(unsigned n){while(n--)historical_intake_reconcile_poll(rt_site_main_poll);}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();wr16(g_mem,STAFF_BASE+18,1988);wr16(g_mem,STAFF_BASE+16,69);wr32(g_mem,STAFF_BASE+20,1);
 const char *first[]={"Old","Future"},*last[]={"Player","Child"};names(0,first,2);names(1,last,2);
 uint8_t rows[864],h[24]={0};record(rows,1,"Old","Player",1950,69,"AC Milan");record(rows+432,2,"Future","Child",1987,69,"AC Milan");
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,2);wr32(h,16,432);wr32(h,20,crc(rows,sizeof rows));
 char path[]="/tmp/historical-start-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(rows,1,sizeof rows,f)==sizeof rows);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 uint8_t before[70];memcpy(before,g_mem+PLAYER_BASE,70);date(1970,0);historical_intake_new_game();
 assert(regen_calls==0&&rd32(g_mem,0xae236c)==1&&intake_ledger_sealed());
 historical_intake_day();idle_polls(4000);uint8_t old_key[32]={1},future_key[32]={2};uint32_t old_id,future_id;
 assert(intake_ledger_find(old_key,&old_id)&&!intake_ledger_find(future_key,&future_id));assert(regen_calls==1&&rd32(g_mem,0xae236c)==2&&!memcmp(before,g_mem+PLAYER_BASE,70));
 date(1999,69);historical_intake_day();idle_polls(4000);
 assert(intake_ledger_find(future_key,&future_id)&&future_id!=old_id&&regen_calls==2&&rd32(g_mem,0xae236c)==3);
 idle_polls(100);assert(regen_calls==2&&!memcmp(before,g_mem+PLAYER_BASE,70));
 unlink(path);intake_ledger_reset();club_teams_reset();free(g_mem);puts("PASS historical creation defers missing/future actors, bounded idle recovery admits eligible players and later birthdays without replacing existing attributes");return 0;
}
