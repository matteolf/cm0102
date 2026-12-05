#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
int main(int argc,char **argv)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 strcpy((char*)g_mem+CLUB+4,"Milan");
 strcpy((char*)g_mem+NATION+4,"Italia");
 uint8_t r[432],h[24]={0};record(r,1,"Francesco","Camarda",2008,69,"AC Milan");
 const char *actual=getenv("CAMARDA_RECORD");
 if(actual){FILE *source=fopen(actual,"rb");assert(source&&fread(r,1,432,source)==432);fclose(source);}
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 char path[]="/tmp/camarda-2022-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,432,f)==432);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 /* Reproduce the January start with the actual legacy Milan interval installed. */
 char root[]="/tmp/camarda-career-XXXXXX";assert(mkdtemp(root));
 snprintf(win_game_dir,sizeof win_game_dir,"%s",root);
 char directory[256],timeline[256];
 snprintf(directory,sizeof directory,"%s/HistoricalCareers",root);
 assert(!mkdir(directory,0700));
 snprintf(timeline,sizeof timeline,"%s/HistoricalCareers/careers.tsv",root);
 f=fopen(timeline,"wb");assert(f);
 assert(fputs("Francesco Camarda\t2008\t69\tItaly\t20230701\t99991231\tAC Milan\tItaly\n",f)>=0);
 assert(!fclose(f));
 date(2022,0);
 if(argc==2&&!strcmp(argv[1],"new")){
  historical_intake_new_game();
 }else{
  historical_intake_loaded();
  for(unsigned poll=0;poll<200;poll++)historical_intake_reconcile_poll(rt_site_main_poll);
 }
 uint8_t key[32];memcpy(key,r,32);uint32_t id;assert(intake_ledger_find(key,&id));
 uint32_t s=STAFF_BASE+id*110;assert(rd16(g_mem,s+0x18)==13&&rd32(g_mem,s+0x39)==CLUB);
 assert(g_mem[s+0x5f]!=6&&regen_calls==1);
 unsigned team;assert(club_team_assigned(0,id,&team)&&team==CLUB_U14);
 historical_intake_loaded();
 for(unsigned poll=0;poll<200;poll++)historical_intake_reconcile_poll(rt_site_main_poll);
 assert(regen_calls==1); /* reload never duplicates the recovered identity */
 assert(!unlink(timeline)&&!rmdir(directory)&&!rmdir(root));
 unlink(path);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("January 2022: Camarda active at age 13 in Milan Under 14 with legacy timeline");return 0;
}
