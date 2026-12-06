#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
#include <sys/stat.h>
static void check_raw_placements(int start_screen)
{
 uint8_t r[432],h[24]={0};record(r,1,"First","Actor",1960,0,"AC Milan");memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 char packpath[]="/tmp/roster-pack-XXXXXX";int fd=mkstemp(packpath);assert(fd>=0);FILE *pf=fdopen(fd,"wb");assert(pf);fwrite(h,1,24,pf);fwrite(r,1,432,pf);fclose(pf);setenv("RECOMP_INTAKE_PACK",packpath,1);
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();date(1989,0);
 const char *first[]={"","","First","Second","Third"},*last[]={"","","Actor","Actor","Actor"};names(0,first,5);names(1,last,5);
 wr32(g_mem,0xae235c,2);wr32(g_mem,0xae236c,3);
 for(unsigned c=0;c<2;c++){
  uint32_t at=CLUB+c*581;wr32(g_mem,at,c);strcpy((char*)g_mem+at+4,c?"Other Club":"AC Milan");wr32(g_mem,at+83,0);
  for(unsigned o=215;o<415;o+=4)wr32(g_mem,at+o,35);
  wr32(g_mem,at+215,c);
 }
 for(unsigned i=0;i<40;i++){uint32_t s=STAFF_BASE+i*110;wr32(g_mem,s+4,UINT32_MAX);wr32(g_mem,s+8,UINT32_MAX);wr32(g_mem,s+0x61,UINT32_MAX);}
 for(unsigned i=0;i<3;i++){
  uint32_t s=STAFF_BASE+i*110;wr32(g_mem,s+4,2+i);wr32(g_mem,s+8,2+i);wr32(g_mem,s+12,UINT32_MAX);wr32(g_mem,s+26,0);wr32(g_mem,s+57,i==1?1:0);wr32(g_mem,s+0x61,i);wr16(g_mem,s+18,1960);wr16(g_mem,s+16,0);wr32(g_mem,s+20,1);
 }
 char root[]="/tmp/historical-rosters-XXXXXX";assert(mkdtemp(root));snprintf(win_game_dir,sizeof win_game_dir,"%s",root);
 char path[1200];snprintf(path,sizeof path,"%s/HistoricalCareers",root);assert(!mkdir(path,0700));strcat(path,"/careers.tsv");FILE *f=fopen(path,"wb");assert(f);
 fputs("First Actor\t1960\t0\tItaly\t19870101\t19890101\tAC Milan\tItaly\n"
       "First Actor\t1960\t0\tItaly\t19890101\t19900101\tOther Club\tItaly\n"
       "First Actor\t1960\t0\tItaly\t19890102\t19900101\tAC Milan\tItaly\n"
       "Second Actor\t1960\t0\tItaly\t19880101\t19900101\tAC Milan\tItaly\n"
       "Second Actor\t1960\t0\tItaly\t19870101\t19900101\tAC Milan\tItaly\n"
       "Third Actor\t1960\t0\tItaly\t19870101\t19900101\tOther Club\tItaly\n",f);fclose(f);
 wr32(g_mem,0xae23c8,0x1820000);wr32(g_mem,0xae2370,3);
 assert(historical_intake_prepare("/base",start_screen));historical_intake_before_id_pass();
 assert(rd32(g_mem,STAFF_BASE+57)==1&&rd32(g_mem,STAFF_BASE+110+57)==0);
 assert(rd32(g_mem,STAFF_BASE+220+57)==1);
 assert(rd16(g_mem,STAFF_BASE+62)==0&&rd16(g_mem,STAFF_BASE+64)==1989);
 assert(rd16(g_mem,STAFF_BASE+110+62)==0&&rd16(g_mem,STAFF_BASE+110+64)==1987);
 assert(rd32(g_mem,CLUB+215)==1&&rd32(g_mem,CLUB+581+215)==0);
 historical_intake_after_load();historical_intake_reset();
 unlink(packpath);unlink(path);snprintf(path,sizeof path,"%s/HistoricalCareers",root);rmdir(path);rmdir(root);free(g_mem);
}
int main(void)
{
 check_raw_placements(0);
 check_raw_placements(1);
 puts("PASS historical full-club swaps, start-date boundaries and earliest joined date");return 0;
}
