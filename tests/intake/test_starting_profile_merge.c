#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
int main(int argc,char **argv)
{
 int better=argc>1;g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 uint8_t r[432],h[24]={0};record(r,1,"Existing","Player",1988,120,"AC Milan");
 wr16(r,352+5,better?150:100);wr16(r,352+7,better?170:200);r[352+0x23]=7;
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 char path[]="/tmp/starting-profile-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,432,f)==432);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 for(unsigned i=0;i<40;i++){uint32_t at=STAFF_BASE+i*110;wr32(g_mem,at+4,UINT32_MAX);wr32(g_mem,at+8,UINT32_MAX);wr32(g_mem,at+0x61,UINT32_MAX);wr32(g_mem,at+0x39,UINT32_MAX);}
 wr32(g_mem,STAFF_BASE+4,2);wr32(g_mem,STAFF_BASE+8,2);wr32(g_mem,STAFF_BASE+0x61,0);
 wr16(g_mem,STAFF_BASE+0x12,1988);wr16(g_mem,STAFF_BASE+0x10,120);wr32(g_mem,STAFF_BASE+0x14,1);
 if(argc>2){
  const char *aliases[]={"","Existing Player"};names(2,aliases,2);
  strcpy((char*)g_mem+0x1701000+2*60,"Full Surname");wr32(g_mem,STAFF_BASE+12,1);
 }
 wr16(g_mem,PLAYER_BASE+5,120);wr16(g_mem,PLAYER_BASE+7,190);g_mem[PLAYER_BASE+0x23]=18;
 wr32(g_mem,0xae23c8,0x1820000);wr32(g_mem,0xae2370,3);
 assert(historical_intake_prepare("/base",0));historical_intake_before_id_pass();
 assert(rd16(g_mem,PLAYER_BASE+5)==(better?150:120));assert(rd16(g_mem,PLAYER_BASE+7)==(better?190:200));
 assert(g_mem[PLAYER_BASE+0x23]==(better?7:18));
 unlink(path);free(g_mem);puts("PASS new-career base: higher CA chooses full profile, independent highest PA, lower CA cannot replace skills");return 0;
}
