/* Historical people enter through the original regen and contract lifecycle.
 * Evidence: docs/historical-player-intake.md; original 0x7abac0 / 0x7a6f10.
 * No live table is rebased. The loader reserves canonical names and blank rows. */
#include "historical_intake.h"
#include "historical_attributes.h"
#include "historical_capacity.h"
#include "historical_names.h"
#include "player_import.h"
#include "intake_ledger.h"
#include "club_teams.h"
#include "youth_leagues_runtime.h"
#include "roster_slots.h"
#include "season.h"
#include "season_change.h"
#include "win.h"
#include "../host.h"
#include "../rt_host.h"
#include <stdlib.h>

#define ROW 432u
#define LIMIT 400000u
#define STAFF 0xae23bcu
#define STAFF_N 0xae2364u
#define PLAYER 0xae23c4u
#define PLAYER_N 0xae236cu
#define STATES 0xae2d0cu
#define REGEN 0xb7434cu
#define CONTRACTS 0xae1050u
#define DATE 0xae2c90u
typedef struct {char *key;uint32_t value;} Key;
typedef struct {Key *rows;size_t mask;} Map;
static uint8_t *pack;
static uint32_t *birth_order;
static uint32_t count,player_end,staff_cursor,generation;
static int attempted,regenerating,last_year,last_day=-1,preparing_data;
static Map present,names[3],clubs,nations;

static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned get16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static uint32_t crc32(const uint8_t *p,size_t n)
{
 /* Reflected CRC-32 lookup table, processed four bits at a time. */
 static const uint32_t table[16]={
  0x00000000u,0x1db71064u,0x3b6e20c8u,0x26d930acu,
  0x76dc4190u,0x6b6b51f4u,0x4db26158u,0x5005713cu,
  0xedb88320u,0xf00f9344u,0xd6d6a3e8u,0xcb61b38cu,
  0x9b64c2b0u,0x86d3d2d4u,0xa00ae278u,0xbdbdf21cu
 };
 uint32_t c=~0u;while(n--){c^=*p++;c=(c>>4)^table[c&15u];c=(c>>4)^table[c&15u];}return ~c;
}
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int month_days(int y,int m){static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31};return d[m-1]+(m==2&&leap(y));}
static int doy(int y,int m,int d){for(int i=1;i<m;i++)d+=month_days(y,i);return d-1;}
static void month_day(int y,int day,int *m,int *d){*m=1;while(*m<12&&day>=month_days(y,*m)){day-=month_days(y,*m);++*m;}*d=day+1;}
static void date_set(uint32_t at,int y,int day){wr16(g_mem,at,day);wr16(g_mem,at+2,y);wr32(g_mem,at+4,leap(y));}
static uint32_t birth_key(const uint8_t *r)
{
 int m,d;unsigned year=get16(r+188);month_day((int)year,get16(r+190),&m,&d);
 return (unsigned)m*32u+(unsigned)d;
}
static const uint8_t *sort_pack;
static int birth_order_cmp(const void *a,const void *b)
{
 uint32_t x=*(const uint32_t *)a,y=*(const uint32_t *)b;
 uint32_t kx=birth_key(sort_pack+(size_t)x*ROW),ky=birth_key(sort_pack+(size_t)y*ROW);
 return kx<ky?-1:kx>ky?1:x<y?-1:x>y;
}
static void birthday_range(uint32_t key,uint32_t *lo,uint32_t *hi)
{
 uint32_t a=0,b=count;
 while(a<b){uint32_t m=a+(b-a)/2;if(birth_key(pack+(size_t)birth_order[m]*ROW)<key)a=m+1;else b=m;}
 *lo=a;b=count;
 while(a<b){uint32_t m=a+(b-a)/2;if(birth_key(pack+(size_t)birth_order[m]*ROW)<=key)a=m+1;else b=m;}
 *hi=a;
}
/* Same case/accent/punctuation treatment for catalogue text and live CP1252 names.
 * Stable catalogue identities themselves remain the exporter's SHA-256 values. */
