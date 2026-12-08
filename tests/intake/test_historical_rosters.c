#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
#include <sys/stat.h>
static void check_raw_placements(int start_screen,int shift)
{
 uint8_t r[2*432],h[24]={0};
 record(r,1,"First","Actor",1960,0,"AC Milan");
 record(r+432,2,"Metadata","Actor",1960,0,"AC Milan");
 wr16(r+432,430,1988);
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,2);wr32(h,16,432);wr32(h,20,crc(r,sizeof r));
 char packpath[]="/tmp/roster-pack-XXXXXX";int fd=mkstemp(packpath);assert(fd>=0);
 FILE *pf=fdopen(fd,"wb");assert(pf);fwrite(h,1,24,pf);fwrite(r,1,sizeof r,pf);fclose(pf);
 setenv("RECOMP_INTAKE_PACK",packpath,1);
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();date(1989,0);
 const char *first[]={"","","First","Second","Third","Retired","Gap","Unresolved","Unknown","Metadata"},*last[]={"","","Actor","Actor","Actor","Actor","Actor","Actor","Actor","Actor"};names(0,first,10);names(1,last,10);
 wr32(g_mem,0xae235c,2);wr32(g_mem,0xae236c,8);
 for(unsigned c=0;c<2;c++){
  uint32_t at=CLUB+c*581;wr32(g_mem,at,c);strcpy((char*)g_mem+at+4,c?"Other Club":"AC Milan");wr32(g_mem,at+83,0);
  for(unsigned o=215;o<415;o+=4)wr32(g_mem,at+o,35);
  wr32(g_mem,at+215,c);
 }
 for(unsigned i=0;i<40;i++){uint32_t s=STAFF_BASE+i*110;wr32(g_mem,s+4,UINT32_MAX);wr32(g_mem,s+8,UINT32_MAX);wr32(g_mem,s+0x61,UINT32_MAX);}
 for(unsigned i=0;i<8;i++){
  uint32_t s=STAFF_BASE+i*110;wr32(g_mem,s+4,2+i);wr32(g_mem,s+8,2+i);wr32(g_mem,s+12,UINT32_MAX);wr32(g_mem,s+26,0);wr32(g_mem,s+57,i==1?1:0);wr32(g_mem,s+0x61,i);wr16(g_mem,s+18,1960-shift);wr16(g_mem,s+16,0);wr32(g_mem,s+20,1);
 }
 wr32(g_mem,CLUB+219,3);wr32(g_mem,CLUB+223,4);wr32(g_mem,CLUB+227,7);
 char root[]="/tmp/historical-rosters-XXXXXX";assert(mkdtemp(root));snprintf(win_game_dir,sizeof win_game_dir,"%s",root);
 char path[1200];snprintf(path,sizeof path,"%s/HistoricalCareers",root);assert(!mkdir(path,0700));strcat(path,"/careers.tsv");FILE *f=fopen(path,"wb");assert(f);
 fputs("First Actor\t1960\t0\tItaly\t19870101\t19890701\tAC Milan\tItaly\n"
       "First Actor\t1960\t0\tItaly\t19890701\t19900101\tOther Club\tItaly\n"
       "First Actor\t1960\t0\tItaly\t19890702\t19900101\tAC Milan\tItaly\n"
       "Second Actor\t1960\t0\tItaly\t19880101\t19900101\tAC Milan\tItaly\n"
       "Second Actor\t1960\t0\tItaly\t19870101\t19900101\tAC Milan\tItaly\n"
       "Third Actor\t1960\t0\tItaly\t19870101\t19900101\tOther Club\tItaly\n"
       "Retired Actor\t1960\t0\tItaly\t19870101\t19890701\tAC Milan\tItaly\n"
       "Gap Actor\t1960\t0\tItaly\t19870101\t19880101\tAC Milan\tItaly\n"
       "Gap Actor\t1960\t0\tItaly\t19900101\t19910101\tOther Club\tItaly\n"
       "Unresolved Actor\t1960\t0\tItaly\t19870101\t19900101\tUnavailable\tItaly\n",f);fclose(f);
 wr32(g_mem,0xae23c8,0x1820000);wr32(g_mem,0xae2370,3);
 historical_intake_date_shifts(shift,shift,shift);
 assert(historical_intake_prepare("/base",start_screen));historical_intake_before_id_pass();
 assert(rd32(g_mem,STAFF_BASE+57)==1&&rd32(g_mem,STAFF_BASE+110+57)==0);
 assert(rd32(g_mem,STAFF_BASE+220+57)==1);
 assert(rd16(g_mem,STAFF_BASE+62)==181+(shift!=0)&&rd16(g_mem,STAFF_BASE+64)==1989-shift);
 assert(rd16(g_mem,STAFF_BASE+110+62)==0&&rd16(g_mem,STAFF_BASE+110+64)==1987-shift);
 assert(rd32(g_mem,CLUB+215)==1&&rd32(g_mem,CLUB+581+215)==0);
 assert(rd32(g_mem,STAFF_BASE+3*110+57)==UINT32_MAX);
 assert(rd32(g_mem,STAFF_BASE+4*110+57)==UINT32_MAX);
 assert(rd32(g_mem,STAFF_BASE+3*110+0x61)==UINT32_MAX);
 assert(rd32(g_mem,STAFF_BASE+4*110+0x61)==4);
 assert(rd32(g_mem,STAFF_BASE+5*110+57)==0);
 assert(rd32(g_mem,STAFF_BASE+6*110+57)==0);
 assert(rd32(g_mem,STAFF_BASE+7*110+57)==UINT32_MAX);
 assert(rd32(g_mem,STAFF_BASE+7*110+0x61)==UINT32_MAX);
 for(unsigned o=215;o<415;o+=4){
  uint32_t id=rd32(g_mem,CLUB+o);
  assert(id!=3&&id!=4&&id!=7);
 }
 historical_intake_after_load();historical_intake_reset();
 unlink(packpath);unlink(path);snprintf(path,sizeof path,"%s/HistoricalCareers",root);rmdir(path);rmdir(root);free(g_mem);
}
int main(void)
{
 check_raw_placements(0,0);
 check_raw_placements(1,21);
 puts("PASS historical full-club swaps, start-date boundaries and earliest joined date");return 0;
}
