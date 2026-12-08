#define _POSIX_C_SOURCE 200809L
#include "win.h"
#include "historical_intake.h"
#include "historical_names.h"
#include "historical_attributes.h"
#include "historical_capacity.h"
#include "intake_ledger.h"
#include "club_teams.h"
#include "start_date.h"
#include "options.h"
static int academy_regional;
int options_enum(OptionId id){return id==OPT_ACADEMY_JUNIORES?academy_regional:0;}
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

/* Isolated intake test: model playable and unavailable youth squads. */
static int youth_playable=1;
unsigned youth_team_for_club(unsigned club,int age){(void)club;if(!youth_playable)return CLUB_FIRST;return age<14?CLUB_U14:age<16?CLUB_U16:age<18?CLUB_U18:age<20?CLUB_U20:CLUB_RESERVES;}
const uint32_t rt_site_main_poll=0x123456u;
uint64_t host_unix_time_us(void){static uint64_t now;return now+=10;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;uint32_t rt_historical_spare=1325,rt_historical_kept;
int season_start_year(void){return g_mem&&rd16(g_mem,0xae2c92)?rd16(g_mem,0xae2c92):2001;}
int start_date_read(int season,StartDate *date){(void)season;(void)date;return 0;}
void rt_attribute_audit(const char *stage){(void)stage;}
static unsigned arrival_notices;
void intake_arrival_news(uint32_t staff,uint32_t club,unsigned team,int age,int birthday){(void)staff;(void)club;(void)team;assert(age>=12);assert(!birthday||age==12);arrival_notices++;}
char win_game_dir[1024];
#define STAFF_BASE 0x1100000u
#define PLAYER_BASE 0x1200000u
#define STATE_BASE 0x1300000u
#define CLUB 0x1400000u
#define NATION 0x1500000u
#define REGEN 0x1600000u
#define STATS 0x1610000u
#define REFS 0x1620000u
static unsigned stats_created,progress_calls,progress_complete;
static int b_team,complete_attributes,partial_mode;
static unsigned rating_calls,parent_calls;
uint32_t win_static_alloc(uint32_t bytes){assert(bytes==64||bytes==4);return bytes==64?0x1690000u:0x1690040u;}
static uint32_t training_bytes,player_bytes=64u*70u;
uint32_t rt_block_size(uint32_t p){if(p==PLAYER_BASE)return player_bytes;if(p==rd32(g_mem,0x1688000))return rd32(g_mem,0x1688004)*80u;assert(p==rd32(g_mem,0x1680000+0x651d));return training_bytes;}
static int mutate_existing;
static uint32_t allocation=0x1900000u;static int regen_calls,placed,fail_placement,unwind_regen,fallbacks;
static int game_on=1;
static int free_agents;
static int daily_windows;static unsigned fixed_contracts;
static const char *import_path;
const char *player_import_pack_path(void){return import_path;}
int player_import_historical_installed(void){return 0;}
const char *player_import_historical_pack_path(void){return NULL;}
static const char *history_path,*english_path;
int win_existing_file(const char *p,char *out,size_t n){const char *path=!strcmp(p,"eng.lng")?english_path:history_path;if(!path)return 0;snprintf(out,n,"%s",path);return 1;}
FILE *host_fopen(const char *path,const char *mode){return fopen(path,mode);}
uint32_t rt_alloc(uint32_t n){uint32_t p=allocation;allocation+=(n+15)&~15u;return p;}
void rt_free(uint32_t p){(void)p;}
uint32_t rt_realloc(uint32_t p,uint32_t n,int inplace){(void)inplace;uint32_t out=rt_alloc(n);uint32_t size=p==rd32(g_mem,0x1688000)?rd32(g_mem,0x1688004)*80u:p==rd32(g_mem,STATS+0x30)?rd32(g_mem,STATS+0x34)*39u:p==rd32(g_mem,0x1680000+0x651d)?training_bytes:3*52;memcpy(g_mem+out,g_mem+p,size);if(p==rd32(g_mem,0x1680000+0x651d))training_bytes=n;return out;}
void rt_fatal(const char *f,...){(void)f;abort();}
int season_game_on(void){return game_on;}
int season_change_is_creating(void){return 0;}
int historical_names_prepare_parallel(const char *p,const HistoricalNameRequest *r,size_t n,char *e,size_t z,unsigned workers){(void)p;(void)r;(void)n;(void)e;(void)z;(void)workers;return 0;}
void historical_names_after_load(void){}
int historical_names_prebuild(const char *p,const HistoricalNameRequest *r,size_t n,char *e,size_t z){(void)p;(void)r;(void)n;(void)e;(void)z;return 0;}
int historical_names_cache_hit(void){return 0;}
void historical_names_release(void){}
void f_007a6f10(void);
static unsigned preference_fallbacks;
void f_007c6bf0(void);
void o_007c6bf0(void){preference_fallbacks++;rt_ret_stdcall(7,2);}
void o_007a6f10(void){fallbacks++;rt_ret_stdcall(0xabc,2);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *args)
{
 (void)n;
 if(fn==0x5e76f0){assert(n==3&&!strcmp(win_str(args[0]),"Inserimento Giocatori")&&args[1]<=args[2]);progress_calls++;progress_complete=args[1]==args[2];return 1;}
 if(fn==0x540a50){parent_calls++;assert(n==3&&args[0]==CLUB);wr32(g_mem,args[1],0);return b_team?CLUB+581u:0;}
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
  {Cpu before=cpu;uint32_t stack=0x1b01000;cpu.esp=stack;wr32(g_mem,stack,0x7abde2);wr32(g_mem,stack+4,args[0]);wr32(g_mem,stack+8,(args[0]&0xffffff00u)|1u);f_007c6bf0();assert(cpu.esp==stack+12&&!cpu.eax&&!preference_fallbacks);cpu=before;}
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
 if(fn==0x544380){rating_calls++;return 10;}
 if(fn==0x7a6f10){
  assert(!historical_intake_regenerating());assert(args[1]==CLUB);
  if(fail_placement)return 0;
  placed++;wr32(g_mem,args[0]+0x39,CLUB);wr32(g_mem,0x1800000,rd32(g_mem,args[0]));wr32(g_mem,0x1800004,partial_mode?17u:rd32(g_mem,b_team?CLUB+581u:CLUB));return 1;
 }
 if(fn==0x4cf5a0)return rd32(g_mem,args[0]+0x39)?0x1800000:0;
 assert(0);return 0;
}
static uint32_t crc(const uint8_t *p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^(0xedb88320u&-(c&1));}return ~c;}
static void record(uint8_t *r,unsigned id,const char *first,const char *last,int year,int day,const char *club)
{
 memset(r,0,432);r[0]=id;strcpy((char *)r+32,first);strcpy((char *)r+84,last);
 wr16(r,188,year);wr16(r,190,day);strcpy((char *)r+196,club);strcpy((char *)r+248,"Italy");strcpy((char *)r+300,"Italy");
 if(complete_attributes)for(unsigned off=0x1e;off<=0x44;off++)if(historical_attribute_relative(off))r[352+off]=15;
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
 wr32(g_mem,0xae23a8,NATION);wr32(g_mem,0xae2350,1);wr32(g_mem,NATION,0);strcpy((char *)g_mem+NATION+4,"Italy");wr32(g_mem,NATION+0x88,20);wr32(g_mem,0xae1050,0x1688000);wr32(g_mem,0x1688000,0x16a0000);wr32(g_mem,0x1688004,4);wr32(g_mem,0x1688008,3);
 const char *first[]={"Francesco","Late","EX\315STING","Missing","Failure"};const char *last[]={"Camarda","July","Player","Club","Retry"};const char *common[]={""};names(0,first,5);names(1,last,5);names(2,common,1);
 for(unsigned i=0;i<40;i++){wr32(g_mem,STAFF_BASE+i*110,i);g_mem[STAFF_BASE+i*110+0x5f]=6;}
 wr32(g_mem,STAFF_BASE+4,0x1700000+2*60);wr32(g_mem,STAFF_BASE+8,0x1701000+2*60);g_mem[STAFF_BASE+0x5f]=2;wr32(g_mem,STAFF_BASE+0x61,PLAYER_BASE);
 wr32(g_mem,STAFF_BASE+30*110+4,0x1700000+2*60);wr32(g_mem,STAFF_BASE+30*110+8,0x1701000+2*60);g_mem[STAFF_BASE+30*110+0x5f]=2;
 wr32(g_mem,STAFF_BASE+110+4,0xfffffffe);wr32(g_mem,STAFF_BASE+110+8,0xfffffffe); /* original unused synthetic-slot sentinel */
 wr32(g_mem,REGEN+0x3c,0x1810000);wr32(g_mem,REGEN+0x40,7);wr32(g_mem,REGEN+0x44,9);memset(g_mem+0x1810000,0x5a,128);
}
int main(int argc,char **argv)
{
 int leap_case=argc>1&&!strcmp(argv[1],"--leap-birthday");
 b_team=argc>1&&!strcmp(argv[1],"--b-team");
 complete_attributes=argc>1&&!strcmp(argv[1],"--complete-attributes");
 partial_mode=argc>1&&!strcmp(argv[1],"--partial-placement");
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 if(b_team){wr32(g_mem,0xae235c,2);wr32(g_mem,CLUB+581,1);strcpy((char*)g_mem+CLUB+581+4,"Parent Club");wr32(g_mem,CLUB+581+83,NATION);}
 /* Occupied inactive identities remain protected, including a common name. */
 wr32(g_mem,STAFF_BASE+2*110+12,0x1700000);
 for(unsigned i=1;i<24;i++)if(i!=2)wr32(g_mem,STAFF_BASE+i*110+12,0x1702000);
 mutate_existing=1;wr16(g_mem,PLAYER_BASE+5,143);g_mem[PLAYER_BASE+0x23]=27;
 uint8_t original[70];memcpy(original,g_mem+PLAYER_BASE,70);
 uint8_t rows[5*432],header[24]={0};
 int year=leap_case?2100:2001;
 record(rows,1,"Francesco","Camarda",leap_case?2088:1989,leap_case?59:69,"AC Milan");
 record(rows+432,2,"Late","July",year-13,183,"AC Milan");
 record(rows+864,3,"Existing","Player",year-13,69,"AC Milan");
 record(rows+1296,4,"Missing","Club",year-13,69,"");memset(rows+1296+248,0,52);rows[1296+430]='F';rows[1296+431]='A';
 record(rows+1728,5,"Failure","Retry",year-12,8,"AC Milan");
 memcpy(header,"BOSINPK1",8);wr32(header,8,1);wr32(header,12,5);wr32(header,16,432);wr32(header,20,crc(rows,sizeof rows));
 char path[]="/tmp/new-game-players-XXXXXX";int fd=mkstemp(path);assert(fd>=0);FILE *f=fdopen(fd,"wb");assert(f);
 assert(fwrite(header,1,24,f)==24&&fwrite(rows,1,sizeof rows,f)==sizeof rows);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 memset(g_mem+0x16a0000,0xa5,3*80);
 const int full_table=argc>1&&!strcmp(argv[1],"--full-player-table");
 if(full_table){
  /* The advertised reserve is larger than the current allocation. */
  player_bytes=70;
  memset(g_mem+PLAYER_BASE+70,0xa5,70);
 }
 date(year,0);historical_intake_new_game();
 if(full_table){
  assert(rd32(g_mem,0xae236c)==1 && regen_calls==0);
  assert(!memcmp(original,g_mem+PLAYER_BASE,70));
  for(unsigned i=0;i<70;i++)assert(g_mem[PLAYER_BASE+70+i]==0xa5);
  unlink(path);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
  puts("Existing players and the adjacent memory survived a full player table");
  return 0;
 }
 assert(rd32(g_mem,0x1688004)>=8);
 for(unsigned i=0;i<3*80;i++)assert(g_mem[rd32(g_mem,0x1688000)+i]==0xa5);
 if(!partial_mode)assert(rd16(g_mem,0x1800000+0x27)==year&&rd16(g_mem,0x1800000+0x2f)==year+2);
 if(partial_mode){uint8_t key[32]={2};uint32_t id;assert(intake_ledger_find(key,&id));assert(rd32(g_mem,STAFF_BASE+id*110)==id&&rd32(g_mem,STAFF_BASE+id*110+0x61));partial_mode=0;}
 assert(progress_calls>=4&&progress_complete);
 assert(parent_calls==1);
 if(complete_attributes)assert(!rating_calls);
 assert(intake_ledger_sealed()&&regen_calls==4&&rd32(g_mem,0xae236c)==5&&intake_ledger_count()==4);
 assert(!memcmp(original,g_mem+PLAYER_BASE,70)&&rd32(g_mem,STAFF_BASE+2*110+12)==0x1700000);
 uint8_t key[32]={1};uint32_t child;assert(intake_ledger_find(key,&child));uint32_t child_at=STAFF_BASE+child*110,child_player=rd32(g_mem,child_at+0x61);
 int child_ca=rd16(g_mem,child_player+5);
 assert(g_mem[child_player+0x1b]==3); /* PA 180 at age 12 */
 if(complete_attributes)assert((int8_t)g_mem[child_player+0x1e]==(15*10-120)/2);
 else assert((child_ca+2*(int8_t)g_mem[child_player+0x1e])/10==3);
 assert(g_mem[child_at+0x5f]==6&&!rd32(g_mem,child_at+0x1a)&&!rd32(g_mem,child_at+0x39));
 assert(rd16(g_mem,child_at+0x12)==(unsigned)(leap_case?2088:1989)&&rd16(g_mem,child_at+0x10)==(unsigned)(leap_case?59:69));
 uint32_t bytes=intake_ledger_tail_size(),base;uint8_t *saved=malloc(bytes);assert(saved);intake_ledger_tail_write(saved);
 assert(intake_ledger_tail_split(saved,bytes,&base)&&base==0);intake_ledger_reset();assert(!intake_ledger_sealed());
 assert(intake_ledger_tail_read(saved,bytes,base)&&intake_ledger_sealed());
 /* Remove external files: loading/advancing the saved career must not need them. */
 unlink(path);historical_intake_reset();
 uint8_t late_key[32]={2};uint32_t late_id;assert(intake_ledger_find(late_key,&late_id));
 assert(club_team_move(0,late_id,CLUB_U14,13));youth_playable=0;historical_intake_loaded();
 unsigned repaired;assert(club_team_assigned(0,late_id,&repaired)&&repaired==CLUB_FIRST);
 date(year,7);historical_intake_day();assert(g_mem[child_at+0x5f]==6&&regen_calls==4);
 date(year,8);historical_intake_day();assert(regen_calls==4&&rd32(g_mem,0xae236c)==5);
 date(year,leap_case?57:68);historical_intake_day();assert(g_mem[child_at+0x5f]==6);
 date(year,leap_case?58:69);
 historical_intake_loading(1);historical_intake_loaded();historical_intake_reconcile_poll(rt_site_main_poll);assert(g_mem[child_at+0x5f]==6);
 historical_intake_loading(0);historical_intake_reconcile_poll(0);assert(g_mem[child_at+0x5f]==6);
 historical_intake_reconcile_poll(rt_site_main_poll);historical_intake_reconcile_poll(rt_site_main_poll);assert(g_mem[child_at+0x5f]==6);
 historical_intake_reconcile_poll(rt_site_main_poll);assert(g_mem[child_at+0x5f]==2&&rd32(g_mem,child_at+0x1a)==NATION);
 assert(club_team_assigned(0,child,&repaired)&&repaired==CLUB_FIRST);
 assert(rd32(g_mem,child_at+0x61)==child_player&&rd32(g_mem,child_at+0x39)==CLUB&&rd32(g_mem,0xae236c)==5&&regen_calls==4);
 unsigned before=placed;historical_intake_day();assert(placed==before);assert(!memcmp(original,g_mem+PLAYER_BASE,70));
 saved[bytes-12]^=1;assert(!intake_ledger_tail_read(saved,bytes,base));free(saved);
 intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("PASS new-game-only player snapshot, existing identities/attributes protected, exact twelfth birthday, saved pending IDs, no external catalogue on load and no appended rows during play");return 0;
}