static void normalize(char *out,const char *in)
{
 size_t n=0;for(const unsigned char *p=(const unsigned char *)in;*p&&n<204;p++){
  unsigned c=*p;if(c>='A'&&c<='Z')c+=32;
  if(c>=0xc0&&c<=0xc5)c='a';else if(c>=0xe0&&c<=0xe5)c='a';
  else if(c==0xc7||c==0xe7)c='c';else if((c>=0xc8&&c<=0xcb)||(c>=0xe8&&c<=0xeb))c='e';
  else if((c>=0xcc&&c<=0xcf)||(c>=0xec&&c<=0xef))c='i';else if(c==0xd1||c==0xf1)c='n';
  else if((c>=0xd2&&c<=0xd6)||(c>=0xf2&&c<=0xf6))c='o';
  else if((c>=0xd9&&c<=0xdc)||(c>=0xf9&&c<=0xfc))c='u';
  else if(c==0xdd||c==0xfd||c==0xff||c==0x9f)c='y';else if(c==0x8a||c==0x9a)c='s';
  else if(c==0x8e||c==0x9e)c='z';else if(c==0xdf){out[n++]='s';c='s';}
  else if(c==0xc6)c=0xe6;else if(c==0xd0)c=0xf0;else if(c==0xd8)c=0xf8;else if(c==0xde)c=0xfe;else if(c==0x8c)c=0x9c;
  else if(c==0xaa)c='a';else if(c==0xba)c='o';else if(c==0xb2)c='2';else if(c==0xb3)c='3';else if(c==0xb9)c='1';
  if((c>='a'&&c<='z')||(c>='0'&&c<='9')||c==0xe6||c==0xf0||c==0xf8||c==0xfe||c==0x9c||c==0x83||c==0xb5)out[n++]=(char)c;
 }out[n]=0;
}
static void pair_key(char out[416],const char *a,const char *b){char x[208],y[208];normalize(x,a);normalize(y,b);snprintf(out,416,"%s|%s",x,y);}
static uint32_t hash(const char *s){uint32_t h=2166136261u;while(*s)h=(h^(uint8_t)*s++)*16777619u;return h;}
static void map_free(Map *m){if(m->rows){for(size_t i=0;i<=m->mask;i++)free(m->rows[i].key);free(m->rows);}memset(m,0,sizeof *m);}
static int map_init(Map *m,size_t n){map_free(m);size_t cap=16;while(cap<n*2+1)cap*=2;m->rows=calloc(cap,sizeof *m->rows);m->mask=cap-1;return m->rows!=NULL;}
static int map_put(Map *m,const char *key,uint32_t value)
{
 if(!m->rows||!*key)return 0;
 size_t i=hash(key)&m->mask;
 while(m->rows[i].key){if(!strcmp(m->rows[i].key,key)){if(m->rows[i].value!=value)m->rows[i].value=UINT32_MAX;return 1;}i=(i+1)&m->mask;}
 size_t n=strlen(key)+1;m->rows[i].key=malloc(n);if(!m->rows[i].key)return 0;memcpy(m->rows[i].key,key,n);m->rows[i].value=value;return 1;
}
static uint32_t map_get(const Map *m,const char *key){if(!m->rows)return 0;size_t i=hash(key)&m->mask;while(m->rows[i].key){if(!strcmp(m->rows[i].key,key))return m->rows[i].value;i=(i+1)&m->mask;}return 0;}
static int string_at(uint32_t p){return p && p < 0xef000000u-51u && memchr(g_mem+p,0,51)!=NULL;}
static int load_pack(void)
{
 if(attempted)return pack!=NULL;
 attempted=1;
 const char *off=getenv("RECOMP_HISTORICAL_INTAKE");if(off&&!strcmp(off,"off"))return 0;
 char path[1600];const char *override=getenv("RECOMP_INTAKE_PACK");
 /* Import is an explicit start-screen operation. A distributed legacy pack
  * must not silently activate hundreds of thousands of reserved people. */
 const char *source=override&&*override?override:player_import_pack_path();
 if(!source||!*source)return 0;
 if(snprintf(path,sizeof path,"%s",source)>=(int)sizeof path)return 0;
 FILE *f=host_fopen(path,"rb");if(!f){fprintf(stderr,"recomp: historical intake: no player pack at %s\n",path);return 0;}
 uint8_t h[24];if(fread(h,1,24,f)!=24||memcmp(h,"BOSINPK1",8)||get32(h+8)!=1||get32(h+16)!=ROW||get32(h+12)>LIMIT)goto bad;
 uint32_t n=get32(h+12);size_t bytes=(size_t)n*ROW;uint8_t *p=malloc(bytes?bytes:1);if(!p)goto bad;
 if(fread(p,1,bytes,f)!=bytes||fgetc(f)!=EOF||crc32(p,bytes)!=get32(h+20)){free(p);goto bad;}
 for(uint32_t i=0;i<n;i++){
  uint8_t *r=p+i*ROW;unsigned year=get16(r+188),day=get16(r+190);uint8_t any=0;for(int k=0;k<32;k++)any|=r[k];
  if(!any||year<1901||year>9987||day>=(unsigned)(365+leap(year))||get32(r+192)>1||(i&&memcmp(r-ROW,r,32)>=0)){free(p);goto bad;}
  const unsigned offsets[]={32,84,136,196,248,300};for(int k=0;k<6;k++)if(!memchr(r+offsets[k],0,51)||(k!=2&&!r[offsets[k]])){free(p);goto bad;}
 }
 uint32_t *order=n?malloc((size_t)n*sizeof *order):NULL;
 if(n&&!order){free(p);goto bad;}
 for(uint32_t i=0;i<n;i++)order[i]=i;
 sort_pack=p;qsort(order,n,sizeof *order,birth_order_cmp);sort_pack=NULL;
 fclose(f);pack=p;birth_order=order;count=n;fprintf(stderr,"recomp: historical intake: %u real players loaded\n",count);return 1;
bad:fclose(f);fprintf(stderr,"recomp: historical intake: rejected damaged player pack %s\n",path);return 0;
}
int historical_intake_prepare(const char *dir)
{
 preparing_data=dir!=NULL;
 if(!load_pack()){historical_capacity_prepare(0);return 0;}
 if(!historical_capacity_prepare(count))return 0;
 if(!dir)return 1;
 char folder[1600];if(!*dir){snprintf(folder,sizeof folder,"%s/Data",win_game_dir);dir=folder;}
 HistoricalNameRequest *requests=calloc(count?count:1,sizeof *requests);if(!requests)return 0;
 for(uint32_t i=0;i<count;i++){uint8_t *r=pack+i*ROW;requests[i]=(HistoricalNameRequest){(char *)r+32,(char *)r+84,(char *)r+136};}
 char error[256];int n=historical_names_prepare(dir,requests,count,error,sizeof error);free(requests);
 if(n<0){fprintf(stderr,"recomp: historical intake names: %s\n",error);historical_capacity_prepare(0);return 0;}return 1;
}
uint32_t historical_intake_reserve_count(void){return historical_capacity_extra();}
/* Apply imported database-scale maxima BEFORE CM resolves unknown skills and
 * encodes CA-relative attributes. This also updates people already in Data. */
