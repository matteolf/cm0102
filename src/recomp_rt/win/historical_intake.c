/* Historical people enter through the original regen and contract lifecycle.
 * Evidence: docs/historical-player-intake.md; original 0x7abac0 / 0x7a6f10.
 * No live table is rebased. The loader reserves canonical names and blank rows. */
#include "historical_intake.h"
#include "historical_attributes.h"
#include "club_aliases.h"
#include "club_organization.h"
#include "player_visibility.h"
#include "historical_person_fixes.h"
#include "historical_name_variants.h"
#include "intake_arrival_news.h"
#include "historical_capacity.h"
#include "historical_names.h"
#include "options.h"
#include "startup_workers.h"
#include "player_import.h"
#include "intake_ledger.h"
#include "intake_preference_sort.h"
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
#define LIMIT PLAYER_IMPORT_MAX_PLAYERS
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
static uint32_t *contract_owners,contract_owner_count;
static unsigned placement_warnings;
static uint32_t count,staff_cursor,generation;
static int attempted,regenerating,last_year,last_day=-1,preparing_data,preparing_start_screen;
static uint32_t reconcile_cursor,reconcile_added;
static unsigned reconcile_wait;
static int reconcile_active;
static int deferred_year,deferred_start,deferred_days,loading;
static unsigned processing_depth;
void historical_intake_processing(int active){if(active)processing_depth++;else if(processing_depth)processing_depth--;}
static void recovery_reset(void);
void historical_intake_loading(int active){loading=active!=0;if(loading){reconcile_active=0;recovery_reset();}}
static Map present,aliases,names[3],clubs,nations;
static char pack_source[1800];
static void recovery_request(void);
static void recovery_poll(void);

static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned get16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static uint32_t crc32_continue(uint32_t c,const uint8_t *p,size_t n)
{
 /* Expand the reflected nibble table locally to process a byte at a time.
  * Each caller owns its table, including the recovery and startup workers. */
 static const uint32_t nibble[16]={
  0x00000000u,0x1db71064u,0x3b6e20c8u,0x26d930acu,
  0x76dc4190u,0x6b6b51f4u,0x4db26158u,0x5005713cu,
  0xedb88320u,0xf00f9344u,0xd6d6a3e8u,0xcb61b38cu,
  0x9b64c2b0u,0x86d3d2d4u,0xa00ae278u,0xbdbdf21cu
 };
 uint32_t table[256];
 for(unsigned i=0;i<256;i++){
  uint32_t t=(i>>4)^nibble[i&15u];
  table[i]=(t>>4)^nibble[t&15u];
 }
 while(n--)c=(c>>8)^table[(c^*p++)&255u];
 return c;
}
static uint32_t crc32(const uint8_t *p,size_t n){return ~crc32_continue(~0u,p,n);}
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int month_days(int y,int m){static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31};return d[m-1]+(m==2&&leap(y));}
static int doy(int y,int m,int d){for(int i=1;i<m;i++)d+=month_days(y,i);return d-1;}
static void month_day(int y,int day,int *m,int *d){*m=1;while(*m<12&&day>=month_days(y,*m)){day-=month_days(y,*m);++*m;}*d=day+1;}
static void date_set(uint32_t at,int y,int day){wr16(g_mem,at,day);wr16(g_mem,at+2,y);wr32(g_mem,at+4,leap(y));}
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
/* The live database may use localized names even when eng.lng cannot
 * supply aliases (for example after a save is loaded). */
static void nation_key(char *out,const char *name)
{
 normalize(out,gold_club_federation(name));
}
static void club_pair_key(char out[416],const char *name,const char *nation)
{
 char x[208],y[208];normalize(x,name);nation_key(y,nation);snprintf(out,416,"%s|%s",x,y);
}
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
/* Keep exact names first; a canonical alias must be unique within its nation. */
static void club_key(char out[416],const char *name,const char *nation)
{
 char canonical[52],label[80];const char *translated=gold_club_translation(name,nation);
 gold_club_parent_key(translated?translated:name,canonical);
 snprintf(label,sizeof label,"club:%s",canonical);club_pair_key(out,label,nation);
}
static int club_index(const char *name,const char *nation,uint32_t club)
{
 char key[416];club_pair_key(key,name,nation);if(!map_put(&clubs,key,club))return 0;
 club_key(key,name,nation);return map_put(&clubs,key,club);
}
static uint32_t club_lookup(const char *name,const char *nation)
{
 char key[416],parent[52];
 club_pair_key(key,name,nation);uint32_t c=map_get(&clubs,key);if(c)return c;
 if(!strcasecmp(nation,"Argentina")&&gold_club_subsidiary_parent(name,nation,parent)){
  club_pair_key(key,parent,nation);uint32_t owner=map_get(&clubs,key);
  if(!owner){club_key(key,parent,nation);owner=map_get(&clubs,key);}
  if(owner&&owner!=UINT32_MAX)return owner;
 }
 club_key(key,name,nation);return map_get(&clubs,key);
}
/* Match spelling/split variants through full/common names, but only with the
 * same complete birthday and nationality. Ambiguous aliases never pick an ID. */
