#include "../../src/recomp_rt/win/season_records.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/stat.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;char win_game_dir[1024];
static unsigned native_keys;
void rt_fatal(const char *fmt,...){va_list a;va_start(a,fmt);vfprintf(stderr,fmt,a);va_end(a);abort();}
void o_0060ba80(void){cpu.eax=rt_arg(0)==99;if(cpu.eax)native_keys++;cpu.esp+=4;}
static void table(Db *d,int t,int n)
{
 int f=d->nfiles++;d->e[t]=(DbEntry){.table=t,.file=f,.count=n,.format=1};
 d->files[f].size=(size_t)n*rsize(d,t);d->files[f].data=calloc(1,d->files[f].size);assert(d->files[f].data);
}
int main(void)
{
 char root[]="/tmp/gold-unaffiliated-XXXXXX";assert(mkdtemp(root));snprintf(win_game_dir,sizeof win_game_dir,"%s",root);
 char dir[1100],path[1200];snprintf(dir,sizeof dir,"%s/HistoricalClubs",root);assert(!mkdir(dir,0700));snprintf(path,sizeof path,"%s/clubs.tsv",dir);
 FILE *f=fopen(path,"wb");assert(f);fputs("GOLDEXTRACLUBS1\nKnown\tKnown\tEngland\t2000\nStub\tStub\tPoland\t2000\nNew Alpha\tNew Alpha\tEngland\t2000\nNew Beta\tNew Beta\tPoland\t2000\nNEW ALPHA\tNEW ALPHA\tEngland\t2000\nNew Beta\tNew Beta\tPoland\t2000\n",f);fclose(f);
 Db d={0};for(int t=0;t<T_IDS;t++)d.e[t].table=-1;d.staff_size=STAFF_FILE_SIZE;
 table(&d,T_CLUB,3);table(&d,T_NAT_CLUB,2);table(&d,T_NATION,2);table(&d,T_STAFF,1);table(&d,T_PREFS,1);table(&d,T_HISTORY,1);table(&d,T_COMP_HISTORY,1);table(&d,T_NATION_HISTORY,1);
 strcpy((char*)row(&d,T_NATION,0)+4,"England");strcpy((char*)row(&d,T_NATION,1)+4,"Poland");
 for(int i=0;i<3;i++){uint8_t *c=row(&d,T_CLUB,i);put32(c,i);put32(c+83,0);put32(c+87,5);}
 strcpy((char*)row(&d,T_CLUB,0)+4,"Known");strcpy((char*)row(&d,T_CLUB,1)+4,"Stub");put32(row(&d,T_CLUB,1)+83,UINT32_MAX);put32(row(&d,T_CLUB,1)+87,UINT32_MAX);
 put32(row(&d,T_CLUB,2)+179,3);
 for(int i=0;i<2;i++){put32(row(&d,T_NAT_CLUB,i),3+i);put32(row(&d,T_NAT_CLUB,i)+179,3+i);}
 put32(row(&d,T_STAFF,0)+36,3);put32(row(&d,T_STAFF,0)+57,4);put32(row(&d,T_STAFF,0)+97,3);
 uint8_t *staff=add_row(&d,T_STAFF);put32(staff+36,3);put32(staff+57,4);
 put32(row(&d,T_PREFS,0)+4,3);put32(row(&d,T_HISTORY,0)+10,4);put32(row(&d,T_COMP_HISTORY,0)+10,3);put32(row(&d,T_NATION_HISTORY,0)+14,4);
 assert(extra_clubs_add(&d)==2);assert(!season_records_unaffiliated(0)&&season_records_unaffiliated(1)&&season_records_unaffiliated(3)&&!season_records_unaffiliated(99999));assert(next_id(&d,T_CLUB)==5&&get32(row(&d,T_CLUB,0)+87)==5&&get32(row(&d,T_CLUB,1)+83)==1);
 for(int i=3;i<5;i++){
  uint8_t *c=extra_row(&d,T_CLUB,i);assert(get32(c)==(unsigned)i);
  for(int o=87;o<=96;o+=(o==87?4:5))assert(gets32(c+o)==-1);
  assert(gets32(c+475)==-1&&gets32(c+215)==-1&&gets32(c+179)==-1);
 }
 assert(get32(row(&d,T_CLUB,2)+179)==5&&get32(row(&d,T_NAT_CLUB,0))==5&&get32(row(&d,T_NAT_CLUB,1))==6);
 assert(get32(row(&d,T_STAFF,0)+36)==5&&get32(row(&d,T_STAFF,0)+57)==6&&get32(row(&d,T_STAFF,0)+97)==5);
 assert(get32(extra_row(&d,T_STAFF,1)+36)==5&&get32(extra_row(&d,T_STAFF,1)+57)==6);
 assert(get32(row(&d,T_PREFS,0)+4)==5&&get32(row(&d,T_HISTORY,0)+10)==6&&get32(row(&d,T_COMP_HISTORY,0)+10)==5&&get32(row(&d,T_NATION_HISTORY,0)+14)==6);
 assert(extra_clubs_add(&d)==0&&next_id(&d,T_CLUB)==5&&get32(row(&d,T_NAT_CLUB,0))==5);
 g_mem=calloc(1,65536);assert(g_mem);cpu.esp=0x100;wr32(g_mem,cpu.esp+4,3);f_0060ba80();assert(!cpu.eax);
 extra_club_trimming=1;cpu.esp=0x100;wr32(g_mem,cpu.esp+4,3);f_0060ba80();assert(cpu.eax==1);
 cpu.esp=0x100;wr32(g_mem,cpu.esp+4,2);f_0060ba80();assert(!cpu.eax);
 cpu.esp=0x100;wr32(g_mem,cpu.esp+4,99);f_0060ba80();assert(cpu.eax==1&&native_keys==1);
 free(g_mem);free(extra_club_keep);extra_club_keep=NULL;db_free(&d);unlink(path);rmdir(dir);rmdir(root);
 puts("PASS unlisted clubs, unchanged competitions, all national reference classes, idempotency and scoped native trim retention");return 0;
}