static void merge_starting_attributes(void)
{
 Map live={0};uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N);
 uint32_t first=rd32(g_mem,0xae23f0u),last=rd32(g_mem,0xae23f4u),nf=rd32(g_mem,0xae2398u),nl=rd32(g_mem,0xae239cu);
 if(!map_init(&live,sn))rt_fatal("starting attribute index: no memory");
 char key[416];
 for(uint32_t i=0;i<sn;i++){
  uint32_t at=staff+i*110,a=rd32(g_mem,at+4),b=rd32(g_mem,at+8),p=rd32(g_mem,at+0x61);
  if(a>=nf||b>=nl||p>=pn||!string_at(first+a*60)||!string_at(last+b*60))continue;
  pair_key(key,win_str(first+a*60),win_str(last+b*60));
  if(!map_put(&live,key,i+1))rt_fatal("starting attribute index: no memory");
 }
 unsigned merged=0;
 for(uint32_t i=0;i<count;i++){
  const uint8_t *r=pack+i*ROW;pair_key(key,(char*)r+32,(char*)r+84);uint32_t found=map_get(&live,key);
  if(!found||found==UINT32_MAX)continue;
  uint32_t at=staff+(found-1)*110,id=rd32(g_mem,at+0x61),p=players+id*70;
  if(rd32(g_mem,p)!=id)continue;
  historical_best_player(g_mem+p,r+352);historical_best_personality(g_mem+at+0x56,r+422);merged++;
 }
 map_free(&live);fprintf(stderr,"recomp: best imported attributes applied to %u starting players before native initialization\n",merged);
}
void historical_intake_before_id_pass(void)
{
 /* Preferences have their own allocation. At this boundary EVERY database
  * reference is still a row ID, so extending the table cannot dangle pointers.
  * Saved worlds already contain these records and do not take this path. */
 uint32_t extra=historical_capacity_extra();
 if(!preparing_data||!extra)return;
 uint32_t base=rd32(g_mem,0xae23c8u),n=rd32(g_mem,0xae2370u);
 if(!base||n>2000000u-extra)rt_fatal("historical intake: invalid preferences table");
 uint32_t next=rt_realloc(base,(n+extra)*52u,0);
 if(!next)rt_fatal("historical intake: no preference capacity");
 wr32(g_mem,0xae23c8u,next);wr32(g_mem,0xae2370u,n+extra);
 for(uint32_t i=0;i<extra;i++){
  uint32_t row=next+(n+i)*52;memset(g_mem+row,0xff,52);wr32(g_mem,row,n+i);
 }
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),used=0;
 for(uint32_t i=0;i+16<sn&&used<extra;i++){
  uint32_t s=staff+i*110;
  if(g_mem[s+0x5f]==6&&rd32(g_mem,s+0x61)==UINT32_MAX&&rd32(g_mem,s+0x39)==UINT32_MAX)
   wr32(g_mem,s+0x65,n+used++);
 }
 merge_starting_attributes();
 preparing_data=0;
}
void historical_intake_after_load(void)
{
 preparing_data=0;
 historical_names_after_load();player_end=rd32(g_mem,PLAYER_N)+rt_historical_spare;
 historical_names_release();
}
void historical_intake_reset(void)
{
 map_free(&present);map_free(&clubs);map_free(&nations);for(int i=0;i<3;i++)map_free(names+i);
 staff_cursor=0;last_year=0;last_day=-1;regenerating=0;
 /* The immutable pack and allocation proof survive create_game's reset. */
}
int historical_intake_reload(void)
{
 /* Import cannot change the allocation proof of a live or partly loaded
  * world. The caller reloads any retained start-screen database separately. */
 if(season_game_on()||season_change_is_creating()||preparing_data||regenerating)return 0;
 historical_intake_reset();historical_names_release();
 free(pack);pack=NULL;free(birth_order);birth_order=NULL;count=0;player_end=0;attempted=0;
 historical_capacity_prepare(0);
 ++generation;
 return 1;
}
uint32_t historical_intake_generation(void){return generation;}
/* The UI translates nation and club names. Import catalogues retain the
 * English database names; use eng.lng and the original club-row mapping to
 * add aliases without guessing or changing live names. */
static int english_aliases(uint32_t club,uint32_t nc,uint32_t natclubs,uint32_t nation,uint32_t nn)
{
 char path[1600];if(!win_existing_file("eng.lng",path,sizeof path))return 1;
 FILE *f=host_fopen(path,"rb");if(!f)return 1;uint8_t header[32];
 if(fread(header,1,32,f)!=32){fclose(f);return 1;}
 uint32_t c=get32(header),continents=get32(header+4),comps=get32(header+8),nations_count=get32(header+12);
 uint64_t na=32+(uint64_t)c*79+(uint64_t)continents*186+(uint64_t)comps*83,size=na+(uint64_t)nations_count*109;
 if(c>100000||continents>2048||comps>100000||nations_count>2048||size>64u*1024u*1024u){fclose(f);return 1;}
 uint8_t *data=malloc((size_t)size);if(!data){fclose(f);return 0;}memcpy(data,header,32);
 if(fread(data+32,1,(size_t)size-32,f)!=(size_t)size-32){free(data);fclose(f);return 1;}fclose(f);
 char key[416];int ok=1;uint32_t mapping=rd32(g_mem,0xae23fcu);
 for(uint32_t i=0;i<nn&&i<nations_count&&ok;i++){
  const char *name=(char*)data+na+i*109u;if(!memchr(name,0,51))continue;
  normalize(key,name);if(*key)ok=map_put(&nations,key,nation+i*290);
 }
 for(uint32_t i=0;i<nc-natclubs&&ok;i++){
  uint32_t at=club+i*581,old=mapping?rd32(g_mem,mapping+i*4):i,np=rd32(g_mem,at+83);
  if((!mapping&&c!=nc)||old>=c||np<nation||(np-nation)%290||(np-nation)/290>=nations_count)continue;
  const char *name=(char*)data+32+old*79u,*nation_name=(char*)data+na+(np-nation)/290*109u;
  if(!memchr(name,0,51)||!memchr(nation_name,0,51))continue;
  pair_key(key,name,nation_name);ok=map_put(&clubs,key,at);
  if(ok&&memchr(name+52,0,26)&&name[52]){pair_key(key,name+52,nation_name);ok=map_put(&clubs,key,at);}
 }
 free(data);return ok;
}
static int build_maps(void)
{
 uint32_t staff=rd32(g_mem,STAFF),ns=rd32(g_mem,STAFF_N),nc=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u);
 if(!staff||ns<16||ns>2000000u||nc>100000u||nn>2048u)return 0;
 if(!map_init(&present,(size_t)ns+count)||!map_init(&clubs,nc*2u)||!map_init(&nations,nn))return 0;
 static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u},counts[]={0xae2398u,0xae239cu,0xae23a0u};
 for(int k=0;k<3;k++){
  uint32_t n=rd32(g_mem,counts[k]),base=rd32(g_mem,bases[k]);if(n>1000000u||(!base&&n)||!map_init(names+k,n))return 0;
  for(uint32_t i=0;i<n;i++){uint32_t p=base+i*60;if(!string_at(p))return 0;if(*win_str(p)&&!map_get(names+k,win_str(p))&&!map_put(names+k,win_str(p),p))return 0;}
 }
 char key[416];for(uint32_t i=0;i<ns;i++){
  uint32_t s=staff+i*110,a=rd32(g_mem,s+4),b=rd32(g_mem,s+8);if(!string_at(a)||!string_at(b)||!*win_str(a)||!*win_str(b))continue;
  pair_key(key,win_str(a),win_str(b));if(!map_put(&present,key,i+1))return 0;
 }
 uint32_t nat=rd32(g_mem,0xae23a8u);if(!nat&&nn)return 0;
 for(uint32_t i=0;i<nn;i++){uint32_t p=nat+i*290;if(!string_at(p+4))return 0;normalize(key,win_str(p+4));if(*key&&!map_put(&nations,key,p))return 0;}
 uint32_t club=rd32(g_mem,0xae23b4u),natclubs=rd32(g_mem,0xae2360u);if(!club||natclubs>nc)return 0;
 for(uint32_t i=0;i<nc-natclubs;i++){
  uint32_t c=club+i*581,n=rd32(g_mem,c+83);if(n<nat||!nn||(n-nat)%290||(n-nat)/290>=nn||!string_at(n+4)||!string_at(c+4))continue;
  pair_key(key,win_str(c+4),win_str(n+4));if(!map_put(&clubs,key,c))return 0;
  if(string_at(c+56)&&*win_str(c+56)){pair_key(key,win_str(c+56),win_str(n+4));if(!map_put(&clubs,key,c))return 0;}
 }
 return english_aliases(club,nc,natclubs,nat,nn)&&intake_ledger_reserve(count)&&club_teams_reserve(count);
}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{Cpu saved=cpu;cpu.ecx=self;uint32_t result=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return result;}
/* Original 0x8b3c50 allocates six training bytes per PLAYER_N, without spare
 * rows. Native profile/training updates index this allocation by player ID. */