static void alias_key(char out[416],const char *name,unsigned born,unsigned day,const char *nation)
{
 char n[208],country[208];normalize(n,name);nation_key(country,nation);
 if(strlen(n)<3||!*country||born<1800||day>=(unsigned)(365+leap(born))){*out=0;return;}
 snprintf(out,416,"%u:%u:%.100s:%.200s",born,day,country,n);
}
static void variant_first(char out[208],char head[208],const char *first,const char *last,unsigned born,unsigned day)
{
 /* Native 3.9.68 uses Mohamud; verified later sources use Mohamed (Adama). */
 if(born==1983&&day==356&&gold_ascii_equal(last,"Sarr")&&
   (gold_ascii_equal(first,"Mohamud")||gold_ascii_equal(first,"Mohamed Adama")||gold_ascii_equal(first,"Adama Mohamud")))first="Mohamed";
 char folded[208],word[52];normalize(folded,first);gold_collapse_letters(out,folded);
 gold_first_word(word,first);normalize(folded,word);gold_collapse_letters(head,folded);
}
static void variant_alias_key(char out[416],const char *first,const char *last,unsigned born,unsigned day,const char *nation)
{
 char full[208],head[208],surname[208],folded[208],name[208],key[416];
 variant_first(full,head,first,last,born,day);normalize(folded,last);gold_collapse_letters(surname,folded);
 if(strlen(head)<3||strlen(folded)<4||strlen(surname)<3){*out=0;return;}
 snprintf(name,sizeof name,"%.100s|%.100s",head,surname);alias_key(key,name,born,day,nation);
 if(!*key){*out=0;return;}snprintf(out,416,"v:%.413s",key);
}
static void ae_alias_key(char out[416],const char *name,unsigned born,unsigned day,const char *nation)
{
 char expanded[320],key[416];
 if(strlen(name)>=(sizeof expanded+1)/2||!gold_ae_candidate(name)){*out=0;return;}
 gold_expand_ae(expanded,name);
 alias_key(key,expanded,born,day,nation);
 if(*key)snprintf(out,416,"ae:%.412s",key);else *out=0;
}
static int index_aliases(const char *first,const char *last,const char *common,unsigned born,unsigned day,const char *nation,int nordic,uint32_t value)
{
 char full[160],key[416];snprintf(full,sizeof full,"%.51s %.51s",first,last);
 if(nordic){ae_alias_key(key,full,born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;}
 variant_alias_key(key,first,last,born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;
 alias_key(key,full,born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;
 if(common&&*common){alias_key(key,common,born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;}
 if(gold_messi_label(first,last,born,day)){
  alias_key(key,"Lionel Messi",born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;
  alias_key(key,"Leo Messi",born,day,nation);if(*key&&!map_put(&aliases,key,value))return 0;
 }
 return 1;
}
static uint32_t alias_present(const uint8_t *r)
{
 if(get32(r+192))return 0; /* Unknown/estimated day is insufficient evidence. */
 char full[160],key[416],country[32];const char *nation=(char*)r+300;
 int nordic=gold_ae_nation(nation);
 nation_key(key,nation);uint32_t np=map_get(&nations,key);
 if(nations.rows){if(!np||np==UINT32_MAX)return 0;snprintf(country,sizeof country,"nation%u",rd32(g_mem,np));nation=country;}
 snprintf(full,sizeof full,"%.51s %.51s",r+32,r+84);
 alias_key(key,full,get16(r+188),get16(r+190),nation);uint32_t id=*key?map_get(&aliases,key):0;
 if(!id&&r[136]){alias_key(key,(char*)r+136,get16(r+188),get16(r+190),nation);id=*key?map_get(&aliases,key):0;}
 if(!id&&nordic){
  ae_alias_key(key,full,get16(r+188),get16(r+190),nation);
  if(*key)id=map_get(&aliases,key);
 }
 if(!id){
  variant_alias_key(key,(char*)r+32,(char*)r+84,get16(r+188),get16(r+190),nation);
  uint32_t candidate=*key?map_get(&aliases,key):0;
  if(candidate==UINT32_MAX)return candidate;
  if(candidate){
   uint32_t s=rd32(g_mem,STAFF)+(candidate-1)*110u,a=rd32(g_mem,s+4),b=rd32(g_mem,s+8);
   /* New-game indexing still has name-table indices; a career has pointers. */
   if(a<rd32(g_mem,0xae2398u))a=rd32(g_mem,0xae23f0u)+a*60u;
   if(b<rd32(g_mem,0xae239cu))b=rd32(g_mem,0xae23f4u)+b*60u;
   if(a&&b){
    char af[208],ah[208],bf[208],bh[208];
    variant_first(af,ah,(char*)r+32,(char*)r+84,get16(r+188),get16(r+190));
    variant_first(bf,bh,win_str(a),win_str(b),get16(r+188),get16(r+190));
    if(gold_variant_first_compatible(af,ah,bf,bh))id=candidate;
   }
  }
 }
 if(!id){
  pair_key(key,(char*)r+32,(char*)r+84);uint32_t candidate=map_get(&present,key);
  if(candidate&&candidate!=UINT32_MAX){
   uint32_t s=rd32(g_mem,STAFF)+(candidate-1)*110u;unsigned born=rd16(g_mem,s+18),day=rd16(g_mem,s+16);int m,d;
   if(born==get16(r+188)&&day<365u+(rd32(g_mem,s+20)!=0)&&np&&np!=UINT32_MAX&&rd32(g_mem,s+26)==np){
    month_day(rd32(g_mem,s+20)?2000:2001,day,&m,&d);
    if(d<=month_days(born,m)&&doy(born,m,d)==(int)get16(r+190))id=candidate;
   }
  }
 }
 return id;
}
static int string_at(uint32_t p){return p && p < 0xef000000u-51u && memchr(g_mem+p,0,51)!=NULL;}
static int free_agent(const uint8_t *r){return (r[430]=='F'&&r[431]=='A')||(!r[196]&&!r[248]);}

#include "historical_pack.inc"
#include "start_date.h"
static StartDate historical_starting_date(void)
{
 int year=season_start_year();
 StartDate date;
 if(start_date_read(year,&date))return date;
 return (StartDate){year,7,1};
}
static int source_birth_shift, game_birth_shift, game_joined_shift;
#include "historical_careers.inc"

void historical_intake_clubs_changed(void){historical_careers_reset();}

typedef struct {
 const uint8_t *rows;
 size_t bytes;
 uint32_t expected;
 int valid;
} PackChecksum;

typedef struct {
 const uint8_t *rows;
 uint32_t first, end, invalid;
} PackRows;

static void check_pack_crc(void *context)
{
 PackChecksum *check=context;
 check->valid=crc32(check->rows,check->bytes)==check->expected;
}

static void check_pack_rows(void *context)
{
 PackRows *range=context;
 range->invalid=range->end;
 for(uint32_t i=range->first;i<range->end;i++){
  const uint8_t *row=range->rows+(size_t)i*ROW;
  if(!recovery_row_valid(row,i?row-ROW:NULL)){range->invalid=i;break;}
 }
}

/* The checksum and both row ranges read the same immutable buffer. Keep
 * validation and reporting order deterministic before filtering any rows. */
static int validate_pack(const uint8_t *rows,uint32_t n,uint32_t checksum,unsigned workers)
{
 PackChecksum crc={rows,(size_t)n*ROW,checksum,0};
 StartupWorker checks[PLAYER_DATA_CPU_MAX-1];
 PackRows ranges[PLAYER_DATA_CPU_MAX-1];
 unsigned active=0, parts=1;
 if(workers>PLAYER_DATA_CPU_MAX)workers=PLAYER_DATA_CPU_MAX;
 if(workers>=2 && n>=4096 && startup_worker_start(checks,check_pack_crc,&crc)){
  active=1;parts=workers-1;
 }else{
  check_pack_crc(&crc);
  if(!crc.valid)return 0;
 }
 for(unsigned i=0;i<parts;i++){
  ranges[i]=(PackRows){rows,n*i/parts,n*(i+1)/parts,0};
  if(i+1<parts && startup_worker_start(&checks[active],check_pack_rows,&ranges[i]))active++;
  else check_pack_rows(&ranges[i]);
 }
 for(unsigned i=0;i<active;i++)startup_worker_join(&checks[i]);
 if(!crc.valid)return 0;
 uint32_t invalid=n;
 for(unsigned i=0;i<parts;i++)if(ranges[i].invalid<ranges[i].end){invalid=ranges[i].invalid;break;}
 if(invalid==n)return 1;
 const uint8_t *r=rows+(size_t)invalid*ROW;
 fprintf(stderr,"recomp: historical intake: invalid row %u (birth=%u day=%u name=%.51s %.51s)\n",
         invalid+1,get16(r+188),get16(r+190),r+32,r+84);
 return 0;
}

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
 if(fread(p,1,bytes,f)!=bytes||fgetc(f)!=EOF||
    !validate_pack(p,n,get32(h+20),startup_worker_limit())){
  free(p);goto bad;
 }
 /* Filter legacy packs too, after validating their entire CRC and layout. */
 uint32_t kept=0;for(uint32_t i=0;i<n;i++)if(gold_intake_birth_allowed(p+i*ROW)){gold_historical_person_fix(p+i*ROW);if(kept!=i)memcpy(p+kept*ROW,p+i*ROW,ROW);kept++;}
 if(kept<n){uint8_t *smaller=realloc(p,kept?(size_t)kept*ROW:1);if(smaller)p=smaller;}
 n=kept;
 fclose(f);pack=p;count=n;append_historical_pack();snprintf(pack_source,sizeof pack_source,"%s",path);fprintf(stderr,"recomp: historical intake: %u real players loaded\n",count);return 1;
bad:fclose(f);fprintf(stderr,"recomp: historical intake: rejected damaged player pack %s\n",path);return 0;
}
void historical_intake_date_shifts(int source_birth,int game_birth,int game_joined)
{
 source_birth_shift=source_birth;
 game_birth_shift=game_birth;
 game_joined_shift=game_joined;
}

int historical_intake_prepare(const char *dir,int start_screen)
{
 preparing_data=dir!=NULL;
 preparing_start_screen=start_screen;
 if(!load_pack()){historical_capacity_prepare(0);return 0;}
 if(!historical_capacity_prepare(count+4096u))return 0;
 if(!dir)return 1;
 char folder[1600];if(!*dir){snprintf(folder,sizeof folder,"%s/Data",win_game_dir);dir=folder;}
 HistoricalNameRequest *requests=calloc(count?count:1,sizeof *requests);if(!requests)return 0;
 for(uint32_t i=0;i<count;i++){uint8_t *r=pack+i*ROW;requests[i]=(HistoricalNameRequest){(char *)r+32,(char *)r+84,(char *)r+136};}
 unsigned workers=startup_worker_limit();
 char error[256];int n=historical_names_prepare_parallel(dir,requests,count,error,sizeof error,workers);free(requests);
 if(n<0){fprintf(stderr,"recomp: historical intake names: %s\n",error);historical_capacity_prepare(0);return 0;}return 1;
}
uint32_t historical_intake_reserve_count(void){return historical_capacity_extra();}
/* Only the source database of a new career contains absolute attributes.
 * Never apply this operation to a live or restored career. */
static void apply_starting_profiles(void)
{
 Map live={0};uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N);
 uint32_t first=rd32(g_mem,0xae23f0u),last=rd32(g_mem,0xae23f4u),nf=rd32(g_mem,0xae2398u),nl=rd32(g_mem,0xae239cu);
 if(!map_init(&live,sn)||!map_init(&aliases,3u*(size_t)sn))rt_fatal("cannot index starting player profiles");char key[416];
 for(uint32_t i=0;i<sn;i++){
  uint32_t at=staff+i*110,a=rd32(g_mem,at+4),b=rd32(g_mem,at+8),p=rd32(g_mem,at+0x61);
  if(a>=nf||b>=nl||p>=pn||!string_at(first+a*60)||!string_at(last+b*60))continue;
  pair_key(key,win_str(first+a*60),win_str(last+b*60));if(!map_put(&live,key,i+1))rt_fatal("cannot index starting player identity");
  uint32_t ci=rd32(g_mem,at+12),cb=rd32(g_mem,0xae23f8u),cn=rd32(g_mem,0xae23a0u),ni=rd32(g_mem,at+0x1a),nb=rd32(g_mem,0xae23a8u),nn=rd32(g_mem,0xae2350u);
  int born=rd16(g_mem,at+18),day=(int16_t)rd16(g_mem,at+16),m,d;
  if(ni<nn&&nb&&born>=1800&&day>=0&&day<365+(rd32(g_mem,at+20)!=0)){
   month_day(rd32(g_mem,at+20)?2000:2001,day,&m,&d);
   born+=source_birth_shift;
   int last_day=month_days(born,m),birthday=doy(born,m,d>last_day?last_day:d);
   if(string_at(nb+ni*290u+4)&&!index_aliases(win_str(first+a*60),win_str(last+b*60),
      ci<cn&&string_at(cb+ci*60)?win_str(cb+ci*60):"",born,birthday,win_str(nb+ni*290u+4),
      gold_ae_nation(win_str(nb+ni*290u+4)),i+1))rt_fatal("cannot index starting player aliases");
  }
 }
 historical_starting_careers(preparing_start_screen);
 unsigned changed=0,matured=0;
 for(uint32_t i=0;i<count;i++){
  const uint8_t *r=pack+i*ROW;pair_key(key,(char*)r+32,(char*)r+84);uint32_t id=map_get(&live,key);if(!id)id=alias_present(r);if(!id||id==UINT32_MAX)continue;
  uint32_t at=staff+(id-1)*110,pid=rd32(g_mem,at+0x61);int born=rd16(g_mem,at+0x12),day=(int16_t)rd16(g_mem,at+0x10),m,d;
  born+=source_birth_shift;
  if(pid>=pn||born!=(int)get16(r+188)||day<0||day>=365+(rd32(g_mem,at+0x14)!=0))continue;
  month_day(rd32(g_mem,at+0x14)?2000:2001,day,&m,&d);if(doy(born,m,d>month_days(born,m)?month_days(born,m):d)!=(int)get16(r+190))continue;
  uint32_t p=players+pid*70;if(rd32(g_mem,p)!=pid)continue;
  uint8_t before[70];memcpy(before,g_mem+p,70);
  if(historical_choose_profile(g_mem+p,r+352))historical_best_personality(g_mem+at+0x56,r+422);
  changed+=memcmp(before,g_mem+p,70)!=0;
 }
 /* Apply after all source comparisons, once, while attributes are absolute.
  * A restored save never enters this path. */
 StartDate initial=historical_starting_date();
 int initial_day=doy(initial.year,initial.month,initial.day);
 for(uint32_t i=0;i<sn;i++){
  uint32_t at=staff+i*110,pid=rd32(g_mem,at+0x61);
  int born=rd16(g_mem,at+18),bd=(int16_t)rd16(g_mem,at+16);
  if(pid>=pn||born<1800||born==1900||bd<0)continue;
  uint8_t *p=g_mem+players+pid*70;int before=(int16_t)get16(p+5);
  int bm,dd;month_day(rd32(g_mem,at+20)?2000:2001,bd,&bm,&dd);
  int birthday=doy(initial.year,bm,dd>month_days(initial.year,bm)?month_days(initial.year,bm):dd);
  historical_database_mature(p,initial.year-born-game_birth_shift-(initial_day<birthday));
  matured+=(int16_t)get16(p+5)!=before;
 }
 map_free(&live);map_free(&aliases);fprintf(stderr,"recomp: new-career base profiles: %u source updates, %u age/potential corrections before native initialization\n",changed,matured);
}
void historical_intake_before_id_pass(void)
{
 /* Preferences have their own allocation. At this boundary EVERY database
  * reference is still a row ID, so extending the table cannot dangle pointers.
  * Saved worlds already contain these records and do not take this path. */
 uint32_t extra=historical_capacity_extra();
 if(!preparing_data)return;
 preparing_data=0;
 if(!extra){
  apply_starting_profiles();
  return;
 }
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
  if(g_mem[s+0x5f]==6&&rd32(g_mem,s+0x61)==UINT32_MAX&&rd32(g_mem,s+0x39)==UINT32_MAX&&
     (int32_t)rd32(g_mem,s+4)<0&&(int32_t)rd32(g_mem,s+8)<0&&rd32(g_mem,s+12)==0)
   wr32(g_mem,s+0x65,n+used++);
 }
 apply_starting_profiles();
}
void historical_intake_after_load(void)
{
 preparing_data=0;
 historical_names_after_load();
 historical_names_release();
}
void historical_intake_reset(void)
{
 recovery_reset();historical_careers_reset();
 free(contract_owners);contract_owners=NULL;contract_owner_count=0;
 map_free(&present);map_free(&aliases);map_free(&clubs);map_free(&nations);for(int i=0;i<3;i++)map_free(names+i);
 reconcile_active=0;reconcile_cursor=reconcile_added=0;reconcile_wait=0;
 staff_cursor=0;last_year=0;last_day=-1;regenerating=0;deferred_year=deferred_days=0;
 /* The immutable pack and allocation proof survive create_game's reset. */
}
int historical_intake_reload(void)
{
 /* Import cannot change the allocation proof of a live or partly loaded
  * world. The caller reloads any retained start-screen database separately. */
 if(season_game_on()||season_change_is_creating()||preparing_data||regenerating)return 0;
 historical_intake_reset();historical_names_release();
 free(pack);pack=NULL;count=0;attempted=0;pack_source[0]=0;
 historical_capacity_prepare(0);
 ++generation;
 return 1;
}
uint32_t historical_intake_generation(void){return generation;}
/* The UI translates nation and club names. Import catalogues retain the
 * English database names; use eng.lng and the original club-row mapping to
 * add aliases without guessing or changing live names. */
static int translated_aliases(uint32_t club,uint32_t nc,uint32_t natclubs,uint32_t nation,uint32_t nn)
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
  nation_key(key,name);if(*key)ok=map_put(&nations,key,nation+i*290);
 }
 for(uint32_t i=0;i<nc-natclubs&&ok;i++){
  uint32_t at=club+i*581,old=mapping?rd32(g_mem,mapping+i*4):i,np=rd32(g_mem,at+83);
  if((!mapping&&c!=nc)||old>=c||np<nation||(np-nation)%290||(np-nation)/290>=nations_count)continue;
  const char *name=(char*)data+32+old*79u,*nation_name=(char*)data+na+(np-nation)/290*109u;
  if(!memchr(name,0,51)||!memchr(nation_name,0,51))continue;
  ok=club_index(name,nation_name,at);
  if(ok&&memchr(name+52,0,26)&&name[52]){ok=club_index(name+52,nation_name,at);}
 }
 free(data);return ok;
}
static int english_aliases(uint32_t club,uint32_t nc,uint32_t natclubs,uint32_t nation,uint32_t nn)
{
 if(!translated_aliases(club,nc,natclubs,nation,nn))return 0;
 static const char *const aliases[][2]={{"North Macedonia","FYR of Macedonia"},{"Netherlands","Holland"},{"Czechia","Czech Republic"},{"Eswatini","Swaziland"},{"Cabo Verde","Cape Verde"},{"Gambia","The Gambia"}};
 for(unsigned i=0;i<sizeof aliases/sizeof *aliases;i++){
  char a[416],b[416];normalize(a,aliases[i][0]);normalize(b,aliases[i][1]);uint32_t ap=map_get(&nations,a),bp=map_get(&nations,b);
  if(ap&&ap!=UINT32_MAX&&!bp){if(!map_put(&nations,b,ap))return 0;}
  else if(bp&&bp!=UINT32_MAX&&!ap){if(!map_put(&nations,a,bp))return 0;}
 }
 return 1;
}
static int build_maps(void)
{
 uint32_t staff=rd32(g_mem,STAFF),ns=rd32(g_mem,STAFF_N),nc=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u);
 if(!staff||ns<16||ns>2000000u||nc>100000u||nn>2048u)return 0;
 if(!map_init(&present,(size_t)ns+count)||!map_init(&aliases,3u*((size_t)ns+count))||!map_init(&clubs,nc*8u)||!map_init(&nations,(size_t)nn+16u))return 0;
 static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u},counts[]={0xae2398u,0xae239cu,0xae23a0u};
 for(int k=0;k<3;k++){
  uint32_t n=rd32(g_mem,counts[k]),base=rd32(g_mem,bases[k]);if(n>1000000u||(!base&&n)||!map_init(names+k,n))return 0;
  for(uint32_t i=0;i<n;i++){uint32_t p=base+i*60;if(!string_at(p))return 0;if(*win_str(p)&&!map_get(names+k,win_str(p))&&!map_put(names+k,win_str(p),p))return 0;}
 }
 char key[416];for(uint32_t i=0;i<ns;i++){
  uint32_t s=staff+i*110,a=rd32(g_mem,s+4),b=rd32(g_mem,s+8);if((a&&!string_at(a))||!string_at(b)||!*win_str(b))continue;
  pair_key(key,a?win_str(a):"",win_str(b));if(!map_put(&present,key,i+1))return 0;
  uint32_t common=rd32(g_mem,s+12),nation=rd32(g_mem,s+0x1a);
  uint32_t natbase=rd32(g_mem,0xae23a8u);
  if(nation>=natbase&&natbase&&(nation-natbase)%290u==0&&(nation-natbase)/290u<nn&&string_at(nation+4)){
   char country[32];snprintf(country,sizeof country,"nation%u",rd32(g_mem,nation));
   if(!index_aliases(a?win_str(a):"",win_str(b),string_at(common)?win_str(common):"",rd16(g_mem,s+18),rd16(g_mem,s+16),country,gold_ae_nation(win_str(nation+4)),i+1))return 0;
  }
 }
 uint32_t nat=rd32(g_mem,0xae23a8u);if(!nat&&nn)return 0;
 for(uint32_t i=0;i<nn;i++){uint32_t p=nat+i*290;if(!string_at(p+4))return 0;nation_key(key,win_str(p+4));if(*key&&!map_put(&nations,key,p))return 0;}
 uint32_t club=rd32(g_mem,0xae23b4u),natclubs=rd32(g_mem,0xae2360u);if(!club||natclubs>nc)return 0;
 for(uint32_t i=0;i<nc-natclubs;i++){
  uint32_t c=club+i*581,n=rd32(g_mem,c+83);if(n<nat||!nn||(n-nat)%290||(n-nat)/290>=nn||!string_at(n+4)||!string_at(c+4))continue;
  if(!club_index(win_str(c+4),win_str(n+4),c))return 0;
  if(string_at(c+56)&&*win_str(c+56)){if(!club_index(win_str(c+56),win_str(n+4),c))return 0;}
 }
 return english_aliases(club,nc,natclubs,nat,nn)&&intake_ledger_reserve(count)&&club_teams_reserve(count);
}
static uint32_t initial_club(const uint8_t *r)
{
 uint32_t dated=historical_career_club(r);
 /* Some old career timelines name Barcelona B/C, which has no valid nation
  * in 3.9.68. A verified Messi source already identifies the parent club.
  * Do not let an unresolved timeline hide him; retain ambiguity elsewhere. */
 if(dated && (dated!=UINT32_MAX || !gold_messi_record(r) || !gold_barcelona_club(r)))return dated;
 if(free_agent(r))return 0;
 char key[416];uint32_t c=club_lookup((char*)r+196,(char*)r+248);if(c)return c;
 const char *legend_alias=gold_legend_club_alias(r);
 if(legend_alias){pair_key(key,legend_alias,(char*)r+248);c=map_get(&clubs,key);if(c)return c;}
 nation_key(key,(char*)r+248);uint32_t nation=map_get(&nations,key);
 if(nation&&nation!=UINT32_MAX&&string_at(nation+4)){
  c=club_lookup((char*)r+196,win_str(nation+4));if(c)return c;
  if(legend_alias){pair_key(key,legend_alias,win_str(nation+4));c=map_get(&clubs,key);if(c)return c;}
  if(gold_messi_record(r)){
   pair_key(key,"F.C. Barcellona",win_str(nation+4));c=map_get(&clubs,key);if(c)return c;
  }
 }
 return 0;
}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{Cpu saved=cpu;cpu.ecx=self;uint32_t result=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return result;}
/* Use the same native loading panel and message pump as original phases. */
void historical_intake_progress(uint32_t step,uint32_t total)
{
 static uint32_t caption;
 if(rt_unwinding)return;
 if(!caption){caption=win_static_alloc(64);win_put_str(caption,"Inserimento Giocatori",64);}
 uint32_t args[]={caption,step,total};
 call(0x5e76f0u,0,3,args);
}
/* Original 0x8b3c50 allocates six training bytes per PLAYER_N, without spare
 * rows. Native profile/training updates index this allocation by player ID. */
