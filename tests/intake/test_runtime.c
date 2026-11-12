#define _POSIX_C_SOURCE 200809L
#include "win.h"
#include "historical_intake.h"
#include "historical_names.h"
#include "historical_capacity.h"
#include "intake_ledger.h"
#include "club_teams.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

/* Isolated intake test: model a playable club with all four categories. */
unsigned youth_team_for_club(unsigned club,int age){(void)club;return age<14?CLUB_U14:age<16?CLUB_U16:age<18?CLUB_U18:age<20?CLUB_U20:CLUB_RESERVES;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;uint32_t rt_historical_spare=1325,rt_historical_kept;
void rt_attribute_audit(const char *stage){(void)stage;}
char win_game_dir[1024];
#define STAFF_BASE 0x1100000u
#define PLAYER_BASE 0x1200000u
#define STATE_BASE 0x1300000u
#define CLUB 0x1400000u
#define NATION 0x1500000u
#define REGEN 0x1600000u
#define STATS 0x1610000u
#define REFS 0x1620000u
static unsigned stats_created;
static uint32_t training_bytes;
uint32_t rt_block_size(uint32_t p){assert(p==rd32(g_mem,0x1680000+0x651d));return training_bytes;}
static int mutate_existing;
static uint32_t allocation=0x1900000u;static int regen_calls,placed,fail_placement,unwind_regen,fallbacks;
static int game_on=1;
static int free_agents;
static int daily_windows;static unsigned fixed_contracts;
static const char *import_path;
const char *player_import_pack_path(void){return import_path;}
static const char *history_path,*english_path;
int win_existing_file(const char *p,char *out,size_t n){const char *path=!strcmp(p,"eng.lng")?english_path:history_path;if(!path)return 0;snprintf(out,n,"%s",path);return 1;}
FILE *host_fopen(const char *path,const char *mode){return fopen(path,mode);}
uint32_t rt_alloc(uint32_t n){uint32_t p=allocation;allocation+=(n+15)&~15u;return p;}
void rt_free(uint32_t p){(void)p;}
uint32_t rt_realloc(uint32_t p,uint32_t n,int inplace){(void)inplace;uint32_t out=rt_alloc(n);uint32_t size=p==rd32(g_mem,STATS+0x30)?rd32(g_mem,STATS+0x34)*39u:p==rd32(g_mem,0x1680000+0x651d)?training_bytes:3*52;memcpy(g_mem+out,g_mem+p,size);if(p==rd32(g_mem,0x1680000+0x651d))training_bytes=n;return out;}
void rt_fatal(const char *f,...){(void)f;abort();}
int season_game_on(void){return game_on;}
int season_change_is_creating(void){return 0;}
int historical_names_prepare(const char *p,const HistoricalNameRequest *r,size_t n,char *e,size_t z){(void)p;(void)r;(void)n;(void)e;(void)z;return 0;}
void historical_names_after_load(void){}
int historical_names_prebuild(const char *p,const HistoricalNameRequest *r,size_t n,char *e,size_t z){(void)p;(void)r;(void)n;(void)e;(void)z;return 0;}
int historical_names_cache_hit(void){return 0;}
void historical_names_release(void){}
void f_007a6f10(void);
void o_007a6f10(void){fallbacks++;rt_ret_stdcall(0xabc,2);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *args)
{
 (void)n;
 if(fn==0x7c5d80){
  if(daily_windows){
   uint32_t c=0x1800000;int year=rd16(g_mem,0xae2c92),day=rd16(g_mem,0xae2c90);
   int endday=day-((year%4==0&&day>=60)?1:0);
   assert(rd16(g_mem,c+0x27)==year&&rd16(g_mem,c+0x25)==day);
   assert(rd16(g_mem,c+0x2f)==year+2&&rd16(g_mem,c+0x2d)==endday);
   assert((g_mem[c+0x35]&63)==2);fixed_contracts++;
  }
  assert(cpu.ecx==STATS&&n==2&&args[1]==6);uint32_t id=rd32(g_mem,args[0]);
  assert(id<rd32(g_mem,STATS+0x34));uint32_t row=rd32(g_mem,STATS+0x30)+39*id;
  assert(rd32(g_mem,row+20)==UINT32_MAX);wr32(g_mem,row+20,100+stats_created++);return 0x1830000;
 }
 if(fn==0x7abac0){
  if(mutate_existing){wr16(g_mem,PLAYER_BASE+5,1);g_mem[PLAYER_BASE+0x23]=99;g_mem[STAFF_BASE+0x56]=1;}
  assert(rd32(g_mem,args[0]+0x1a)==NATION);
  assert(historical_intake_regenerating());assert(cpu.ecx==REGEN);regen_calls++;
  cpu.esp=0x1b00000;f_007a6f10();assert(cpu.esp==0x1b0000c&&cpu.eax==0&&!fallbacks);
  uint32_t s=args[0],pool=rd32(g_mem,REGEN+0x3c),id=rd32(g_mem,pool);
  assert(id<rd32(g_mem,STATS+0x34)); /* before native regeneration can touch statistics */
  uint32_t sr=rd32(g_mem,STATS+0x30)+id*39;wr32(g_mem,sr+20,UINT32_MAX);
  uint32_t state=STATE_BASE+rd32(g_mem,s)*79;
  assert(rd32(g_mem,state)==UINT32_MAX&&rd32(g_mem,state+4)==UINT32_MAX);
  assert(rd32(g_mem,REGEN+0x40)==1);assert(rd32(g_mem,pool+4)==0);
  if(unwind_regen){rt_unwinding=1;return 0;}
  wr32(g_mem,s+0x61,PLAYER_BASE+id*70);g_mem[s+0x5f]=2;wr32(g_mem,s+0x69,0);return 0;
 }
 if(fn==0x538ec0||fn==0x538bc0)return 0;
 if(fn==0x542740)return 1;
 if(fn==0x544380)return 10;
 if(fn==0x7a6f10){
  assert(!historical_intake_regenerating());assert(args[1]==CLUB);
  if(fail_placement)return 0;
  placed++;wr32(g_mem,args[0]+0x39,CLUB);wr32(g_mem,0x1800000,rd32(g_mem,args[0]));wr32(g_mem,0x1800004,rd32(g_mem,CLUB));return 1;
 }
 if(fn==0x4cf5a0)return (fail_placement||free_agents)?0:0x1800000;
 assert(0);return 0;
}
static uint32_t crc(const uint8_t *p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u&-(c&1));}return ~c;}
static void record(uint8_t *r,unsigned id,const char *first,const char *last,int year,int day,const char *club)
{
 memset(r,0,432);r[0]=id;strcpy((char *)r+32,first);strcpy((char *)r+84,last);
 wr16(r,188,year);wr16(r,190,day);strcpy((char *)r+196,club);strcpy((char *)r+248,"Italy");strcpy((char *)r+300,"Italy");
 wr16(r,352+5,120);wr16(r,352+7,180);wr16(r,352+9,5000);wr16(r,352+11,5000);wr16(r,352+13,5000);
}
static void names(unsigned table,const char **strings,unsigned n)
{
 uint32_t at=0x1700000+table*0x1000;wr32(g_mem,0xae23f0+table*4,at);wr32(g_mem,0xae2398+table*4,n);
 for(unsigned i=0;i<n;i++){strcpy((char *)g_mem+at+i*60,strings[i]);wr32(g_mem,at+i*60+51,i);}
}
static void date(int year,int day){wr16(g_mem,0xae2c90,day);wr16(g_mem,0xae2c92,year);}
static void setup(void)
{
 memset(g_mem,0,0x2000000);wr32(g_mem,0xb74350,STATS);wr32(g_mem,STATS+0x30,REFS);wr32(g_mem,STATS+0x34,1);memset(g_mem+REFS,0xff,32);wr32(g_mem,0xae23bc,STAFF_BASE);wr32(g_mem,0xae2364,40);wr32(g_mem,0xae23c4,PLAYER_BASE);wr32(g_mem,0xae236c,1);wr32(g_mem,0xae2d0c,STATE_BASE);wr32(g_mem,0xb7434c,REGEN);
 wr32(g_mem,0xae23b4,CLUB);wr32(g_mem,0xae235c,1);wr32(g_mem,0xae2360,0);wr32(g_mem,CLUB,0);strcpy((char *)g_mem+CLUB+4,"AC Milan");strcpy((char *)g_mem+CLUB+56,"Milan");wr32(g_mem,CLUB+83,NATION);
 wr32(g_mem,0xae23a8,NATION);wr32(g_mem,0xae2350,1);wr32(g_mem,NATION,0);strcpy((char *)g_mem+NATION+4,"Italy");wr32(g_mem,NATION+0x88,20);wr32(g_mem,0xae1050,0x1800000);
 const char *first[]={"Francesco","Late","EX\315STING","Missing","Failure"};const char *last[]={"Camarda","July","Player","Club","Retry"};const char *common[]={""};names(0,first,5);names(1,last,5);names(2,common,1);
 for(unsigned i=0;i<40;i++){wr32(g_mem,STAFF_BASE+i*110,i);g_mem[STAFF_BASE+i*110+0x5f]=6;}
 wr32(g_mem,STAFF_BASE+4,0x1700000+2*60);wr32(g_mem,STAFF_BASE+8,0x1701000+2*60);g_mem[STAFF_BASE+0x5f]=2;wr32(g_mem,STAFF_BASE+0x61,PLAYER_BASE);
 wr32(g_mem,STAFF_BASE+30*110+4,0x1700000+2*60);wr32(g_mem,STAFF_BASE+30*110+8,0x1701000+2*60);g_mem[STAFF_BASE+30*110+0x5f]=2;
 wr32(g_mem,STAFF_BASE+110+4,0xfffffffe);wr32(g_mem,STAFF_BASE+110+8,0xfffffffe); /* original unused synthetic-slot sentinel */
 wr32(g_mem,REGEN+0x3c,0x1810000);wr32(g_mem,REGEN+0x40,7);wr32(g_mem,REGEN+0x44,9);memset(g_mem+0x1810000,0x5a,128);
}
int main(int argc,char **argv)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);char path[]="/tmp/bosman-intake-XXXXXX";int fd=mkstemp(path);assert(fd>=0);
 free_agents=argc>1&&!strcmp(argv[1],"--free-agents");
 daily_windows=argc>1&&!strcmp(argv[1],"--daily-windows");
 int simulation_year=(argc>1&&!strcmp(argv[1],"--july-2001"))?2001:2020;
 uint8_t rows[5*432],header[24]={0};record(rows,1,"Francesco","Camarda",simulation_year-12,69,"AC Milan");record(rows+432,2,"Late","July",simulation_year-12,183,"AC Milan");record(rows+864,3,"Existing","Player",simulation_year-12,69,"AC Milan");record(rows+1296,4,"Missing","Club",simulation_year-12,69,"Unmapped FC");record(rows+1728,5,"Failure","Retry",simulation_year-12,69,"AC Milan");
 if(argc>1&&!strcmp(argv[1],"--best-start")){
  uint8_t *r=rows+864; r[352+0x1b]=19;r[352+0x25]=4;r[352+0x2d]=3;r[422]=18;r[424]=2;
 }
 if(daily_windows){
  wr16(rows,188,2007);wr16(rows+1728,188,2008);wr16(rows+1728,190,30); /* 31 January birthday */wr16(rows+1296,188,2007);
  wr16(rows+432,190,181); /* 30 June 2008: becomes twelve on final June day */
 }
 if(free_agents){memset(rows+32,0,52);memset(rows+196,0,104);rows[430]='F';rows[431]='A';}
 if(argc>1&&!strncmp(argv[1],"--load-",7))wr16(rows,188,2007);
 if(argc>1&&!strcmp(argv[1],"--birth-cutoff")){wr16(rows,188,1979);wr16(rows,190,364);wr16(rows+432,188,1980);wr16(rows+432,190,0);}
 memcpy(header,"BOSINPK1",8);wr32(header,8,1);wr32(header,12,5);wr32(header,16,432);wr32(header,20,crc(rows,free_agents?432:sizeof rows));if(free_agents)wr32(header,12,1);
 if(argc>1&&!strcmp(argv[1],"--corrupt"))rows[0]^=1;
 FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(header,1,24,f)==24);assert(fwrite(rows,1,free_agents?432:sizeof rows,f)==(free_agents?432:sizeof rows));fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 setup();
 if(argc>1&&!strcmp(argv[1],"--canonical-blank-names")){
  /* The common-name table starts with an empty string. Native ID resolution
   * turns common-name ID 0 into a non-null pointer to this row. */
  for(unsigned i=1;i<24;i++)wr32(g_mem,STAFF_BASE+i*110+12,0x1702000);
  date(2020,182);historical_intake_new_game();
  assert(placed==2&&intake_ledger_count()==2);
  uint8_t key[32]={1};uint32_t sid;assert(intake_ledger_find(key,&sid)&&sid==1);
  /* Named inactive identities are protected even beside empty name rows. */
  assert(rd32(g_mem,STAFF_BASE+30*110+8)==0x1701000+2*60);
  unlink(path);free(g_mem);puts("PASS intake accepts canonical empty name rows after native ID resolution");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--occupied-staff")){
  uint8_t original[4][110];
  /* Named inactive people, surname-only and common-name-only identities,
   * plus an unnamed person who still has a club must all remain untouched. */
  for(unsigned i=0;i<4;i++){
   uint32_t at=STAFF_BASE+(i+2)*110;
   if(i<3)wr32(g_mem,at+4+i*4,0x1700000);
   else wr32(g_mem,at+0x39,CLUB);
   memcpy(original[i],g_mem+at,110);
  }
  date(2020,182);historical_intake_new_game();
  assert(placed==2&&intake_ledger_count()==2);
  for(unsigned i=0;i<4;i++)assert(!memcmp(original[i],g_mem+STAFF_BASE+(i+2)*110,110));
  uint8_t key[32]={1};uint32_t sid;assert(intake_ledger_find(key,&sid)&&sid==1);
  key[0]=5;assert(intake_ledger_find(key,&sid)&&sid==6);
  unlink(path);free(g_mem);puts("PASS intake skips occupied inactive people and accepts native unnamed slots");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--birth-cutoff")){assert(historical_intake_prepare(NULL));assert(historical_intake_reserve_count()==4);assert(historical_capacity_prepare(400001));game_on=0;assert(historical_intake_reload());assert(historical_intake_prepare(NULL));assert(historical_intake_reserve_count()==4);unlink(path);puts("PASS: legacy pack cutoff keeps 01-01-1980 and excludes 31-12-1979 after reload");return 0;}
 if(free_agents){
  assert(historical_intake_prepare(NULL));date(2020,181);historical_intake_loaded();assert(!regen_calls);historical_intake_day();assert(!regen_calls);date(2020,182);historical_intake_day();
  uint8_t id[32]={1};uint32_t sid;assert(intake_ledger_find(id,&sid));uint32_t person=STAFF_BASE+sid*110,state=STATE_BASE+sid*79;
  assert(regen_calls==1&&!placed&&!stats_created&&!rd32(g_mem,person+0x39));
  assert(!rd32(g_mem,person+4)&&rd32(g_mem,person+8)==0x1701000); /* surname only, NULL first name */
  assert(rd32(g_mem,state)==UINT32_MAX&&rd32(g_mem,state+4)==UINT32_MAX);
  unsigned team;assert(!club_team_assigned(0,sid,&team));historical_intake_day();assert(regen_calls==1);
  historical_intake_reset();historical_intake_loaded();assert(regen_calls==1);unlink(path);free(g_mem);
  puts("PASS surname-only free agent has no club, contract or squad; save reload does not duplicate");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--stats-repair")){
  char banpath[]="/tmp/bosman-ban-history-XXXXXX";int banfd=mkstemp(banpath);assert(banfd>=0);uint8_t content[48]={0};assert(write(banfd,content,48)==48);close(banfd);history_path=banpath;
  uint32_t disc=0x1630000,dr=0x1640000,dl=0x1650000;wr32(g_mem,0xae28f0,disc);wr32(g_mem,disc+0x14,dr);wr32(g_mem,disc+0x18,dl);wr32(g_mem,dl,0x1660000);strcpy((char*)g_mem+0x1660000,"ban_history.tmp");
  wr32(g_mem,disc+4,0x1670000);wr16(g_mem,disc+8,1);wr16(g_mem,disc+10,1);memset(g_mem+dr,0xff,40*29);
  wr32(g_mem,dr+29+20,0);wr32(g_mem,dr+29+24,24);g_mem[dr+29]=1;wr32(g_mem,dr+29+1,0);
  wr32(g_mem,dr+58+20,0xffff0000);wr32(g_mem,dr+58+24,0);g_mem[dr+58]=1;wr32(g_mem,dr+58+1,99);
  wr32(g_mem,dr+87+24,777);wr32(g_mem,dr+87+1,777); /* empty entries ignore stale fields */
  uint8_t valid[29],empty[29];memcpy(valid,g_mem+dr+29,29);memcpy(empty,g_mem+dr+87,29);
  uint8_t original[39];memcpy(original,g_mem+REFS,39);memset(g_mem+REFS+39,0x5b,64);
  wr32(g_mem,0xae236c,4);for(unsigned i=0;i<4;i++)wr32(g_mem,PLAYER_BASE+i*70,i);
  historical_intake_loaded();uint32_t table=rd32(g_mem,STATS+0x30);
  assert(table!=REFS&&rd32(g_mem,STATS+0x34)>=4&&stats_created==3);
  assert(!memcmp(valid,g_mem+dr+29,29)&&!memcmp(empty,g_mem+dr+87,29));
  assert(rd32(g_mem,dr+58+20)==UINT32_MAX&&rd32(g_mem,dr+58+24)==UINT32_MAX&&g_mem[dr+58]==255);
  unlink(banpath);history_path=NULL;
  assert(!memcmp(original,g_mem+table,39));for(unsigned i=0;i<64;i++)assert(g_mem[REFS+39+i]==0x5b);
  for(unsigned i=1;i<4;i++){uint32_t row=table+i*39;for(unsigned j=0;j<8;j++)if(j!=5)assert(rd32(g_mem,row+j*4)==UINT32_MAX);for(unsigned j=32;j<39;j++)assert(!g_mem[row+j]);}
  historical_intake_loaded();assert(stats_created==3&&rd32(g_mem,STATS+0x30)==table);
  unlink(path);free(g_mem);puts("PASS short saved statistics table migrated, original rows/canary preserved, native category creation and idempotence");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--best-start")){
  assert(historical_intake_prepare("/test-data"));
  wr32(g_mem,0xae23c8,0x1820000);wr32(g_mem,0xae2370,3);
  for(unsigned i=0;i<40;i++){uint32_t at=STAFF_BASE+i*110;wr32(g_mem,at+4,UINT32_MAX);wr32(g_mem,at+8,UINT32_MAX);wr32(g_mem,at+0x61,UINT32_MAX);wr32(g_mem,at+0x39,UINT32_MAX);}
  wr32(g_mem,STAFF_BASE+4,2);wr32(g_mem,STAFF_BASE+8,2);wr32(g_mem,STAFF_BASE+0x61,0);wr32(g_mem,PLAYER_BASE,0);
  wr16(g_mem,PLAYER_BASE+5,90);wr16(g_mem,PLAYER_BASE+7,190);g_mem[PLAYER_BASE+0x1b]=10;g_mem[PLAYER_BASE+0x25]=12;g_mem[PLAYER_BASE+0x2d]=1;g_mem[STAFF_BASE+0x56]=12;g_mem[STAFF_BASE+0x58]=10;
  historical_intake_before_id_pass();
  assert(rd32(g_mem,PLAYER_BASE)==0&&rd16(g_mem,PLAYER_BASE+5)==120&&rd16(g_mem,PLAYER_BASE+7)==190);
  assert(g_mem[PLAYER_BASE+0x1b]==19&&g_mem[PLAYER_BASE+0x25]==4&&g_mem[PLAYER_BASE+0x2d]==1&&g_mem[STAFF_BASE+0x56]==18&&g_mem[STAFF_BASE+0x58]==2);
  uint8_t original[70];memcpy(original,g_mem+PLAYER_BASE,70);historical_intake_before_id_pass();assert(!memcmp(original,g_mem+PLAYER_BASE,70));
  unlink(path);free(g_mem);puts("PASS best starting attributes merge in raw database scale before native conversion, IDs and known stronger values retained");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--localized")){
  char english[]="/tmp/gold-english-lng-XXXXXX";int efd=mkstemp(english);assert(efd>=0);uint8_t lng[32+79+109]={0};wr32(lng,0,1);wr32(lng,12,1);strcpy((char*)lng+32,"AC Milan");strcpy((char*)lng+32+79,"Italy");assert(write(efd,lng,sizeof lng)==sizeof lng);close(efd);english_path=english;
  strcpy((char*)g_mem+CLUB+4,"Nome Milan tradotto");strcpy((char*)g_mem+CLUB+56,"Milan locale");strcpy((char*)g_mem+NATION+4,"Italia");
  assert(historical_intake_prepare(NULL));date(2020,182);historical_intake_new_game();assert(placed==2);
  unlink(english);unlink(path);free(g_mem);puts("PASS English import club/nation aliases resolve in a localized live game");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--manual-cache")){
  char folder[]="/tmp/bosman-manual-import-XXXXXX",seasons[256],legacy[320];assert(mkdtemp(folder));
  snprintf(win_game_dir,sizeof win_game_dir,"%s",folder);snprintf(seasons,sizeof seasons,"%s/Seasons",folder);assert(!mkdir(seasons,0700));
  snprintf(legacy,sizeof legacy,"%s/historical-intake.bin",seasons);f=fopen(legacy,"wb");assert(f);assert(fwrite(header,1,24,f)==24&&fwrite(rows,1,sizeof rows,f)==sizeof rows);fclose(f);
  unsetenv("RECOMP_INTAKE_PACK");assert(!historical_intake_prepare(NULL));assert(rt_historical_spare==1325); /* no implicit legacy import */
  import_path=path;assert(!historical_intake_prepare(NULL)); /* absence is cached until explicit import */
  assert(!historical_intake_generation());assert(!historical_intake_reload());assert(!historical_intake_generation());game_on=0;assert(historical_intake_reload());assert(historical_intake_generation()==1);
  assert(historical_intake_prepare(NULL));assert(rt_historical_spare==1330);
  game_on=1;assert(!historical_intake_reload());assert(rt_historical_spare==1330&&historical_intake_generation()==1);
  game_on=0;import_path=NULL;assert(historical_intake_reload());assert(historical_intake_generation()==2);assert(!historical_intake_prepare(NULL));assert(rt_historical_spare==1325);
  unlink(legacy);rmdir(seasons);rmdir(folder);unlink(path);free(g_mem);puts("PASS explicit manual cache, no legacy auto-import, reload and live-world protection");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--corrupt")){assert(!historical_intake_prepare(NULL));assert(rt_historical_spare==1325);unlink(path);free(g_mem);puts("PASS damaged runtime pack rejected");return 0;}
 assert(historical_intake_prepare("/test-data"));assert(rt_historical_spare==1330);
 game_on=0;assert(!historical_intake_reload());game_on=1; /* names/pointers are still being loaded */
 wr32(g_mem,0xae23c8,0x1820000);wr32(g_mem,0xae2370,3);memset(g_mem+0x1820000,0x5b,3*52);
 for(unsigned i=1;i<=5;i++){wr32(g_mem,STAFF_BASE+i*110+0x61,UINT32_MAX);wr32(g_mem,STAFF_BASE+i*110+0x39,UINT32_MAX);}
 historical_intake_before_id_pass();assert(rd32(g_mem,0xae2370)==8);uint32_t prefs=rd32(g_mem,0xae23c8);assert(prefs!=0x1820000);
 for(unsigned i=0;i<3*52;i++)assert(g_mem[prefs+i]==0x5b);
 for(unsigned i=1;i<=5;i++){assert(rd32(g_mem,STAFF_BASE+i*110+0x65)==2+i);wr32(g_mem,STAFF_BASE+i*110+0x61,0);wr32(g_mem,STAFF_BASE+i*110+0x39,0);}
 assert(rd32(g_mem,prefs+3*52)==3&&rd32(g_mem,prefs+3*52+4)==UINT32_MAX);
 for(unsigned i=1;i<=5;i++)wr32(g_mem,STAFF_BASE+i*110+0x69,0xdeadbeef);
 historical_capacity_tag();assert(rt_historical_kept==0);for(unsigned i=1;i<=5;i++){assert(g_mem[STAFF_BASE+i*110+0x6d]==0xbd);assert(rd32(g_mem,STAFF_BASE+i*110+0x69)==0xdeadbeef);}
 /* Tagging precedes the original extra-NPC generator: keep its backing rows
  * until generation is finished. Detachment happens in the trim's keep path. */
 assert(historical_capacity_detach_unused()==5);
 /* Old saved dormant slots may retain obsolete NPC links. Real players and
  * employed staff must retain their non-player records. */
 wr32(g_mem,STAFF_BASE+110+0x69,0xdeadbeef);assert(historical_capacity_detach_unused()==1);
 assert(!rd32(g_mem,STAFF_BASE+110+0x69));
 historical_intake_after_load();
 if(argc>1&&!strncmp(argv[1],"--load-",7)){
  int saved=!strcmp(argv[1],"--load-jan-start")?0:!strcmp(argv[1],"--load-jan-end")?30:!strcmp(argv[1],"--load-jun-start")?152:181;
  date(2020,saved);historical_intake_loading(1);historical_intake_day();assert(!regen_calls);
  historical_intake_loaded();assert(!regen_calls);historical_intake_loading(0);
  historical_intake_day();historical_intake_day();assert(!regen_calls&&!intake_ledger_count());
  date(2020,saved+1);historical_intake_day();assert(regen_calls>0&&intake_ledger_count()>0);
  int before=regen_calls;historical_intake_day();assert(regen_calls==before);
  unlink(path);free(g_mem);puts("PASS: no intake during/after load or same-day ticks; next-day cumulative catch-up, including window end");return 0;
 }
 if(daily_windows){
  uint8_t id[32]={1};
  for(int d=0;d<31;d++){
   date(2020,d);fail_placement=d<6;historical_intake_day();
   int before=regen_calls;historical_intake_day();assert(regen_calls==before);
   if(d==0)assert(!placed);
   if(d==12){
    uint32_t bytes=intake_ledger_tail_size();uint8_t *saved=malloc(bytes);intake_ledger_tail_write(saved);
    before=placed;historical_intake_reset();intake_ledger_reset();assert(intake_ledger_tail_read(saved,bytes,0));free(saved);
    historical_intake_loaded();assert(placed==before);
   }
  }
  assert(placed==2&&fixed_contracts==2&&intake_ledger_count()==2);
  id[0]=1;assert(intake_ledger_find(id,NULL));id[0]=5;assert(intake_ledger_find(id,NULL));
  id[0]=2;assert(!intake_ledger_find(id,NULL));id[0]=4;assert(!intake_ledger_find(id,NULL));
  /* A formerly ambiguous identity and unmapped club become resolvable in June.
   * Both must be reconsidered from the beginning of the same full catalogue. */
  wr32(g_mem,STAFF_BASE+30*110+4,0);wr32(g_mem,STAFF_BASE+30*110+8,0);
  for(int d=0;d<30;d++){
   if(d==20){strcpy(win_str(CLUB+4),"Unmapped FC");strcpy(win_str(CLUB+56),"AC Milan");}
   date(2020,152+d);historical_intake_day();
   id[0]=2;if(d<29)assert(!intake_ledger_find(id,NULL));
  }
  assert(placed==4&&fixed_contracts==4&&intake_ledger_count()==5);
  for(unsigned i=1;i<=5;i++){id[0]=(uint8_t)i;assert(intake_ledger_find(id,NULL));}
  int before=placed;date(2020,182);historical_intake_day();assert(placed==before);
  for(int d=0;d<31;d++){date(2021,d);historical_intake_day();}assert(placed==before);
  historical_intake_reset();intake_ledger_reset();club_teams_reset();unlink(path);free(g_mem);
  puts("PASS full January/June sweeps, daily parts, retry, save/load, last-day birthday, no omissions/duplicates and exact two-year contracts");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--unwind")){
  date(2020,182);unwind_regen=1;historical_intake_new_game();assert(rt_unwinding&&!historical_intake_regenerating());assert(rd32(g_mem,REGEN+0x3c)==0x1810000&&rd32(g_mem,REGEN+0x40)==7&&rd32(g_mem,REGEN+0x44)==9);assert(!intake_ledger_count());unlink(path);free(g_mem);puts("PASS unwind preserves original regen pool and does not acknowledge insertion");return 0;
 }
 if(argc>1&&!strcmp(argv[1],"--late-start")){
  date(2020,213);historical_intake_new_game();uint8_t id[32]={2};assert(placed==2&&!intake_ledger_find(id,NULL));unlink(path);free(g_mem);puts("PASS new-game catch-up honours age on 1 July");return 0;
 }
 uint8_t live[70];
 if(argc>1&&(!strcmp(argv[1],"--preserve-live")||!strcmp(argv[1],"--july-2001"))){
  mutate_existing=1;wr16(g_mem,PLAYER_BASE+5,143);g_mem[PLAYER_BASE+0x23]=27;g_mem[STAFF_BASE+0x56]=17;
  wr32(g_mem,0xde1f44,0x1680000);wr32(g_mem,0x1680000+0x651d,0x1690000);training_bytes=6;
  memset(g_mem+0x1690000,0xa5,6);memset(g_mem+0x1690000+6,0x5b,32);
 }
 memcpy(live,g_mem+PLAYER_BASE,70);
 int july=simulation_year==2020?182:181;
 date(simulation_year,july-1);historical_intake_new_game();assert(!regen_calls); /* 30 June */
 date(simulation_year,july-1);fail_placement=1;historical_intake_day();assert(regen_calls==2&&!placed);assert(rd32(g_mem,0xae236c)==1);assert(intake_ledger_count()==0); /* ambiguous existing name is not acknowledged */
 assert(!memcmp(live,g_mem+PLAYER_BASE,70));
 assert(rd32(g_mem,REGEN+0x3c)==0x1810000&&rd32(g_mem,REGEN+0x40)==7&&rd32(g_mem,REGEN+0x44)==9);assert(rd32(g_mem,NATION+0x88)==20);
 for(unsigned i=0;i<128;i++)assert(g_mem[0x1810000+i]==0x5a);
 historical_intake_reset();fail_placement=0;historical_intake_loaded();assert(!placed);historical_intake_day();assert(!placed);date(simulation_year,july);historical_intake_day();assert(placed==2);assert(rd32(g_mem,0xae236c)==3);assert(intake_ledger_count()==2);
 assert(!memcmp(live,g_mem+PLAYER_BASE,70));
 if(mutate_existing)assert(g_mem[STAFF_BASE+0x56]==17);
 unsigned team;uint8_t id[32]={1};uint32_t sid;assert(intake_ledger_find(id,&sid));assert(club_team_assigned(0,sid,&team)&&team==CLUB_U14);
 uint32_t s=STAFF_BASE+sid*110;assert(rd16(g_mem,s+0x12)==simulation_year-12&&rd16(g_mem,s+0x18)==12);assert(!strcmp(win_str(rd32(g_mem,s+4)),"Francesco"));assert(rd16(g_mem,rd32(g_mem,s+0x61)+5)==30);assert(rd16(g_mem,rd32(g_mem,s+0x61)+7)==180);
 uint32_t n=intake_ledger_tail_size(),base;uint8_t *saved=malloc(n);intake_ledger_tail_write(saved);int before=placed;historical_intake_reset();intake_ledger_reset();assert(intake_ledger_tail_split(saved,n,&base)&&intake_ledger_tail_read(saved,n,base));historical_intake_loaded();assert(placed==before);
 /* Same identity stays consumed if its old staff slot later changes name. */
 wr16(g_mem,PLAYER_BASE+5,151);memcpy(live,g_mem+PLAYER_BASE,70); /* intervening development survives the next intake */
 wr32(g_mem,s+4,0);date(simulation_year+1,180+((simulation_year+1)%4==0));historical_intake_day();assert(placed==before+1);id[0]=2;assert(intake_ledger_find(id,&sid));assert(club_team_assigned(0,sid,&team)&&team==CLUB_U14);
 assert(!memcmp(live,g_mem+PLAYER_BASE,70));
 id[0]=1;assert(intake_ledger_find(id,&sid));assert(club_team_current(0,sid,0,14)==CLUB_U16);
 cpu.esp=0x1b00000;f_007a6f10();assert(fallbacks==1&&cpu.eax==0xabc&&cpu.esp==0x1b0000c);
 if(mutate_existing){uint32_t tr=rd32(g_mem,0x1680000+0x651d);assert(training_bytes>=rd32(g_mem,0xae236c)*6u);for(unsigned i=0;i<6;i++)assert(g_mem[tr+i]==0xa5);for(unsigned i=0;i<32;i++)assert(g_mem[0x1690000+6+i]==0x5b);}
 historical_intake_reset();intake_ledger_reset();club_teams_reset();free(saved);unlink(path);free(g_mem);puts("PASS real-player runtime intake, training growth, July/age rules, rollback, canonical names, assignments, save deduplication");return 0;
}