static int training_reserve(uint32_t needed)
{
 uint32_t manager=rd32(g_mem,0xde1f44u);
 if(!manager)return 1; /* new-game intake may precede training construction */
 uint32_t table=rd32(g_mem,manager+0x651d);
 if(!table)return 1;
 uint32_t bytes=rt_block_size(table);
 if(needed>1000000u || bytes%6u)return 0;
 if(bytes/6u>=needed)return 1;
 uint32_t total=(needed+1023u)&~1023u,grown=rt_realloc(table,total*6u,0);
 if(!grown)return 0;
 memset(g_mem+grown+bytes,0,total*6u-bytes);
 uint32_t players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N);
 for(uint32_t i=bytes/6u;i<needed;i++)g_mem[grown+i*6u]=(i<pn && g_mem[players+i*70u+0xf]>=15)?6:1;
 wr32(g_mem,manager+0x651d,grown);
 fprintf(stderr,"recomp: training references expanded: %u -> %u players\n",bytes/6u,total);
 return 1;
}
/* PlayerStats keeps one 39-byte reference row per player, separately from the
 * reserved 70-byte player table. Original allocation/initialization:
 * 0x7bffde..0x7c00d3. Regeneration 0x7abbf9 already accesses this table.
 * Grow BEFORE exposing an appended player to the original lifecycle. */
static int stats_reserve(uint32_t needed)
{
 uint32_t manager=rd32(g_mem,0xb74350u);
 if(!manager)return 0;
 uint32_t old=rd32(g_mem,manager+0x34),table=rd32(g_mem,manager+0x30);
 if(needed<=old)return 1;
 if(needed>1000000u||old>1000000u||(!table&&old))return 0;
 uint32_t total=(needed+1023u)&~1023u;
 uint32_t grown=rt_realloc(table,total*39u,0);if(!grown)return 0;
 for(uint32_t i=old;i<total;i++){
  uint32_t row=grown+i*39u;
  memset(g_mem+row,0xff,32);memset(g_mem+row+32,0,7);
 }
 wr32(g_mem,manager+0x30,grown);wr32(g_mem,manager+0x34,total);
 fprintf(stderr,"recomp: player stats references expanded: %u -> %u (%u players)\n",old,total,needed);
 return 1;
}
static void stats_club_record(uint32_t player)
{
 uint32_t manager=rd32(g_mem,0xb74350u),id=rd32(g_mem,player);
 uint32_t row=rd32(g_mem,manager+0x30)+id*39u;
 if(rd32(g_mem,row+20)==UINT32_MAX){uint32_t args[]={player,6};call(0x7c5d80u,manager,2,args);}
}
/* Old versions wrote appended players beyond PlayerStats' reference table.
 * Saved discipline references can already contain those unrelated bytes.
 * Only migrate a save with the proven short-table signature; never call the
 * native history remover on an invalid offset (it would follow corrupt data). */