static int training_reserve(uint32_t needed)
{
 uint32_t manager=rd32(g_mem,0xde1f44u);
 if(!manager)return 1; /* new-game intake may precede training construction */
 uint32_t table=rd32(g_mem,manager+0x651d);
 if(!table)return 1;
 uint32_t bytes=rt_block_size(table),pn=rd32(g_mem,PLAYER_N);
 /* The original allocator can round pn*6 up (97706 players: 586240
  * bytes, including four padding bytes). Allocation size is not a row
  * count: validate the live rows, then initialize from the logical end. */
 if(needed>1000000u || pn>1000000u || (uint64_t)pn*6u>bytes){fprintf(stderr,"recomp: training reference capacity invalid: needed=%u players=%u bytes=%u table=%#x manager=%#x\n",needed,pn,bytes,table,manager);return 0;}
 uint32_t total=bytes/6u,grown=table,initialize_end=needed;
 if(total<needed){
  total=(needed+1023u)&~1023u;
  initialize_end=total;
  grown=rt_realloc(table,total*6u,0);
  if(!grown)return 0;
  wr32(g_mem,manager+0x651d,grown);
  fprintf(stderr,"recomp: training references expanded: %u -> %u players\n",pn,total);
 }
 /* Clear padding as well as new rows, including spare rows for later
  * inserts. Preserve all six bytes of each already existing player. */
 if(initialize_end>pn){
  memset(g_mem+grown+pn*6u,0,(initialize_end-pn)*6u);
  for(uint32_t i=pn;i<initialize_end;i++)g_mem[grown+i*6u]=1;
 }
 return 1;
}
/* Native 0x4c79a0 grows the 80-byte contract bank by only 200 rows.
 * Reserve once before any native callback holds a pointer into that bank. */