static void repair_legacy_discipline(void)
{
 uint32_t manager=rd32(g_mem,0xae28f0u);if(!manager)return;
 uint32_t rows=rd32(g_mem,manager+0x14),list=rd32(g_mem,manager+0x18);
 uint32_t n=rd32(g_mem,STAFF_N);if(!rows||!list||n>1000000u)return;
 char path[1600];long length=-1;
 if(win_existing_file(win_str(rd32(g_mem,list)),path,sizeof path)){
  FILE *f=host_fopen(path,"rb");if(f){if(!fseek(f,0,SEEK_END))length=ftell(f);fclose(f);}
 }
 if(length<0||length%24)return;
 uint32_t bans=rd32(g_mem,manager+4);unsigned used=rd16(g_mem,manager+0xa),cap=rd16(g_mem,manager+8);
 if(used>cap||used>32000u)return;
 unsigned histories=0,slots=0;
 for(uint32_t i=0;i<n;i++){
  uint32_t row=rows+i*29u;int32_t head=(int32_t)rd32(g_mem,row+20),tail=(int32_t)rd32(g_mem,row+24);
  if(!(head==-1||(head>=0&&tail>=0&&head%24==0&&tail%24==0&&(int64_t)head+24<=length&&(int64_t)tail+24<=length))){
   wr32(g_mem,row+20,UINT32_MAX);wr32(g_mem,row+24,UINT32_MAX);histories++;
  }
  for(unsigned j=0;j<4;j++){
   uint32_t at=row+j*5;unsigned rule=g_mem[at];int32_t id=(int32_t)rd32(g_mem,at+1);
   if(rule==255)continue;
   if(rule>=43||id<0||(unsigned)id>=used||!bans){memset(g_mem+at,0xff,5);slots++;}
  }
 }
 if(histories||slots)fprintf(stderr,"recomp: legacy discipline recovery: %u invalid history references, %u invalid ban slots removed; valid references retained\n",histories,slots);
}
static void stats_repair_loaded(void)
{
 uint32_t manager=rd32(g_mem,0xb74350u),n=rd32(g_mem,PLAYER_N);
 if(!manager)return;
 uint32_t old=rd32(g_mem,manager+0x34);
 if(old<n)repair_legacy_discipline();
 if(!stats_reserve(n))rt_fatal("cannot extend player statistics to %u players",n);
 uint32_t players=rd32(g_mem,PLAYER);
 for(uint32_t i=old;i<n&&!rt_unwinding;i++){
  uint32_t player=players+i*70u;
  if(rd32(g_mem,player)!=i)rt_fatal("invalid appended player statistics identity %u",i);
  stats_club_record(player);
 }
}
int historical_intake_regenerating(void){return regenerating;}
void o_007a6f10(void);
RT_WRAP(007a6f10,historical_regen_placement)
{
 if(regenerating){rt_ret_stdcall(0,2);return;}o_007a6f10();
}
static int born_age(const uint8_t *r,int year,int today,int *birth_day)
{
 int by=get16(r+188),m,d;month_day(by,get16(r+190),&m,&d);*birth_day=doy(by,m,d);
 if(d>month_days(year,m))d=month_days(year,m);
 return year-by-(today<doy(year,m,d));
}
static int calendar_batch(int year,int day)
{
 int month,dom;month_day(year,day,&month,&dom);
 if(month==6)return dom-1;
 if(month==12&&dom>=15)return ((dom-15)*30)/32;
 if(month==1&&dom<=15)return ((17+dom-1)*30)/32;
 return -1;
}