static int contracts_reserve(uint32_t additional)
{
 uint32_t manager=rd32(g_mem,CONTRACTS);
 if(!manager)return 1;
 uint32_t table=rd32(g_mem,manager),capacity=rd32(g_mem,manager+4),used=rd32(g_mem,manager+8);
 if(used>capacity||capacity>2000000u||additional>2000000u-used||(!table&&capacity))return 0;
 if(used+additional<=capacity)return 1;
 if(table&&rt_block_size(table)<(uint64_t)capacity*80u)return 0;
 uint32_t total=(used+additional+4095u)&~4095u;
 uint32_t grown=rt_realloc(table,total*80u,0);if(!grown)return 0;
 memset(g_mem+grown+capacity*80u,0,(total-capacity)*80u);
 for(uint32_t i=capacity;i<total;i++)wr32(g_mem,grown+i*80u,UINT32_MAX);
 wr32(g_mem,manager,grown);wr32(g_mem,manager+4,total);
 fprintf(stderr,"recomp: new-game contract capacity reserved: %u -> %u rows; existing contracts unchanged\n",capacity,total);
 return 1;
}
/* Match the original contract constructor 0x85ea42..0x85ea6d: a B/C
 * club can keep the player while its parent owns the main contract. */
static uint32_t contract_club(uint32_t club)
{
 uint32_t base=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu),index=UINT32_MAX;
 if(base&&club>=base&&(club-base)%581u==0&&(club-base)/581u<nc)index=(club-base)/581u;
 if(!contract_owners&&nc<=1000000u){contract_owners=calloc(nc,sizeof *contract_owners);if(contract_owners)contract_owner_count=nc;}
 if(index<contract_owner_count&&contract_owners[index])return contract_owners[index];
 static uint32_t flag;
 if(!flag)flag=win_static_alloc(4);
 wr32(g_mem,flag,0);
 uint32_t args[]={club,flag,1},parent=call(0x540a50u,0,3,args);
 uint32_t owner=parent&&!rd32(g_mem,flag)?parent:club;
 if(!rt_unwinding&&index<contract_owner_count)contract_owners[index]=owner;
 return owner;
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
void o_007c6bf0(void);
RT_WRAP(007c6bf0,historical_empty_preference_cleanup)
{
 if(regenerating&&intake_preference_delete_empty(rt_arg(0),rt_arg(1),rd32(g_mem,cpu.esp))){rt_ret_stdcall(0,2);return;}
 o_007c6bf0();
}
static int born_age(const uint8_t *r,int year,int today,int *birth_day)
{
 int by=get16(r+188),m,d;month_day(by,get16(r+190),&m,&d);*birth_day=doy(by,m,d);
 if(d>month_days(year,m))d=month_days(year,m);
 return year-by-(today<doy(year,m,d));
}