static int insert_player(const uint8_t *r,uint32_t club,uint32_t nation,int age,int birth_day,const char **failure)
{
 uint32_t first=map_get(names,(char *)r+32),last=map_get(names+1,(char *)r+84),common=r[136]?map_get(names+2,(char *)r+136):0;
 uint32_t self=rd32(g_mem,REGEN),states=rd32(g_mem,STATES),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N),staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N);
 *failure="invalid_runtime_state";
 if(!first||!last||(r[136]&&!common)){*failure="name_missing_from_loaded_database";return 0;}
 if(first==UINT32_MAX||last==UINT32_MAX||(r[136]&&common==UINT32_MAX)){*failure="ambiguous_name_in_loaded_database";return 0;}
 if(!self||!states||!players||pn>=player_end||sn<16){*failure="no_reserved_player_capacity";return 0;}
 uint32_t s=0,id=0;for(;staff_cursor<sn-16;staff_cursor++){
  uint32_t at=staff+staff_cursor*110;
  if(g_mem[at+0x5f]==6&&!rd32(g_mem,at+0x39)&&!rd32(g_mem,at+0x61)&&rd32(g_mem,at)==staff_cursor){s=at;id=staff_cursor++;break;}
 }
 if(!s){*failure="no_unused_staff_slot";return 0;}
 if(!stats_reserve(pn+1)||!training_reserve(pn+1)){staff_cursor=id;*failure="cannot_expand_player_references";return 0;}
 uint32_t pdata=players+pn*70,state=states+id*79;uint8_t old_staff[110],old_state[79],old_player[70];
 memcpy(old_staff,g_mem+s,110);memcpy(old_state,g_mem+state,79);memcpy(old_player,g_mem+pdata,70);
 uint32_t private_pool=rt_alloc(16);if(!private_pool){staff_cursor=id;*failure="out_of_memory";return 0;}
 memcpy(g_mem+pdata,r+352,70);wr32(g_mem,pdata,pn);
 int ca=(int16_t)rd16(g_mem,pdata+5),pa=(int16_t)rd16(g_mem,pdata+7);if(ca<1)ca=50;if(ca>200)ca=200;if(pa<1)pa=pa==-2?175:130;if(pa>200)pa=200;if(pa<ca)pa=ca;
 wr16(g_mem,pdata+5,ca);wr16(g_mem,pdata+7,pa);wr32(g_mem,PLAYER_N,pn+1);
 wr32(g_mem,private_pool,pn);wr32(g_mem,private_pool+4,rd32(g_mem,nation));wr32(g_mem,private_pool+8,0);wr32(g_mem,private_pool+12,0);
 uint32_t old_pool[3]={rd32(g_mem,self+0x3c),rd32(g_mem,self+0x40),rd32(g_mem,self+0x44)},old_nation_count=rd32(g_mem,nation+0x88);
 wr32(g_mem,self+0x3c,private_pool);wr32(g_mem,self+0x40,1);wr32(g_mem,self+0x44,1);wr32(g_mem,nation+0x88,350);
 /* These are fresh rows, not retired people. Explicitly mark both contract
  * indexes absent before the original's detach calls (0x7abc4a..0x7abc5d),
  * so a zero-initialized dormant row cannot refer to another person's row 0. */
 wr32(g_mem,state,UINT32_MAX);wr32(g_mem,state+4,UINT32_MAX);
 g_mem[state+0xb]=(uint8_t)((g_mem[state+0xb]&~0x80u)|0x30u);
 regenerating=1;call(0x7abac0u,self,1,&s);regenerating=0;
 wr32(g_mem,self+0x3c,old_pool[0]);wr32(g_mem,self+0x40,old_pool[1]);wr32(g_mem,self+0x44,old_pool[2]);wr32(g_mem,nation+0x88,old_nation_count);rt_free(private_pool);
 if(rt_unwinding){*failure="native_player_initialization_unwound";return 0;}
 if(rd32(g_mem,s+0x61)!=pdata||g_mem[s+0x5f]!=2){*failure="native_player_initialization_rejected";goto rollback;}
 uint8_t resolved[70];memcpy(resolved,g_mem+pdata,70);
 for(unsigned off=0x1e;off<=0x44;off++)if(historical_attribute_relative(off)){
  uint32_t rating[]={pdata,(uint32_t)(int32_t)(int8_t)g_mem[pdata+off]};
  resolved[off]=(uint8_t)call(0x544380u,0,2,rating);if(rt_unwinding){*failure="native_attribute_resolution_unwound";return 0;}
 }
 int scale=age>=20?100:25+(age-12)*75/8;
 int scaled_ca=ca*scale/100;if(scaled_ca<1)scaled_ca=1;
 historical_attributes_prepare(g_mem+pdata,r+352,resolved,scaled_ca);wr32(g_mem,pdata,pn);
 {uint32_t tm=rd32(g_mem,0xde1f44u),tr=tm?rd32(g_mem,tm+0x651d):0;
  if(tr){memset(g_mem+tr+pn*6u,0,6);g_mem[tr+pn*6u]=g_mem[pdata+0xf]>=15?6:1;}}
 wr16(g_mem,pdata+5,(unsigned)(ca*scale/100)>0?(unsigned)(ca*scale/100):1);wr16(g_mem,pdata+7,pa);
 for(int off=9;off<=13;off+=2){int rep=(int16_t)rd16(g_mem,pdata+off);if(rep<1)rep=1;if(rep>10000)rep=10000;rep=rep*scale/100;wr16(g_mem,pdata+off,rep?rep:1);}
 wr32(g_mem,s+4,first);wr32(g_mem,s+8,last);wr32(g_mem,s+12,common);date_set(s+16,get16(r+188),birth_day);
 for(unsigned i=0;i<8;i++)if(r[422+i]>=1&&r[422+i]<=20)g_mem[s+0x56+i]=r[422+i];
 wr16(g_mem,s+0x18,age);wr32(g_mem,s+0x1a,nation);wr32(g_mem,s+0x1e,0);g_mem[s+0x3d]=11;g_mem[s+0x6d]=0;
 call(0x538ec0u,0,1,&s);if(rt_unwinding){*failure="native_attribute_adaptation_unwound";return 0;}call(0x538bc0u,0,1,&s);if(rt_unwinding){*failure="native_attribute_adaptation_unwound";return 0;}
 /* No random club placement is suppressed now: request this exact parent club. */
 uint32_t args[]={s,club};uint32_t result=call(0x7a6f10u,self,2,args);if(rt_unwinding){*failure="native_club_placement_unwound";return 0;}
 uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&s);if(rt_unwinding){*failure="native_contract_lookup_unwound";return 0;}
 if(!(result&255u)||rd32(g_mem,s+0x39)!=club||!contract||rd32(g_mem,contract)!=id||rd32(g_mem,contract+4)!=rd32(g_mem,club)){
  /* Never destroy a partially created contract: preserve the live person and
   * report a failed placement. Name matching prevents another person next year. */
  if(!(result&255u))*failure="club_placement_rejected";
  else if(rd32(g_mem,s+0x39)!=club)*failure="wrong_club_assigned";
  else if(!contract)*failure="main_contract_missing";
  else *failure="main_contract_mismatch";
  if(contract||rd32(g_mem,s+0x39)){fprintf(stderr,"recomp: historical intake: incomplete placement of staff %u\n",id);return 0;}goto rollback;
 }
 {
  int end_year=rd16(g_mem,DATE+2)+2,end_month,end_day;
  month_day(rd16(g_mem,DATE+2),(int16_t)rd16(g_mem,DATE),&end_month,&end_day);
  if(end_day>month_days(end_year,end_month))end_day=month_days(end_year,end_month);
  date_set(s+0x46,end_year,doy(end_year,end_month,end_day));
 }
 stats_club_record(pdata);if(rt_unwinding){*failure="player_statistics_creation_unwound";return 0;}
 unsigned team=youth_team_for_club(club,age);
 if(team==CLUB_RESERVES){uint32_t args[]={club};if(!call(0x542740u,0,1,args))team=CLUB_FIRST;if(rt_unwinding){*failure="reserve_assignment_check_unwound";return 0;}}
 if(!club_team_move(rd32(g_mem,club),id,team,age)||!intake_ledger_record(r,id))rt_fatal("historical intake: reserved assignment failed");
 return 1;