/* After pointer/ID round-trips an absent name can refer to a canonical
 * empty name-table row. A non-null pointer alone does not establish identity. */
static int empty_name(uint32_t p,unsigned table)
{
 static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u},counts[]={0xae2398u,0xae239cu,0xae23a0u};
 if(!p||p==0xfffffffeu)return 1;
 uint32_t base=rd32(g_mem,bases[table]),n=rd32(g_mem,counts[table]);
 return base&&p>=base&&(p-base)%60u==0&&(p-base)/60u<n&&!g_mem[p];
}
static int free_staff(uint32_t at,uint32_t id)
{
 return g_mem[at+0x5f]==6&&!rd32(g_mem,at+0x39)&&!rd32(g_mem,at+0x61)&&rd32(g_mem,at)==id&&
        empty_name(rd32(g_mem,at+4),0)&&empty_name(rd32(g_mem,at+8),1)&&empty_name(rd32(g_mem,at+12),2);
}

static int insert_player(const uint8_t *r,uint32_t club,uint32_t nation,int age,int birth_day)
{
 uint32_t first=map_get(names,(char *)r+32),last=map_get(names+1,(char *)r+84),common=r[136]?map_get(names+2,(char *)r+136):0;
 uint32_t self=rd32(g_mem,REGEN),states=rd32(g_mem,STATES),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N),staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N);
 if((r[32]&&!first)||!last||first==UINT32_MAX||last==UINT32_MAX||(r[136]&&!common)||!self||!states||!players||pn>=rt_block_size(players)/70u||sn<16)return 0;
 uint32_t s=0,id=0;for(;staff_cursor<sn-16;staff_cursor++){
  uint32_t at=staff+staff_cursor*110;
  if(free_staff(at,staff_cursor)){s=at;id=staff_cursor++;break;}
 }
 if(!s)return 0;
 if(!stats_reserve(pn+1)||!training_reserve(pn+1)){staff_cursor=id;return 0;}
 uint32_t pdata=players+pn*70,state=states+id*79;uint8_t old_staff[110],old_state[79],old_player[70];
 memcpy(old_staff,g_mem+s,110);memcpy(old_state,g_mem+state,79);memcpy(old_player,g_mem+pdata,70);
 uint32_t private_pool=rt_alloc(16);if(!private_pool){staff_cursor=id;return 0;}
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
 /* Native cleanup in 0x7abac0 queries the old nation before initializing
  * the replacement. A fresh dormant row has none: supply the verified nation
  * before cleanup can call database_get_national_team with NULL. */
 wr32(g_mem,s+0x1a,nation);
 intake_preference_sort_scope(s);
 regenerating=1;call(0x7abac0u,self,1,&s);regenerating=0;
 intake_preference_sort_scope(0);
 wr32(g_mem,self+0x3c,old_pool[0]);wr32(g_mem,self+0x40,old_pool[1]);wr32(g_mem,self+0x44,old_pool[2]);wr32(g_mem,nation+0x88,old_nation_count);rt_free(private_pool);
 if(rt_unwinding)return 0;
 if(rd32(g_mem,s+0x61)!=pdata||g_mem[s+0x5f]!=2)goto rollback;
 uint8_t resolved[70];memcpy(resolved,g_mem+pdata,70);
 int scale=age<12?10:age>=20?100:25+(age-12)*75/8;
 int scaled_ca=age<12?ca:historical_ability_at_age(ca,pa,age);
 int missing=historical_missing_skill(ca,pa,age);
 /* Observed skills develop from the source CA. Missing skills start at
  * the age-adjusted PA baseline at the player's actual starting CA. */
 historical_attributes_prepare(g_mem+pdata,r+352,resolved,ca,scaled_ca,missing);
 wr32(g_mem,pdata,pn);
 {uint32_t tm=rd32(g_mem,0xde1f44u),tr=tm?rd32(g_mem,tm+0x651d):0;
  if(tr){memset(g_mem+tr+pn*6u,0,6);g_mem[tr+pn*6u]=g_mem[pdata+0xf]>=15?6:1;}}
 wr16(g_mem,pdata+5,scaled_ca);wr16(g_mem,pdata+7,pa);
 for(int off=9;off<=13;off+=2){int rep=(int16_t)rd16(g_mem,pdata+off);if(rep<1)rep=1;if(rep>10000)rep=10000;rep=rep*scale/100;wr16(g_mem,pdata+off,rep?rep:1);}
 wr32(g_mem,s+4,first);wr32(g_mem,s+8,last);wr32(g_mem,s+12,common);date_set(s+16,get16(r+188),birth_day);
 for(unsigned i=0;i<8;i++)if(r[422+i]>=1&&r[422+i]<=20)g_mem[s+0x56+i]=r[422+i];
 wr16(g_mem,s+0x18,age);wr32(g_mem,s+0x1a,nation);wr32(g_mem,s+0x1e,0);g_mem[s+0x3d]=11;g_mem[s+0x6d]=0;
 call(0x538ec0u,0,1,&s);if(rt_unwinding)return 0;call(0x538bc0u,0,1,&s);if(rt_unwinding)return 0;
 if(!club){
  /* Native regeneration had its random placement disabled. A free agent must
   * retain absent contract indexes, no squad and no synthetic club history. */
  uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&s);if(rt_unwinding)return 0;
  if(rd32(g_mem,s+0x39)||contract){fprintf(stderr,"recomp: historical intake: free agent %u has unexpected employment\n",id);return 0;}
  wr32(g_mem,state,UINT32_MAX);wr32(g_mem,state+4,UINT32_MAX);date_set(s+0x46,1900,0);
  if(!intake_ledger_record(r,id))rt_fatal("historical intake: cannot record free agent");
  return 1;
 }
 /* No random club placement is suppressed now: request this exact parent club. */
 uint32_t owner=contract_club(club);if(rt_unwinding)return 0;
 uint32_t args[]={s,club};uint32_t result=call(0x7a6f10u,self,2,args);if(rt_unwinding)return 0;
 uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&s);if(rt_unwinding)return 0;
 if(!(result&255u)||rd32(g_mem,s+0x39)!=club||!contract||rd32(g_mem,contract)!=id||rd32(g_mem,contract+4)!=rd32(g_mem,owner)){
  /* Never destroy a partially created contract: preserve the live person and
   * report a failed placement. Name matching prevents another person next year. */
  if(contract||rd32(g_mem,s+0x39)){if(placement_warnings++<16)fprintf(stderr,"recomp: historical intake: incomplete placement staff=%u name=%.51s %.51s requested_club=%u contract_owner=%u actual_club=%#x result=%u contract=%#x contract_staff=%u contract_club=%u; identity retained\n",id,(char*)r+32,(char*)r+84,rd32(g_mem,club),rd32(g_mem,owner),rd32(g_mem,s+0x39),result,contract,contract?rd32(g_mem,contract):UINT32_MAX,contract?rd32(g_mem,contract+4):UINT32_MAX);
   if(!intake_ledger_record(r,id))rt_fatal("cannot retain partially placed player identity");
   return 2;}goto rollback;
 }
 /* STAFF_CONTRACT expiry is Date +0x2d (0x85fa00 / 0x85e954),
  * type 2 is the fixed-term contract generated at 0x85ed7f..0x85ed95. */
 int contract_year=rd16(g_mem,DATE+2),contract_day=(int16_t)rd16(g_mem,DATE),cm,cd;
 month_day(contract_year,contract_day,&cm,&cd);
 if(cd>month_days(contract_year+2,cm))cd=month_days(contract_year+2,cm);
 date_set(contract+0x25,contract_year,contract_day);
 date_set(contract+0x2d,contract_year+2,doy(contract_year+2,cm,cd));
 memcpy(g_mem+s+0x46,g_mem+contract+0x2d,8);
 g_mem[contract+0x35]=(uint8_t)((g_mem[contract+0x35]&0xc0u)|2u);
 stats_club_record(pdata);if(rt_unwinding)return 0;
 unsigned team=age<12&&club_youth_only(club)?CLUB_ACADEMY_U6:youth_team_for_club(club,age);
 if(team==CLUB_RESERVES){uint32_t args[]={club};if(!call(0x542740u,0,1,args))team=CLUB_FIRST;if(rt_unwinding)return 0;}
 if(!club_team_move(rd32(g_mem,club),id,team,age)||!intake_ledger_record(r,id))rt_fatal("historical intake: reserved assignment failed");
 if(age>=12&&season_game_on()&&!loading&&!preparing_data&&!season_change_is_creating())intake_arrival_news(s,club,team,age,0);
 return 1;