rollback:
 memcpy(g_mem+s,old_staff,110);memcpy(g_mem+state,old_state,79);memcpy(g_mem+pdata,old_player,70);wr32(g_mem,PLAYER_N,pn);staff_cursor=id;return 0;
}
static void intake_log_field(FILE *f,const char *s)
{
 fputc('"',f);
 for(const unsigned char *p=(const unsigned char *)s;*p;p++){
  if(*p=='"'||*p=='\\')fputc('\\',f);
  if(*p=='\r'||*p=='\n'||*p=='\t')fputc(' ',f);else fputc(*p,f);
 }
 fputc('"',f);
}
static void intake_log_record(FILE *f,const uint8_t *r,const char *date,const char *batch,
                              const char *status,const char *reason,int age,uint32_t existing_staff)
{
 if(!f)return;
 char first[52],last[52],common[52],club[52],nation[52],dob[16],identity[65];
 memcpy(first,r+32,51);first[51]=0;memcpy(last,r+84,51);last[51]=0;
 memcpy(common,r+136,51);common[51]=0;memcpy(club,r+196,51);club[51]=0;
 memcpy(nation,r+300,51);nation[51]=0;
 int month,day;month_day(get16(r+188),get16(r+190),&month,&day);
 snprintf(dob,sizeof dob,"%04u-%02d-%02d",get16(r+188),month,day);
 char staff[16];if(existing_staff==UINT32_MAX)snprintf(staff,sizeof staff,"none");
 else snprintf(staff,sizeof staff,"%u",existing_staff);
 static const char hex[]="0123456789abcdef";
 for(unsigned i=0;i<32;i++){identity[i*2]=hex[r[i]>>4];identity[i*2+1]=hex[r[i]&15];}identity[64]=0;
 fprintf(f,"%s,%s,%s,%s,%d,%s,",date,batch,identity,dob,age,staff);
 intake_log_field(f,first);fputc(',',f);intake_log_field(f,last);fputc(',',f);
 intake_log_field(f,common);fputc(',',f);intake_log_field(f,club);fputc(',',f);
 intake_log_field(f,nation);fputc(',',f);intake_log_field(f,status);fputc(',',f);
 intake_log_field(f,reason);fputc('\n',f);
}
static FILE *intake_log_open(const char *date,const char *batch)
{
 char path[1400];const char *folder=win_save_folder();
 if(snprintf(path,sizeof path,"%s/historical-intake.log",folder)>=(int)sizeof path){
  fprintf(stderr,"recomp: historical intake: log path is too long\n");return NULL;
 }
 FILE *f=host_fopen(path,"a");
 if(!f){fprintf(stderr,"recomp: historical intake: cannot open diagnostic log %s\n",path);return NULL;}
 fprintf(f,"\n# Intake date=%s batch=%s; status/reason identify why a record was not inserted.\n",date,batch);
 fputs("date,batch,identity,birth_date,age,existing_staff,first_name,last_name,common_name,club,nation,status,reason\n",f);
 return f;
}
static void intake_record(uint32_t index,int year,int day,int birthday_only,const char *date,const char *batch,FILE *log,
                         uint32_t *added,uint32_t *existing,uint32_t *waiting,
                         uint32_t *failed,uint32_t *ambiguous)
{
 const uint8_t *r=pack+(size_t)index*ROW;
 if(intake_ledger_find(r,NULL))return;
 char key[416];pair_key(key,(char *)r+32,(char *)r+84);
 uint32_t found=map_get(&present,key);
 if(found){
  if(found==UINT32_MAX){(*ambiguous)++;intake_log_record(log,r,date,batch,"skipped","ambiguous_existing_name",-1,UINT32_MAX);}
  else if(intake_ledger_record(r,found-1)){(*existing)++;intake_log_record(log,r,date,batch,"skipped","already_in_database",-1,found-1);}
  else{(*failed)++;intake_log_record(log,r,date,batch,"skipped","identity_ledger_failure",-1,found-1);}
  return;
 }
 int birth_day,age=born_age(r,year,day,&birth_day);
 if(age<12){(*waiting)++;intake_log_record(log,r,date,batch,"skipped","below_12",age,UINT32_MAX);return;}
 if(birthday_only&&age!=12)return;
 pair_key(key,(char *)r+196,(char *)r+248);uint32_t club=map_get(&clubs,key);
 normalize(key,(char *)r+300);uint32_t nation=map_get(&nations,key);
 if(!club||club==UINT32_MAX){(*failed)++;intake_log_record(log,r,date,batch,"skipped",club?"ambiguous_club":"club_not_found",age,UINT32_MAX);return;}
 if(!nation||nation==UINT32_MAX){(*failed)++;intake_log_record(log,r,date,batch,"skipped",nation?"ambiguous_nation":"nation_not_found",age,UINT32_MAX);return;}
 if(get32(r+192)&1u)age=year-(int)get16(r+188);
 const char *failure="player_insertion_failed";
 if(insert_player(r,club,nation,age,birth_day,&failure)){
  uint32_t id;intake_ledger_find(r,&id);pair_key(key,(char *)r+32,(char *)r+84);
  if(!map_put(&present,key,id+1))rt_fatal("historical intake: no identity memory");
  (*added)++;intake_log_record(log,r,date,batch,"inserted","",age,UINT32_MAX);
 }else{(*failed)++;intake_log_record(log,r,date,batch,"skipped",failure,age,UINT32_MAX);}
}
/* An intake may initialize new people only. Preserve the live values at this
 * boundary, including development since game creation, rather than restoring
 * a database or a start-of-game snapshot. Native services still run normally
 * for contracts and statistics of the appended people. */
static uint8_t *preserve_live_players(uint32_t pn,uint32_t sn)
{
 if(pn>1000000u||sn>2000000u)rt_fatal("historical intake: invalid live player count");
 uint8_t *copy=malloc((size_t)pn*70u+(size_t)sn*8u+1u);
 if(!copy)rt_fatal("historical intake: cannot preserve live player values");
 memcpy(copy,g_mem+rd32(g_mem,PLAYER),(size_t)pn*70u);
 uint32_t staff=rd32(g_mem,STAFF);
 for(uint32_t i=0;i<sn;i++)memcpy(copy+(size_t)pn*70u+i*8u,g_mem+staff+i*110u+0x56,8);
 return copy;
}
static void restore_live_players(uint8_t *copy,uint32_t pn,uint32_t sn)
{
 uint32_t players=rd32(g_mem,PLAYER),staff=rd32(g_mem,STAFF);unsigned changed=0;
 for(uint32_t i=0;i<pn;i++){
  uint32_t at=players+i*70u;
  if(rd32(g_mem,at)!=get32(copy+i*70u))rt_fatal("historical intake: live player identity changed");
  if(memcmp(g_mem+at,copy+i*70u,70)){memcpy(g_mem+at,copy+i*70u,70);changed++;}
 }
 for(uint32_t i=0;i<sn;i++){
  uint32_t at=staff+i*110u,p=rd32(g_mem,at+0x61);
  /* Previously dormant staff are now new players and keep their new values. */
  if(p<players||(p-players)%70u||(p-players)/70u>=pn)continue;
  memcpy(g_mem+at+0x56,copy+(size_t)pn*70u+i*8u,8);
 }
 free(copy);
 if(changed)fprintf(stderr,"recomp: historical intake: preserved live attributes of %u existing players\n",changed);
}
static void intake(int initial)
{
 (void)initial;
 if(rt_unwinding||season_change_is_creating()||!season_game_on()||!load_pack()||!count)return;
 int year=rd16(g_mem,DATE+2),day=(int16_t)rd16(g_mem,DATE),month,dom;
 if(year<1901||day<0||day>=365+leap(year)||(year==last_year&&day==last_day))return;
 month_day(year,day,&month,&dom);
 uint32_t backfill_batch=0;
 int has_backfill=intake_ledger_backfill_take(&backfill_batch);
 int batch=has_backfill?(int)backfill_batch:calendar_batch(year,day);
 uint32_t birthday_key_today=(uint32_t)month*32u+(unsigned)dom,birthday_lo=0,birthday_hi=0;
 birthday_range(birthday_key_today,&birthday_lo,&birthday_hi);
 int has_birthday=birthday_lo<birthday_hi;
 uint32_t leap_lo=0,leap_hi=0;int has_leap_birthday=0;
 if(month==2&&dom==28&&!leap(year)){
  birthday_range(2u*32u+29u,&leap_lo,&leap_hi);has_leap_birthday=leap_lo<leap_hi;
 }
 if(batch<0&&!has_birthday&&!has_leap_birthday)return;
 last_year=year;last_day=day;staff_cursor=0;
 if(!build_maps()){fprintf(stderr,"recomp: historical intake: cannot index loaded world\n");return;}
 char batch_label[24];snprintf(batch_label,sizeof batch_label,"%d/30",batch<0?0:batch+1);
 char date_label[16];snprintf(date_label,sizeof date_label,"%04d-%02d-%02d",year,month,dom);
 FILE *log=intake_log_open(date_label,batch_label);
 uint32_t live_pn=rd32(g_mem,PLAYER_N),live_sn=rd32(g_mem,STAFF_N);
 uint8_t *live_values=preserve_live_players(live_pn,live_sn);
 uint32_t added=0,existing=0,waiting=0,failed=0,ambiguous=0;
 if(batch>=0){
   uint32_t stride=count<30u?1u:30u;
   uint32_t start=count<30u?(batch==0?0:count):(uint32_t)batch;
   for(uint32_t pos=start;pos<count&&!rt_unwinding;pos+=stride)
    intake_record(birth_order[pos],year,day,0,date_label,batch_label,log,&added,&existing,&waiting,&failed,&ambiguous);
 }
 for(uint32_t pos=birthday_lo;pos<birthday_hi&&!rt_unwinding;pos++)
   if(batch<0||pos%30u!=(uint32_t)batch)
   intake_record(birth_order[pos],year,day,1,date_label,batch_label,log,&added,&existing,&waiting,&failed,&ambiguous);
 for(uint32_t pos=leap_lo;pos<leap_hi&&!rt_unwinding;pos++)
   if(batch<0||pos%30u!=(uint32_t)batch)
   intake_record(birth_order[pos],year,day,1,date_label,batch_label,log,&added,&existing,&waiting,&failed,&ambiguous);
 if(has_backfill&&!rt_unwinding)intake_ledger_backfill_complete();
 restore_live_players(live_values,live_pn,live_sn);
 if(log){int failed_write=ferror(log);if(fclose(log)||failed_write)fprintf(stderr,"recomp: historical intake: failed to flush diagnostic log\n");}
 fprintf(stderr,"recomp: historical intake %d: batch %d, %u inserted, %u already present, %u below 12, %u unresolved (%u ambiguous existing names)\n",year,batch,added,existing,waiting,failed+ambiguous,ambiguous);
}
void historical_intake_day(void){intake(0);}
void historical_intake_new_game(void){player_end=rd32(g_mem,PLAYER_N)+rt_historical_spare;intake_ledger_backfill_start();intake(1);if(!rt_unwinding)rt_attribute_audit("after-historical-intake");}
void historical_intake_loaded(void){stats_repair_loaded();if(rt_unwinding)return;if(!training_reserve(rd32(g_mem,PLAYER_N)))rt_fatal("cannot extend loaded training references");player_end=rd32(g_mem,PLAYER_N)+rt_historical_spare;intake_ledger_backfill_start();historical_intake_day();}

int historical_intake_prebuild(const char *dir,char *report,unsigned room)
{
 if(!load_pack() || !count){snprintf(report,room,"Nessun catalogo importato da preparare. Importa gli ZIP prima.");return 0;}
 HistoricalNameRequest *r=calloc(count,sizeof *r);
 if(!r){snprintf(report,room,"Memoria insufficiente per la preparazione.");return 0;}
 for(uint32_t i=0;i<count;i++){uint8_t *p=pack+i*ROW;r[i]=(HistoricalNameRequest){(char *)p+32,(char *)p+84,(char *)p+136};}
 char error[256];int n=historical_names_prebuild(dir,r,count,error,sizeof error);free(r);
 if(n<0){snprintf(report,room,"Preparazione non completata: %s",error);return 0;}
 snprintf(report,room,"Database preparato: %u giocatori controllati, %d nomi aggiunti.\n%s\nI dati preparati saranno riusati quando corrispondono al database caricato.",count,n,
          historical_names_cache_hit()?"Copia preparata gia valida.":"Copia preparata salvata su disco.");return 1;
}