rollback:
 memcpy(g_mem+s,old_staff,110);memcpy(g_mem+state,old_state,79);memcpy(g_mem+pdata,old_player,70);wr32(g_mem,PLAYER_N,pn);staff_cursor=id;return 0;
}
/* An intake may initialize new people only. Preserve the live values at this
 * boundary, including development since game creation, rather than restoring
 * a database or a start-of-game snapshot. Native services still run normally
 * for contracts and statistics of the appended people. */
static uint8_t *preserve_live_players(uint32_t pn,uint32_t sn)
{
 uint32_t players=rd32(g_mem,PLAYER);
 if(pn>1000000u||sn>2000000u||(pn&&(!players||pn>rt_block_size(players)/70u)))
  rt_fatal("historical intake: invalid live player count");
 uint8_t *copy=malloc((size_t)pn*70u+(size_t)sn*8u+1u);
 if(!copy)rt_fatal("historical intake: cannot preserve live player values");
 memcpy(copy,g_mem+players,(size_t)pn*70u);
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
/* Creation preallocates future identities. Main-idle catalogue recovery can
 * subsequently fill genuinely missing people without rebasing live tables. */
void historical_intake_new_game(void)
{
 if(loading||rt_unwinding||!season_game_on())return;
 int year=rd16(g_mem,DATE+2),day=(int16_t)rd16(g_mem,DATE);
 if(year<1900||year>9987||day<0||day>=365+leap(year))return;
 placement_warnings=0;
 intake_ledger_seal();
 if(!load_pack()||!count){historical_intake_progress(1000,1000);return;}
 historical_intake_progress(20,1000);
 if(rt_unwinding)return;
 if(!build_maps())rt_fatal("cannot index the new-game player database");
 historical_intake_progress(30,1000);
 if(rt_unwinding)return;
 uint32_t pn=rd32(g_mem,PLAYER_N),sn=rd32(g_mem,STAFF_N),players=rd32(g_mem,PLAYER);
 uint32_t capacity=players?rt_block_size(players)/70u:0;
 if(pn>capacity)rt_fatal("historical intake: invalid live player count");
 /* Database compaction can change the allocation. Only reserve related tables
  * for rows the current player allocation can actually hold. */
 uint32_t available=capacity-pn;
 if(available>count)available=count;
 staff_cursor=0;
 if(!stats_reserve(pn+available)||!training_reserve(pn+available)||!contracts_reserve(available))
  rt_fatal("cannot reserve the new-game player database");
 intake_preference_sort_begin(rd32(g_mem,0xb74350u),sn);
 uint8_t *live=preserve_live_players(pn,sn);unsigned active=0,pending=0,existing=0,failed=0,partial=0;
 for(unsigned pass=0;pass<2&&!rt_unwinding;pass++)for(uint32_t i=0;i<count&&!rt_unwinding;i++){
  if(!(i%512u)){historical_intake_progress(100+(uint32_t)(((uint64_t)pass*count+i)*899u/((uint64_t)count*2u)),1000);if(rt_unwinding)break;}
  const uint8_t *r=pack+i*ROW;if(gold_legend_retired_before(r,year))continue;
  int early_bd,starting_age=born_age(r,year,day,&early_bd);
  /* Active players own the reserved capacity before future birthday rows. */
  if((starting_age>=12)!=(pass==0))continue;
  if(year<2001&&starting_age<12){pending++;continue;}
  char key[416];pair_key(key,(char*)r+32,(char*)r+84);
  uint32_t alias=alias_present(r);
  if(alias){
   if(alias==UINT32_MAX){failed++;if(placement_warnings++<16)fprintf(stderr,"recomp: ambiguous existing player alias %.51s %.51s; birth/nation match multiple IDs; insertion deferred\n",r+32,r+84);}
   else{if(!intake_ledger_record(r,alias-1))rt_fatal("cannot record existing historical identity");existing++;if(placement_warnings++<16)fprintf(stderr,"recomp: existing player alias matched staff=%u name=%.51s %.51s; same birth date and nationality; no duplicate inserted\n",alias-1,r+32,r+84);}
   continue;
  }
  uint32_t named=map_get(&present,key);
  if(named){
   if(named==UINT32_MAX){failed++;continue;}
   unsigned by=rd16(g_mem,rd32(g_mem,STAFF)+(named-1)*110u+18);
   if(by<1800||by==1900||get32(r+192)){existing++;continue;} /* unresolved birthday cannot justify a duplicate */
  }
  nation_key(key,(char*)r+300);uint32_t nation=map_get(&nations,key);
  if(!nation||nation==UINT32_MAX){failed++;continue;}
  uint32_t club=initial_club(r);
  if(club==UINT32_MAX||(!free_agent(r)&&!club)){failed++;if(placement_warnings++<16)fprintf(stderr,"recomp: initial club unavailable: %.51s %.51s -> %.51s; retained for retry, not a free agent\n",r+32,r+84,r+196);continue;}
  int bd,age=born_age(r,year,day,&bd);uint8_t seed[ROW];memcpy(seed,r,ROW);
  if(age<12||!club){memset(seed+196,0,104);seed[430]='F';seed[431]='A';}
  int inserted=insert_player(seed,age<12?0:club,nation,age<12?12:age,bd);
  if(!inserted){failed++;continue;}
  if(inserted==2)partial++;
  uint32_t id;if(!intake_ledger_find(r,&id))rt_fatal("new-game player identity was not recorded");
  uint32_t person=rd32(g_mem,STAFF)+id*110u,player=rd32(g_mem,person+0x61);
  if(age<12){
   if(!intake_ledger_stage(r,id,rd32(g_mem,player),club?rd32(g_mem,club):UINT32_MAX,rd32(g_mem,nation),get16(r+188),get16(r+190)))rt_fatal("cannot save pending birthday");
   /* Native daily staff processing skips people without a nation. No roster
    * or contract exists yet; the real birth date and player row remain saved. */
   g_mem[person+0x5f]=6;wr32(g_mem,person+0x1a,0);wr16(g_mem,person+0x18,age>0?age:0);pending++;
  }else active++;
  pair_key(key,(char*)r+32,(char*)r+84);if(!map_put(&present,key,id+1))rt_fatal("cannot index the new-game player identity");
  char country[32];snprintf(country,sizeof country,"nation%u",rd32(g_mem,nation));
  if(!get32(r+192)&&!index_aliases((char*)r+32,(char*)r+84,(char*)r+136,get16(r+188),get16(r+190),country,gold_ae_nation((char*)r+300),id+1))rt_fatal("cannot index the new-game player alias");
 }
 intake_preference_sort_end();
 if(rt_unwinding){free(live);return;}
 restore_live_players(live,pn,sn);
 historical_intake_progress(1000,1000);
 fprintf(stderr,"recomp: new-game player files: %u active, %u pending twelfth birthday, %u existing excluded, %u unresolved, %u retained partial placements; career roster sealed\n",active,pending,existing,failed,partial);
 if(!rt_unwinding)rt_attribute_audit("after-new-game-player-files");
}
static int activate_pending(uint32_t i,int year,int today)
{
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N);
  uint32_t id,pid,cid,nid;unsigned born,day;if(!intake_ledger_pending(i,&id,&pid,&cid,&nid,&born,&day))return 0;
  int m,d;month_day(born,(int)day,&m,&d);if(d>month_days(year,m))d=month_days(year,m);
  int age=year-(int)born-(today<doy(year,m,d));if(age<12)return 0;
  if(id>=sn||pid>=pn)rt_fatal("saved birthday IDs are outside the career tables");
  uint32_t person=staff+id*110u,pdata=players+pid*70u;
  if(rd32(g_mem,person)!=id||rd32(g_mem,pdata)!=pid||rd32(g_mem,person+0x61)!=pdata)rt_fatal("saved birthday identity no longer matches the career");
  if(g_mem[person+0x5f]!=6){intake_ledger_activate(i);return 0;} /* already active: never overwrite club/contract */
  uint32_t nat=rd32(g_mem,0xae23a8u),nn=rd32(g_mem,0xae2350u),club=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu);
  if(nid>=nn)rt_fatal("saved birthday nationality is outside the career");
  g_mem[person+0x5f]=2;wr32(g_mem,person+0x1a,nat+nid*290u);wr16(g_mem,person+0x18,age);
  if(cid!=UINT32_MAX&&cid<nc){
   club+=cid*581u;uint32_t args[]={person,club};uint32_t result=call(0x7a6f10u,rd32(g_mem,REGEN),2,args);if(rt_unwinding)return 0;
   uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&person);if(rt_unwinding)return 0;
   if((result&255u)&&rd32(g_mem,person+0x39)==club&&contract){
    int cm,cd;month_day(year,today,&cm,&cd);if(cd>month_days(year+2,cm))cd=month_days(year+2,cm);
    date_set(contract+0x25,year,today);date_set(contract+0x2d,year+2,doy(year+2,cm,cd));memcpy(g_mem+person+0x46,g_mem+contract+0x2d,8);
    g_mem[contract+0x35]=(uint8_t)((g_mem[contract+0x35]&0xc0u)|2u);
    stats_club_record(pdata);if(rt_unwinding)return 0;
    unsigned team=youth_team_for_club(club,age);if(team==CLUB_RESERVES){uint32_t reserve[]={club};if(!call(0x542740u,0,1,reserve))team=CLUB_FIRST;if(rt_unwinding)return 0;}
    if(!club_team_move(cid,id,team,age))rt_fatal("cannot activate the saved youth squad assignment");
    if(season_game_on()&&!loading&&!preparing_data&&!season_change_is_creating())intake_arrival_news(person,club,team,age,age==12);
   }else fprintf(stderr,"recomp: birthday player %u visible; requested club assignment incomplete\n",id);
  }
  intake_ledger_activate(i);
  if(rd32(g_mem,PLAYER_N)!=pn||rd32(g_mem,STAFF_N)!=sn)rt_fatal("birthday activation unexpectedly changed table counts");
  fprintf(stderr,"recomp: twelfth-birthday activation: staff=%u player=%u date=%d/%d; IDs unchanged\n",id,pid,year,today+1);
 return 1;
}
void historical_intake_day(void)
{
 if(loading||rt_unwinding||!season_game_on())return;
 int year=rd16(g_mem,DATE+2),today=(int16_t)rd16(g_mem,DATE);
 if(year<1900||year>9987||today<0||today>=365+leap(year)||(year==last_year&&today==last_day))return;
 last_year=year;last_day=today;recovery_request();
 for(uint32_t i=0;i<intake_ledger_count()&&!rt_unwinding;i++)activate_pending(i,year,today);
}
/* The saved pending ledger is checked first, after return to main idle.
 * Catalogue recovery then runs in separate slices, outside the load stack.
 * At most one native activation/insertion per poll; no ID replacement. */
void historical_intake_reconcile_poll(uint32_t ret)
{
 extern const uint32_t rt_site_main_poll;
 if(ret!=rt_site_main_poll||loading||processing_depth||rt_unwinding||!season_game_on()||season_change_is_creating())return;
 if(!reconcile_active){recovery_poll();return;}
 if(reconcile_wait){reconcile_wait--;return;}
 int year=rd16(g_mem,DATE+2),today=(int16_t)rd16(g_mem,DATE);
 if(year<1900||year>9987||today<0||today>=365+leap(year))return;
 uint64_t start=host_unix_time_us();unsigned visited=0;
 while(reconcile_cursor<intake_ledger_count()&&visited<8192&&!rt_unwinding){
  int added=activate_pending(reconcile_cursor,year,today);if(rt_unwinding)return;
  reconcile_cursor++;visited++;reconcile_added+=added;
  if(added||(!(visited%64)&&host_unix_time_us()-start>=1500))break;
 }
 if(reconcile_cursor>=intake_ledger_count()){
  fprintf(stderr,"recomp: after-load intake check: %u saved identities checked, %u pending players activated; scheduling catalogue recovery\n",reconcile_cursor,reconcile_added);reconcile_active=0;
 }
}

void historical_intake_loaded(void)
{
 /* Native loading is finished. Schedule catalogue recovery on main idle only. */
 free(contract_owners);contract_owners=NULL;contract_owner_count=0;
 last_year=0;last_day=-1;
 reconcile_active=0;
 deferred_year=deferred_days=0;
 stats_repair_loaded();if(rt_unwinding)return;
 if(!training_reserve(rd32(g_mem,PLAYER_N)))rt_fatal("cannot extend loaded training references");
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),base=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu);unsigned repaired=0;
 for(uint32_t i=0;i<sn;i++){
  uint32_t person=staff+i*110u,club=rd32(g_mem,person+0x39);unsigned old;
  if(g_mem[person+0x5f]!=2||!base||club<base||(club-base)%581u||(club-base)/581u>=nc)continue;
  if(player_academy_locked(person)){if(!player_sync_locked_team(club,person))rt_fatal("cannot retain transferred academy squad");continue;}
  if(!club_team_assigned(rd32(g_mem,club),i,&old)||old<CLUB_U20)continue;
  int age=(int16_t)rd16(g_mem,person+0x18);unsigned team=youth_team_for_club(club,age);if(team>=CLUB_U20)continue;
  if(team==CLUB_RESERVES){uint32_t reserve[]={club};if(!call(0x542740u,0,1,reserve))team=CLUB_FIRST;if(rt_unwinding)return;}
  if(!club_team_move(rd32(g_mem,club),i,team,age))rt_fatal("cannot repair unavailable youth squad");repaired++;
 }
 if(repaired)fprintf(stderr,"recomp: moved %u unavailable youth assignments to visible senior/reserve squads; player IDs unchanged\n",repaired);
 rt_attribute_audit("after-load");
 if(!rt_unwinding){recovery_request();reconcile_cursor=reconcile_added=0;reconcile_wait=2;reconcile_active=1;}
}

#include "historical_recovery.inc"
#include "academy_runtime.inc"

int historical_intake_prebuild(const char *dir,char *report,unsigned room)
{
 if(!load_pack()){snprintf(report,room,"Nessun catalogo importato da preparare. Importa gli ZIP prima.");return 0;}
 if(!count){snprintf(report,room,"Database preparato: 0 giocatori idonei dopo la verifica delle nascite e delle identita storiche.");return 1;}
 HistoricalNameRequest *r=calloc(count,sizeof *r);
 if(!r){snprintf(report,room,"Memoria insufficiente per la preparazione.");return 0;}
 for(uint32_t i=0;i<count;i++){uint8_t *p=pack+i*ROW;r[i]=(HistoricalNameRequest){(char *)p+32,(char *)p+84,(char *)p+136};}
 char error[256];int n=historical_names_prebuild(dir,r,count,error,sizeof error);free(r);
 if(n<0){snprintf(report,room,"Preparazione non completata: %s",error);return 0;}
 snprintf(report,room,"Database preparato: %u giocatori controllati, %d nomi aggiunti.\n%s\nI dati preparati saranno riusati quando corrispondono al database caricato.",count,n,
          historical_names_cache_hit()?"Copia preparata gia valida.":"Copia preparata salvata su disco.");return 1;
}
