/* Explicit, native import of the original database tables. Only this command
 * opens archives. The normal game reads its checked BOSINPK1 result.
 * Table offsets and date interpretation follow tools/intake/catalog.py. */
#include "player_import.h"
#include "historical_attributes.h"
#include "historical_person_fixes.h"
#include "seasons_zip.h"
#include "seasons_db.h"
#include "season_dates.h"
#include "player_import_sources.h"
#include "../host.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#define MAX_PLAYERS PLAYER_IMPORT_MAX_PLAYERS
#define MAX_IDENTITIES 2000000u
#define MAX_FILE (256u*1024u*1024u)
#define MAX_DATABASE (512u*1024u*1024u)
#define ROW 432u
#define CROW 448u
#define DOB_CONFLICT 1u
#define HOMONYM 2u
#define CLUB_CONFLICT 4u
#define CAREER 8u
#define INCOMPLETE 16u
#define NATIONALITY_CONFLICT 32u
#define FREE_AGENT 64u
#define REVIEW (DOB_CONFLICT|HOMONYM|CLUB_CONFLICT|INCOMPLETE|NATIONALITY_CONFLICT)
typedef struct { uint8_t b[CROW]; } Person;
/* Fixed byte arrays make generation files independent of host ABI/endian. */
typedef struct { uint8_t digest[32], filename[1024], time[8]; } ImportSource;
typedef struct {
 uint8_t key[32], source[32], database[260], id[4], reason[48], state[4], recoverable[4];
 uint8_t detail[256], source_values[160];
 Person original, corrected;
} ImportIssue;
typedef struct { Person *p; uint32_t n,cap; uint8_t *sources; uint32_t ns; int old_policy; ImportSource *meta; ImportIssue *issues; uint32_t ni, issue_cap; Person *legends; uint32_t nlegends, legends_cap, legends_omitted; } Catalog;
typedef struct { uint8_t *p; size_t n; } Data;
typedef struct { uint32_t n,off,size; int present; } Table;
typedef struct {int32_t id;uint32_t row;} DatabaseId;
typedef struct { Data files[8]; Table t[22]; DatabaseId *ids[2]; } Database;
static const char *const file_names[]={"index.dat","staff.dat","club.dat","nation.dat",
 "first_names.dat","second_names.dat","common_names.dat","staff_history.dat"};
static const int file_for_table[22]={2,-1,-1,-1,3,-1,1,-1,-1,-1,1,-1,-1,4,5,6,-1,7,-1,-1,-1,-1};
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned u16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static int32_t i32(const uint8_t *p){return (int32_t)u32(p);}
static void put32(uint8_t *p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void put16(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void message(char *out,size_t room,const char *fmt,...){if(!out||!room)return;va_list a;va_start(a,fmt);vsnprintf(out,room,fmt,a);va_end(a);}
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int mdays(int y,int m){static const int ds[]={31,28,31,30,31,30,31,31,30,31,30,31};return ds[m-1]+(m==2&&leap(y));}
static void hex_digest(SeasonsSha *sha,uint8_t *out){char h[65];seasons_sha_hex(sha,h);for(int i=0;i<32;i++){char x[3]={h[2*i],h[2*i+1],0};out[i]=(uint8_t)strtoul(x,NULL,16);}}
static int folder(char *out,size_t room)
{
 const char *override=getenv("RECOMP_PLAYER_IMPORT_DIR");
 if(override&&*override)return snprintf(out,room,"%s",override)>0&&strlen(override)<room;
 char base[1400];if(!host_user_dir(base,sizeof base))return 0;
 return (size_t)snprintf(out,room,"%s/PlayerImports",base)<room;
}
static int mkdirs(const char *dir)
{
 char path[1600];if(strlen(dir)>=sizeof path)return 0;strcpy(path,dir);
 for(char *p=path+1;*p;p++)if(*p=='/'||*p=='\\'){
  if(p==path+2&&path[1]==':')continue;
  char c=*p;*p=0;
  if(host_mkdir(path)&&errno!=EEXIST){*p=c;return 0;}*p=c;
 }
 return !host_mkdir(path)||errno==EEXIST;
}
/* Manifest is the sole commit point for two immutable generation files. */
static int current(const char *dir,char token[17])
{
 char path[1800];snprintf(path,sizeof path,"%s/current",dir);FILE *f=host_fopen(path,"rb");
 if(!f)return errno==ENOENT?0:-1;
 char line[20];size_t n=fread(line,1,sizeof line,f);int bad=ferror(f);fclose(f);
 if(bad||n!=17||line[16]!='\n')return -1;
 for(int i=0;i<16;i++)if(!((line[i]>='0'&&line[i]<='9')||(line[i]>='a'&&line[i]<='f')))return -1;
 memcpy(token,line,16);token[16]=0;return 1;
}
static int bundled_path(char *out,size_t room,const char *relative)
{
 char exe[1600];if(getenv("RECOMP_PLAYER_IMPORT_DIR")||!host_program_path(exe,sizeof exe))return 0;
 char *slash=strrchr(exe,'/');if(!slash)slash=strrchr(exe,'\\');if(!slash)return 0;
 int helper=!strcasecmp(slash+1,"add from downloaded database.exe");*slash=0;
 return (size_t)snprintf(out,room,"%s/%s%s",exe,helper?"":"game/",relative)<room;
}
static int bundled_folder(char *out,size_t room){return bundled_path(out,room,"PlayerData/PlayerImports");}
static int historical_bundled_folder(char *out,size_t room){return bundled_path(out,room,"HistoricalImports");}
static int scouting_bundled_folder(char *out,size_t room){return bundled_path(out,room,"ScoutingImports");}
static int early_bundled_folder(char *out,size_t room){return bundled_path(out,room,"EarlyFootballImports");}
const char *player_import_historical_pack_path(void)
{
 static char path[1800];char bundle[1600],token[17];
 if(!historical_bundled_folder(bundle,sizeof bundle)||current(bundle,token)!=1)return NULL;
 if((size_t)snprintf(path,sizeof path,"%s/players-%s.bin",bundle,token)>=sizeof path)return NULL;return path;
}
const char *player_import_pack_path(void)
{
 static char path[1800];char dir[1600],token[17];
 if(!folder(dir,sizeof dir))return NULL;
 if(current(dir,token)!=1&&(!bundled_folder(dir,sizeof dir)||current(dir,token)!=1))return NULL;
 if((size_t)snprintf(path,sizeof path,"%s/players-%s.bin",dir,token)>=sizeof path)return NULL;
 return path;
}
static void catalog_free(Catalog *c){free(c->p);free(c->sources);free(c->meta);free(c->issues);free(c->legends);memset(c,0,sizeof *c);}
static int grow(Catalog *c,uint32_t count)
{
 /* One new snapshot can overlap every existing identity. Leave merge room,
  * applying the supported identity limit after deduplication. */
 if(count>MAX_IDENTITIES*2u)return 0;
 if(count<=c->cap)return 1;
 uint32_t n=c->cap?c->cap:4096;while(n<count)n=n>MAX_IDENTITIES?MAX_IDENTITIES*2u:n*2;
 Person *p=realloc(c->p,(size_t)n*sizeof *p);if(!p)return 0;c->p=p;c->cap=n;return 1;
}
static int person_cmp(const void *a,const void *b){return memcmp(a,b,32);}
static int load_catalog_token(const char *dir,const char *token,Catalog *c)
{
 char path[1800];
 snprintf(path,sizeof path,"%s/catalog-%s.dat",dir,token);FILE *f=host_fopen(path,"rb");if(!f)return 0;
 uint8_t h[32];int ok=0;if(fread(h,1,32,f)!=32||memcmp(h,"GLDIMP01",8)||u32(h+8)<1||u32(h+8)>5||u32(h+20)!=CROW)goto done;
 uint32_t n=u32(h+12),ns=u32(h+16),version=u32(h+8),raw=u32(h+28),crc=0;
 if(n>MAX_IDENTITIES||ns>10000||raw>MAX_IDENTITIES*4u||!grow(c,n))goto done;
 c->sources=malloc((size_t)ns*32+1);c->meta=calloc(ns?ns:1,sizeof *c->meta);if(!c->sources||!c->meta)goto done;
 if(fread(c->sources,32,ns,f)!=ns||(n&&fread(c->p,CROW,n,f)!=n))goto done;
 crc=seasons_crc32(0,c->sources,(size_t)ns*32);crc=seasons_crc32(crc,c->p,(size_t)n*CROW);
 if(version>=3){
  if(fread(c->meta,sizeof *c->meta,ns,f)!=ns)goto done;
  crc=seasons_crc32(crc,c->meta,(size_t)ns*sizeof *c->meta);
  for(uint32_t i=0;i<ns;i++)if(!memchr(c->meta[i].filename,0,1024))goto done;
  /* Stream old multi-GB audit: accepted profiles are already consolidated in
   * c->p. Keep only unresolved errors and deliberate correction/deletion rows. */
  ImportIssue block[128];uint64_t tick=host_unix_time_us();
  for(uint32_t i=0;i<raw;){
   uint32_t batch=raw-i<128?raw-i:128;if(fread(block,sizeof *block,batch,f)!=batch)goto done;
   crc=seasons_crc32(crc,block,(size_t)batch*sizeof *block);
   for(uint32_t j=0;j<batch;j++){
    ImportIssue *v=block+j;unsigned state=u32(v->state);
    if(!memchr(v->database,0,260)||!memchr(v->reason,0,48)||!memchr(v->detail,0,256)||!memchr(v->source_values,0,160)||state>4)goto done;
    if(state==3||(state==2&&(!strcmp((char *)v->reason,"BIRTH_DATE_INVALID")||!strcmp((char *)v->reason,"BIRTH_DATE_MISSING"))))continue;
    if(c->ni==c->issue_cap){uint32_t capacity=c->issue_cap?c->issue_cap*2:4096;ImportIssue *next=realloc(c->issues,(size_t)capacity*sizeof *next);if(!next)goto done;c->issues=next;c->issue_cap=capacity;}
    c->issues[c->ni++]=*v;
   }
   i+=batch;uint64_t now=host_unix_time_us();if(i==raw||now-tick>=2000000){fprintf(stderr,"recomp: consolidamento storico letto: %u/%u; errori/correzioni conservati %u\n",i,raw,c->ni);tick=now;}
  }
 }else for(uint32_t i=0;i<ns;i++){memcpy(c->meta[i].digest,c->sources+32*i,32);strcpy((char *)c->meta[i].filename,"ZIP precedente: riseleziona per dettagli");}
 if(fgetc(f)!=EOF||crc!=u32(h+24))goto done;
 for(uint32_t i=0;i<n;i++)if((i&&person_cmp(c->p+i-1,c->p+i)>=0)||u32(c->p[i].b+444)>127)goto done;
 c->n=n;c->old_policy=version<3;c->ns=c->old_policy?0:ns;ok=1;
done:fclose(f);if(!ok)catalog_free(c);return ok;
}
static int load_catalog(const char *dir,Catalog *c)
{
 char token[17],bundled[1600];int found=current(dir,token);
 if(found==0&&bundled_folder(bundled,sizeof bundled)&&current(bundled,token)==1){dir=bundled;found=1;}
 return found<=0?found==0:load_catalog_token(dir,token,c);
}
static int flush_close(FILE *f){int ok=!fflush(f)&&!host_sync(f);if(fclose(f))ok=0;return ok;}
/* Checked only from the explicit import command. A deleted or damaged derived
 * pack can be rebuilt from the catalogue without rescanning an imported ZIP. */
static int valid_pack(const Catalog *c)
{
 const char *path=player_import_pack_path();if(!path)return 0;FILE *f=host_fopen(path,"rb");if(!f)return 0;
 uint32_t ready=0,expected=0;
 for(uint32_t i=0;i<c->n;i++)if(!(u32(c->p[i].b+444)&REVIEW)){++ready;expected=seasons_crc32(expected,c->p[i].b,ROW);}
 uint8_t h[24];int ok=0;
 if(fread(h,1,24,f)!=24||memcmp(h,"BOSINPK1",8)||u32(h+8)!=1||u32(h+12)!=ready||u32(h+16)!=ROW||u32(h+20)!=expected)goto done;
 uint8_t block[65536];uint64_t bytes=0;uint32_t crc=0;size_t n;
 while((n=fread(block,1,sizeof block,f))){bytes+=n;crc=seasons_crc32(crc,block,n);if(bytes>(uint64_t)ready*ROW)goto done;}
 ok=!ferror(f)&&bytes==(uint64_t)ready*ROW&&crc==expected;
done:fclose(f);return ok;
}
static uint64_t prune_generations(const char *dir,const char *now,const char *previous,unsigned *failed)
{
 HostDir *d=host_opendir(dir);if(!d)return 0;const char *name;uint64_t freed=0;
 while((name=host_readdir(d))){
  if(strlen(name)!=28)continue;
  if(!((!strncmp(name,"catalog-",8)&&!strcmp(name+24,".dat"))||(!strncmp(name,"players-",8)&&!strcmp(name+24,".bin"))))continue;
  int valid=1;for(int i=8;i<24;i++)if(!((name[i]>='0'&&name[i]<='9')||(name[i]>='a'&&name[i]<='f')))valid=0;
  if(!valid||!strncmp(name+8,now,16)||(previous&&*previous&&!strncmp(name+8,previous,16)))continue;
  char path[1800];if((size_t)snprintf(path,sizeof path,"%s/%s",dir,name)>=sizeof path)continue;
  HostStat st;if(!host_stat(path,&st)&&!st.is_dir){if(!host_unlink(path))freed+=st.size;else if(failed)(*failed)++;}
 }host_closedir(d);return freed;
}
static int consolidate_catalog(Catalog *c);
static char save_error[2200];
static void save_failure(const char *stage,const char *path)
{
 int code=errno;
#ifdef _WIN32
 unsigned long windows=GetLastError();
 snprintf(save_error,sizeof save_error,"%s: %s (errno %d; Windows %lu). Percorso: %s",stage,code?strerror(code):"errore di scrittura",code,windows,path);
#else
 snprintf(save_error,sizeof save_error,"%s: %s (errno %d). Percorso: %s",stage,code?strerror(code):"errore di scrittura",code,path);
#endif
 fprintf(stderr,"recomp: player import save failed: %s\n",save_error);
}
static int replace_manifest(const char *from,const char *to)
{
#ifdef _WIN32
 /* Antivirus and readers can briefly deny replacement even in a writable
  * directory. Retry only transient sharing/locking failures, never delete it. */
 for(unsigned attempt=0;attempt<6;attempt++){
  if(!host_replace(from,to))return 0;
  DWORD error=GetLastError();
  if(attempt==5||(error!=ERROR_SHARING_VIOLATION&&error!=ERROR_LOCK_VIOLATION&&error!=ERROR_ACCESS_DENIED))return -1;
  Sleep(50);
 }
 return -1;
#else
 return host_replace(from,to);
#endif
}
/* Bound each CRT write: a multi-GB fwrite can stall in Windows CRT/NTFS
 * compression with no observable progress. Keep the on-disk format identical. */
typedef struct {uint64_t done,total,last;const char *label;} WriteProgress;
static int write_blocks(FILE *f,const void *data,size_t bytes,WriteProgress *progress)
{
 const uint8_t *p=data;
 while(bytes){
  size_t n=bytes>1024u*1024u?1024u*1024u:bytes;
  if(fwrite(p,1,n,f)!=n)return 0;
  p+=n;bytes-=n;progress->done+=n;
  uint64_t now=host_unix_time_us();
  if(progress->done==progress->total||now-progress->last>=2000000u){
   fprintf(stderr,"recomp: player import: %s: %.1f / %.1f MiB (%.0f%%)\n",progress->label,
    (double)progress->done/1048576.0,(double)progress->total/1048576.0,
    progress->total?100.0*(double)progress->done/(double)progress->total:100.0);
   progress->last=now;
  }
 }
 return 1;
}
#include "player_import_squads.inc"
static int write_catalog_generation(const char *dir,Catalog *c,uint32_t *ready)
{
 save_error[0]=0;*ready=0;
 uint32_t available=0;for(uint32_t i=0;i<c->n;i++)if(!(u32(c->p[i].b+444)&REVIEW))available++;
 if(available>MAX_PLAYERS){snprintf(save_error,sizeof save_error,"Il catalogo contiene %u giocatori disponibili, oltre il limite supportato di %u. Nessun giocatore e stato scartato.",available,MAX_PLAYERS);return 0;}
 char token[17],previous[17]={0},path[1800],cat[1800],pack[1800],temp[1800],target[1800];current(dir,previous);
 static uint64_t serial;uint64_t generation=host_unix_time_us()+(++serial);
 snprintf(token,sizeof token,"%016llx",(unsigned long long)generation);
 snprintf(cat,sizeof cat,"%s/catalog-%s.dat",dir,token);snprintf(pack,sizeof pack,"%s/players-%s.bin",dir,token);
 const char *stage="Creazione catalogo",*failed_path=cat;
 uint8_t h[32]={0};memcpy(h,"GLDIMP01",8);put32(h+8,5);put32(h+28,c->ni);put32(h+12,c->n);put32(h+16,c->ns);put32(h+20,CROW);
 fprintf(stderr,"recomp: player import: calcolo CRC catalogo (%u persone, %u record fonte)\n",c->n,c->ni);
 uint32_t crc=seasons_crc32(0,c->sources,(size_t)c->ns*32);crc=seasons_crc32(crc,c->p,(size_t)c->n*CROW);crc=seasons_crc32(crc,c->meta,(size_t)c->ns*sizeof *c->meta);crc=seasons_crc32(crc,c->issues,(size_t)c->ni*sizeof *c->issues);put32(h+24,crc);
 FILE *f=host_fopen(cat,"wb");if(!f){save_failure(stage,failed_path);return 0;}
 /* Compression is an explicit Riduci spazio action after preparation. */
 stage="Scrittura catalogo (verifica spazio libero e permessi)";
 WriteProgress progress={0,32u+(uint64_t)c->ns*32u+(uint64_t)c->n*CROW+(uint64_t)c->ns*sizeof *c->meta+(uint64_t)c->ni*sizeof *c->issues,host_unix_time_us(),"scrittura catalogo"};
 fprintf(stderr,"recomp: player import: scrittura catalogo: 0 / %.1f MiB; %s\n",(double)progress.total/1048576.0,cat);
 int ok=write_blocks(f,h,32,&progress)&&write_blocks(f,c->sources,(size_t)c->ns*32,&progress)
  &&write_blocks(f,c->p,(size_t)c->n*CROW,&progress)&&write_blocks(f,c->meta,(size_t)c->ns*sizeof *c->meta,&progress)
  &&write_blocks(f,c->issues,(size_t)c->ni*sizeof *c->issues,&progress);
 if(ok)fprintf(stderr,"recomp: player import: sincronizzazione catalogo su disco\n");
 if(!flush_close(f)||!ok)goto fail;
 fprintf(stderr,"recomp: player import: catalogo scritto e sincronizzato\n");
 fprintf(stderr,"recomp: player import: scrittura pacchetto giocatori\n");
 stage="Creazione pack giocatori";failed_path=pack;
 f=host_fopen(pack,"wb");if(!f)goto fail;memset(h,0,sizeof h);ok=fwrite(h,1,24,f)==24;crc=0;
 stage="Scrittura pack giocatori (verifica spazio libero e permessi)";
 for(uint32_t i=0;i<c->n&&ok;i++)if(!(u32(c->p[i].b+444)&REVIEW)){
  ok=fwrite(c->p[i].b,1,ROW,f)==ROW;crc=seasons_crc32(crc,c->p[i].b,ROW);++*ready;
 }
 memcpy(h,"BOSINPK1",8);put32(h+8,1);put32(h+12,*ready);put32(h+16,ROW);put32(h+20,crc);
 if(fseek(f,0,SEEK_SET)||fwrite(h,1,24,f)!=24)ok=0;
 if(!flush_close(f)||!ok)goto fail;
 snprintf(temp,sizeof temp,"%s/current.tmp",dir);snprintf(target,sizeof target,"%s/current",dir);
 stage="Creazione indice temporaneo";failed_path=temp;
 f=host_fopen(temp,"wb");if(!f)goto fail;ok=fprintf(f,"%s\n",token)==17;
 stage="Scrittura indice temporaneo";
 if(!flush_close(f)||!ok)goto fail_temp;
 stage="Conferma atomica indice (file bloccato o permessi insufficienti)";failed_path=target;
 if(replace_manifest(temp,target))goto fail_temp;
 prune_generations(dir,token,previous,NULL);return 1;
fail_temp:save_failure(stage,failed_path);host_unlink(temp);goto cleanup;
fail:save_failure(stage,failed_path);
cleanup:snprintf(path,sizeof path,"%s",cat);host_unlink(path);host_unlink(pack);return 0;
}
static int save_catalog_internal(const char *dir,Catalog *c,uint32_t *ready,int consolidate)
{
 if(normalize_catalog_clubs(c)==UINT32_MAX){snprintf(save_error,sizeof save_error,"Memoria insufficiente per correggere i club");return 0;}
 if(consolidate&&!consolidate_catalog(c)){snprintf(save_error,sizeof save_error,"Memoria insufficiente per consolidare il pacchetto");return 0;}
 return write_catalog_generation(dir,c,ready);
}
static int save_catalog(const char *dir,Catalog *c,uint32_t *ready)
{return save_catalog_internal(dir,c,ready,1);}
static void db_free(Database *d){for(int i=0;i<8;i++)free(d->files[i].p);for(int i=0;i<2;i++)free(d->ids[i]);memset(d,0,sizeof *d);}
static const uint8_t *row(const Database *d,int table,int32_t id)
{
 if(table<0||table>=22||!d->t[table].present||id<0||(uint32_t)id>=d->t[table].n)return NULL;
 const Table *t=d->t+table;return d->files[file_for_table[table]].p+t->off+(size_t)(uint32_t)id*t->size;
}
static int database_id_cmp(const void *a,const void *b)
{int32_t x=((const DatabaseId*)a)->id,y=((const DatabaseId*)b)->id;return x<y?-1:x>y;}
static int db_tables(Database *d)
{
 if(d->files[0].n<8+22*67)return 0;
 for(int i=0;i<22;i++){
  const uint8_t *p=d->files[0].p+8+i*67;int32_t tab=i32(p+51),n=i32(p+55),off=i32(p+59),fmt=i32(p+63);
  if(tab<0||tab>=22||file_for_table[tab]<0)continue;
  if(d->t[tab].present||n<0||off<0||(fmt!=1&&fmt!=2))return 0;
  unsigned size=tab==0?581:tab==4?290:tab==6?(fmt==1?157:110):tab==10?70:tab==17?17:60;
  const Data *file=d->files+file_for_table[tab];if(!file->p&&(tab==15||tab==17))continue;
  if(!file->p||(uint64_t)(uint32_t)off+(uint64_t)(uint32_t)n*size>file->n)return 0;
  d->t[tab]=(Table){(uint32_t)n,(uint32_t)off,size,1};
 }
 const int need[]={0,4,6,10,13,14};for(unsigned i=0;i<sizeof need/sizeof *need;i++)if(!d->t[need[i]].present)return 0;
 /* Club/nation IDs are references, not physical row offsets. Some updates
  * reorder these records; duplicated IDs are ambiguous and must be rejected. */
 for(unsigned k=0;k<2;k++){
  unsigned table=k?4:0;uint32_t n=d->t[table].n;
  d->ids[k]=malloc((size_t)(n?n:1)*sizeof *d->ids[k]);if(!d->ids[k])return 0;
  for(uint32_t i=0;i<n;i++)d->ids[k][i]=(DatabaseId){i32(row(d,(int)table,(int32_t)i)),i};
  qsort(d->ids[k],n,sizeof *d->ids[k],database_id_cmp);
 }
 return 1;
}
static void text(uint8_t *out,const uint8_t *in,size_t maximum)
{
 size_t n=0;while(n<maximum&&in[n])n++;while(n&&(in[n-1]<=32||in[n-1]==160))--n;
 size_t start=0;while(start<n&&(in[start]<=32||in[start]==160))++start;
 memset(out,0,52);memcpy(out,in+start,n-start);
}
static int name(const Database *d,int table,int32_t id,uint8_t *out,int optional)
{
 if(optional&&id==-1){memset(out,0,52);return 1;}const uint8_t *p=row(d,table,id);
 if(!p||!memchr(p,0,51))return 0;
 text(out,p,50);return optional||out[0];
}
/* CP1252 casefold + NFKD for the source format. Non-decomposing letters keep
 * their Unicode spelling, making identities identical to the Python catalogue. */
static size_t normalized(char *out,const uint8_t *in)
{
 size_t n=0;for(const uint8_t *p=in;*p;p++){
  unsigned c=*p;if(c>='A'&&c<='Z')c+=32;
  if((c>=192&&c<=197)||(c>=224&&c<=229))c='a';else if(c==199||c==231)c='c';
  else if((c>=200&&c<=203)||(c>=232&&c<=235))c='e';else if((c>=204&&c<=207)||(c>=236&&c<=239))c='i';
  else if(c==209||c==241)c='n';else if((c>=210&&c<=214)||(c>=242&&c<=246))c='o';
  else if((c>=217&&c<=220)||(c>=249&&c<=252))c='u';else if(c==221||c==253||c==255||c==159)c='y';
  else if(c==138||c==154)c='s';else if(c==142||c==158)c='z';else if(c==223){out[n++]='s';c='s';}
  else if(c==198)c=230;else if(c==208)c=240;else if(c==216)c=248;else if(c==222)c=254;
  else if(c==140||c==156)c=0x153;else if(c==170)c='a';else if(c==186)c='o';else if(c==178)c='2';else if(c==179)c='3';else if(c==185)c='1';
  else if(c==131)c=0x192;else if(c==181)c=0x3bc;
  if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out[n++]=(char)c;
  else if(c==230||c==240||c==248||c==254||c==0x153||c==0x192||c==0x3bc){out[n++]=(char)(0xc0|(c>>6));out[n++]=(char)(0x80|(c&63));}
 }out[n]=0;return n;
}
static int same_text(const uint8_t *a,const uint8_t *b){char x[208],y[208];normalized(x,a);normalized(y,b);return !strcmp(x,y);}
static int name_identity(const Person *p,uint8_t out[32])
{
 char key[416];size_t n=normalized(key,p->b+32);key[n++]='|';size_t last=normalized(key+n,p->b+84);if(!last)return 0;
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,"historical-player-v1",21);seasons_sha_update(&sha,key,n+last);hex_digest(&sha,out);return 1;
}
static int qualified_identity(const Person *p,uint8_t out[32])
{
 uint8_t legacy[32];if(!name_identity(p,legacy)||u16(p->b+188)<1800||u32(p->b+192)||!p->b[300])return 0;
 char nation[208];normalized(nation,p->b+300);SeasonsSha sha;seasons_sha_init(&sha);
 const char *domain=p->b[32]?"historical-person-dob-v1":"historical-mononym-v1";
 seasons_sha_update(&sha,domain,strlen(domain)+1);seasons_sha_update(&sha,legacy,32);
 seasons_sha_update(&sha,p->b+188,4);seasons_sha_update(&sha,nation,strlen(nation)+1);hex_digest(&sha,out);return 1;
}
static int identity(Person *p)
{
 if(gold_messi_record(p->b)){memcpy(p->b,gold_messi_identity,32);return 1;}
 Person canonical=*p;
 if(gold_pato_record(p->b)){memset(canonical.b+32,0,104);strcpy((char*)canonical.b+32,"Alexandre");strcpy((char*)canonical.b+84,"Rodrigues da Silva");return name_identity(&canonical,p->b);}
 if(gold_lamine_record(p->b)){memset(canonical.b+32,0,104);strcpy((char*)canonical.b+32,"Lamine");strcpy((char*)canonical.b+84,"Yamal");return name_identity(&canonical,p->b);}
 uint8_t legacy[32];if(!name_identity(p,legacy))return 0;
 /* Preserve existing keys. A newly recovered nickname alone must not collide
  * with an unrelated player with the same nickname and a different birthday. */
 uint8_t qualified[32];int precise=qualified_identity(p,qualified);
 if(precise&&((!p->b[32]&&memcmp(p->b,legacy,32))||!memcmp(p->b,qualified,32)))memcpy(p->b,qualified,32);
 else memcpy(p->b,legacy,32);
 return 1;
}
static int corrected_known_profile(Person *p)
{
 int messi=gold_messi_record(p->b),pato=gold_pato_record(p->b);
 if(!gold_historical_person_fix(p->b)&&!messi&&!pato)return 0;
 if(pato)put32(p->b+444,(u32(p->b+444)&~(FREE_AGENT|CLUB_CONFLICT))|CAREER);
 if(messi&&gold_ascii_equal((char*)p->b+196,"F.C. Barcelona")&&gold_ascii_equal((char*)p->b+248,"Spain")&&!(p->b[430]=='F'&&p->b[431]=='A'))put32(p->b+444,u32(p->b+444)&~CLUB_CONFLICT);
 return identity(p);
}
static void existing_qualified_person(const Catalog *c,uint32_t n,Person *p)
{
 if(!n)return;const Person *prior=bsearch(p,c->p,n,sizeof *p,person_cmp);
 if(prior&&!memcmp(prior->b+188,p->b+188,4)&&same_text(prior->b+300,p->b+300))return;
 Person qualified=*p;if(!qualified_identity(p,qualified.b))return;
 prior=bsearch(&qualified,c->p,n,sizeof *p,person_cmp);
 if(prior&&!(u32(prior->b+444)&REVIEW)&&!memcmp(prior->b+188,p->b+188,4)&&same_text(prior->b+300,p->b+300)){
  memcpy(p->b,qualified.b,32);put32(p->b+444,u32(p->b+444)&~HOMONYM);
 }
}
static int birth(Person *p,const uint8_t *staff,const SeasonDateShifts *shifts,int snapshot_year)
{
 int year=(int)u16(staff+18)+(int)shifts->birth,day=(int16_t)u16(staff+16),source_year=u32(staff+20)?2000:2001;
 if(year<1800||year>9987||snapshot_year-year<0||snapshot_year-year>100)return 0;
 unsigned flags=0;if(day<=0||day>=365+leap(source_year)){day=364+leap(year);flags=1;}
 else {int month=1;while(month<12&&day>=mdays(source_year,month)){day-=mdays(source_year,month);++month;}
  if(day>=mdays(year,month))day=mdays(year,month)-1;
  for(int i=1;i<month;i++)day+=mdays(year,i);
 }
 put16(p->b+188,(unsigned)year);put16(p->b+190,(unsigned)day);put32(p->b+192,flags);return 1;
}
static const SeasonKnownDb *known(const Database *d)
{
 char club[65],staff[65];SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,d->files[2].p,d->files[2].n);seasons_sha_hex(&sha,club);
 seasons_sha_init(&sha);seasons_sha_update(&sha,d->files[1].p,d->files[1].n);seasons_sha_hex(&sha,staff);
 for(int i=0;i<seasons_known_count;i++){const SeasonKnownDb *k=seasons_known_dbs+i;
  if(k->role!=SEASONS_ROLE_NOT_SEASON&&k->club_size==d->files[2].n&&k->staff_size==d->files[1].n&&!strcmp(k->club_sha256,club)&&!strcmp(k->staff_sha256,staff))return k;
 }
 for(unsigned i=0;i<sizeof player_import_sources/sizeof *player_import_sources;i++){
  const SeasonKnownDb *k=&player_import_sources[i].database;
  if(k->club_size==d->files[2].n&&k->staff_size==d->files[1].n&&!strcmp(k->club_sha256,club)&&!strcmp(k->staff_sha256,staff))return k;
 }
 return NULL;
}
static uint32_t snapshot(const SeasonKnownDb *k)
{
 if(!strcmp(k->name,"Legends and Stars"))return 20010701;
 if(!strcmp(k->name,"3.9.60"))return 20010701;
 if(!strcmp(k->name,"3.9.65"))return 20011201;
 if(!strcmp(k->name,"3.9.68"))return 20020701;
 static const char *const months[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
 char word[32];int year;if(sscanf(k->name,"%31s %d",word,&year)!=2||year<1901||year>9999)return 0;
 int month=0;for(int i=0;i<12;i++)if(!strcmp(word,months[i]))month=i+1;
 if(!strcmp(word,"Summer"))month=7;else if(!strcmp(word,"Autumn"))month=9;else if(!strcmp(word,"Spring"))month=4;else if(!strcmp(word,"Winter"))month=1;
 return month?(uint32_t)(year*10000+month*100+1):0;
}
static int kept(const SeasonDateShifts *s,uint32_t id)
{
 if(!s->kept_hex||id>=s->kept_rows)return 0;
 unsigned byte=id/8;char h[3]={s->kept_hex[byte*2],s->kept_hex[byte*2+1],0};return (int)((strtoul(h,NULL,16)>>(id%8))&1u);
}
static const uint8_t *canonical(const Database *d,int table,int32_t id)
{
 if(table==0||table==4){
  unsigned k=table==4;uint32_t n=d->t[table].n;DatabaseId key={id,0};
  const DatabaseId *p=d->ids[k]?bsearch(&key,d->ids[k],n,sizeof key,database_id_cmp):NULL;
  if(!p||id<0||(p>d->ids[k]&&p[-1].id==id)||(p+1<d->ids[k]+n&&p[1].id==id))return NULL;
  return row(d,table,(int32_t)p->row);
 }
 const uint8_t *p=row(d,table,id);return p&&i32(p)==id?p:NULL;
}
#include "club_aliases.h"
static int club(const Database *d,int32_t id,uint8_t *out,uint8_t *nation)
{
 const uint8_t *c=canonical(d,0,id);if(!c||!memchr(c+4,0,51))return 0;
 char parent[52];
 const uint8_t *country=canonical(d,4,i32(c+83));
 if(!country||!memchr(country+4,0,51))return 0;
 int subsidiary=gold_club_subsidiary_parent((const char *)c+4,(const char *)country+4,parent);
 if(subsidiary){char parent_key[52],nation_key[52];gold_club_parent_key(parent,parent_key);gold_club_parent_key((char*)country+4,nation_key);if(!strcmp(parent_key,nation_key))subsidiary=0;}
 if(subsidiary){
  const uint8_t *found=NULL;unsigned matches=0;
  for(int32_t i=0;i<d->t[0].n;i++){
   const uint8_t *p=canonical(d,0,i);if(!p||i32(p+83)!=i32(c+83))continue;
   if(!strcasecmp((const char *)p+4,parent)||(memchr(p+56,0,26)&&!strcasecmp((const char *)p+56,parent))){found=p;matches++;}
  }
  if(matches==1)c=found;
 }
 const uint8_t *n=canonical(d,4,i32(c+83));if(!n||!memchr(n+4,0,51))return 0;text(out,c+4,50);text(nation,n+4,50);
 const char *translated=gold_club_translation((const char*)out,(const char*)nation);
 if(translated){
  const char *federation=gold_club_federation((const char*)nation);
  memset(out,0,52);memcpy(out,translated,strlen(translated));
  if(federation!=(const char*)nation){memset(nation,0,52);memcpy(nation,federation,strlen(federation));}
 }
 return out[0]&&nation[0];
}
typedef struct {int32_t club;int year,ambiguous;} First;
typedef struct {uint8_t identity[32];uint32_t staff;} SourceIdentity;
static uint8_t *homonyms(const Database *d)
{
 uint32_t n=d->t[6].n,used=0;uint8_t *ambiguous=calloc(n?n:1,1);
 SourceIdentity *ids=malloc((size_t)(n?n:1)*sizeof *ids);if(!ambiguous||!ids){free(ambiguous);free(ids);return NULL;}
 for(uint32_t i=0;i<n;i++){
  const uint8_t *s=canonical(d,6,(int32_t)i);if(!s||!canonical(d,10,i32(s+(d->t[6].size==110?0x61:0x91))))continue;
  Person p;memset(&p,0,sizeof p);if(!name(d,13,i32(s+4),p.b+32,1)||!name(d,14,i32(s+8),p.b+84,0)||!identity(&p))continue;
  memcpy(ids[used].identity,p.b,32);ids[used++].staff=i;
 }
 qsort(ids,used,sizeof *ids,person_cmp);
 for(uint32_t i=1;i<used;i++)if(!memcmp(ids[i-1].identity,ids[i].identity,32))ambiguous[ids[i-1].staff]=ambiguous[ids[i].staff]=1;
 free(ids);return ambiguous;
}
static void merge_person(Person *a,const Person *b)
{
 unsigned alife=u16(a->b+430),blife=u16(b->b+430);
 if((alife&32767u)<1800||(alife&32767u)>2026)alife=0;
 if((blife&32767u)<1800||(blife&32767u)>2026)blife=0;
 unsigned life=(alife&32767u)>=(blife&32767u)?alife:blife;
 if((life&32767u)<1800||(life&32767u)>2026)life=0;
 uint8_t skills[70],personality[8];memcpy(skills,a->b+352,70);memcpy(personality,a->b+422,8);
 historical_choose_profile(skills,b->b+352);
 /* Equal-CA profiles use a stable whole-profile tie break, independent of
  * ZIP order. PA is excluded because its maximum belongs to all sources. */
 if((int16_t)u16(skills+5)==(int16_t)u16(b->b+357)&&memcmp(b->b+361,skills+9,60)>0)memcpy(skills+9,b->b+361,60);
 historical_best_personality(personality,b->b+422);
 unsigned af=u32(a->b+444),bf=u32(b->b+444),flags=(af|bf)&(DOB_CONFLICT|HOMONYM|CAREER|NATIONALITY_CONFLICT);
 if(!same_text(a->b+300,b->b+300))flags|=NATIONALITY_CONFLICT;
 int ay=(int)u16(a->b+188),by=(int)u16(b->b+188);
 if(ay&&by&&(ay!=by||(!u32(a->b+192)&&!u32(b->b+192)&&u16(a->b+190)!=u16(b->b+190))))flags|=DOB_CONFLICT;
 int usebirth=by&&(!ay||(u32(a->b+192)&&!u32(b->b+192))||(u32(a->b+192)==u32(b->b+192)&&memcmp(b->b+188,a->b+188,8)<0));
 uint8_t dob[8];memcpy(dob,usebirth?b->b+188:a->b+188,8);
 uint8_t chosenclub[104];unsigned first,clubtime;int ac=(af&CAREER)!=0,bc=(bf&CAREER)!=0;
 uint32_t arank=ac?u32(a->b+436):u32(a->b+440),brank=bc?u32(b->b+436):u32(b->b+440);
 int better=bc>ac||(ac==bc&&brank<arank),equal=ac==bc&&arank==brank;
 if(equal){flags|=(af|bf)&CLUB_CONFLICT;if(!(gold_barcelona_club(a->b)&&gold_barcelona_club(b->b))&&(!same_text(a->b+196,b->b+196)||!same_text(a->b+248,b->b+248)))flags|=CLUB_CONFLICT;
  better=u32(b->b+440)<u32(a->b+440)||(u32(b->b+440)==u32(a->b+440)&&memcmp(b->b+196,a->b+196,104)<0);
 }else flags|=(better?bf:af)&CLUB_CONFLICT;
 const Person *chosen=better?b:a;memcpy(chosenclub,chosen->b+196,104);first=u32(chosen->b+436);clubtime=u32(chosen->b+440);
 if(u32(b->b+432)<u32(a->b+432)||(u32(b->b+432)==u32(a->b+432)&&memcmp(b->b,a->b,ROW)<0))memcpy(a->b,b->b,CROW);
 memcpy(skills,a->b+352,5);skills[69]=a->b[421];
 memcpy(a->b+352,skills,70);memcpy(a->b+422,personality,8);
 memcpy(a->b+188,dob,8);memcpy(a->b+196,chosenclub,104);if(life)put16(a->b+430,life);
 if(!chosenclub[0]){flags=(flags&~CAREER)|FREE_AGENT;gold_historical_free_marker(a->b,1);}else{flags&=~FREE_AGENT;gold_historical_free_marker(a->b,0);}put32(a->b+436,first);put32(a->b+440,clubtime);put32(a->b+444,flags);
 if(!u16(a->b+188))flags|=INCOMPLETE;
 if((flags&CAREER)&&u16(a->b+188)&&first<u16(a->b+188)+5u)flags|=CLUB_CONFLICT;
 put32(a->b+444,flags);
}
static int issue_add(Catalog *c,const uint8_t *source,const char *db,uint32_t id,const char *reason,const Person *p)
{
 if(c->ni>=MAX_IDENTITIES*4u)return 0;
 if(c->ni==c->issue_cap){uint32_t cap=c->issue_cap?c->issue_cap*2:1024;if(cap>MAX_IDENTITIES*4u)cap=MAX_IDENTITIES*4u;ImportIssue *next=realloc(c->issues,(size_t)cap*sizeof *next);if(!next)return 0;c->issues=next;c->issue_cap=cap;}
 ImportIssue *v=c->issues+c->ni++;memset(v,0,sizeof *v);memcpy(v->source,source,32);
 snprintf((char *)v->database,260,"%s",db);put32(v->id,id);snprintf((char *)v->reason,48,"%s",reason);
 snprintf((char *)v->detail,256,"%s",reason);
 if(p){v->original=v->corrected=*p;put32(v->recoverable,1);}
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,source,32);seasons_sha_update(&sha,db,strlen(db));seasons_sha_update(&sha,v->id,4);hex_digest(&sha,v->key);return 1;
}
static const char *review_reason(unsigned flags)
{
 return flags&NATIONALITY_CONFLICT?"NATIONALITY_CONFLICT":flags&DOB_CONFLICT?"BIRTH_DATE_CONFLICT":flags&HOMONYM?"HOMONYM":flags&CLUB_CONFLICT?"CLUB_AMBIGUOUS":"BIRTH_DATE_MISSING";
}
static int unknown_database(Catalog *c,const Database *d,const uint8_t *source,const char *db)
{
 for(uint32_t i=0;i<d->t[6].n;i++){
  const uint8_t *st=row(d,6,(int32_t)i);int32_t pid=i32(st+(d->t[6].size==110?0x61:0x91));if(pid==-1)continue;
  Person p={0};name(d,13,i32(st+4),p.b+32,0);name(d,14,i32(st+8),p.b+84,0);
  put16(p.b+188,u16(st+18));put16(p.b+190,u16(st+16));
  const uint8_t *nat=canonical(d,4,i32(st+26));if(nat&&memchr(nat+4,0,51))text(p.b+300,nat+4,50);
  club(d,i32(st+57),p.b+196,p.b+248);
  if(!issue_add(c,source,db,i,"DATABASE_NOT_RECOGNIZED",&p))return 0;
  ImportIssue *v=c->issues+c->ni-1;put32(v->recoverable,0);
  snprintf((char *)v->source_values,160,"staff_id=%d; first_id=%d; surname_id=%d; birth_year=%u; birth_day=%d; nation_id=%d; club_id=%d; player_id=%d",i32(st),i32(st+4),i32(st+8),u16(st+18),(int16_t)u16(st+16),i32(st+26),i32(st+57),pid);
 }return 1;
}
static int add_database(Catalog *c,const Database *d,const uint8_t *source,const char *db,char *err,size_t room)
{
 const SeasonKnownDb *k=known(d);if(!k){
  if(!issue_add(c,source,db,UINT32_MAX,"DATABASE_NOT_RECOGNIZED",NULL))return 0;
  snprintf((char *)c->issues[c->ni-1].detail,256,"Struttura leggibile, firma non censita: staff %u byte/record; staff.dat %llu byte; club.dat %llu byte. Occorre verificare versione e correzione delle date, non rinominare lo ZIP.",d->t[6].size,(unsigned long long)d->files[1].n,(unsigned long long)d->files[2].n);
  return unknown_database(c,d,source,db);
 }
 const SeasonDateShifts *sh=NULL;for(int i=0;i<season_date_shifts_count;i++)if(!strcmp(season_date_shifts[i].name,k->name)){sh=season_date_shifts+i;break;}
 for(unsigned i=0;i<sizeof player_import_sources/sizeof *player_import_sources;i++)
  if(k==&player_import_sources[i].database){sh=&player_import_sources[i].dates;break;}
 uint32_t date=snapshot(k);if(!sh||!date)return unknown_database(c,d,source,db);
 fprintf(stderr,"recomp: player import: recognized %s; staff format %u bytes; birth shift %+d; career shift %+d\n",k->name,d->t[6].size,sh->birth,sh->staff_history);
 int legends=!strcmp(k->name,"Legends and Stars");
 uint32_t ns=d->t[6].n;First *first=calloc(ns?ns:1,sizeof *first);if(!first)return 0;
 uint8_t *ambiguous=homonyms(d);if(!ambiguous){free(first);return 0;}
 for(uint32_t i=0;i<ns;i++)first[i].club=-1;
 for(uint32_t i=0;i<d->t[17].n;i++){
  const uint8_t *h=row(d,17,(int32_t)i);int32_t id=i32(h+4),cid=i32(h+10);int year=u16(h+8);
  if(id<0||(uint32_t)id>=ns||year<1901||year>2100||!canonical(d,0,cid))continue;
  if(!kept(sh,(uint32_t)id))year+=sh->staff_history;
  if(year>k->season+1)continue;
  First *f=first+id;if(f->club<0||year<f->year){f->club=cid;f->year=year;f->ambiguous=0;}else if(year==f->year&&cid!=f->club){Person a={0},b={0};club(d,cid,a.b+196,a.b+248);club(d,f->club,b.b+196,b.b+248);if(!(gold_barcelona_club(a.b)&&gold_barcelona_club(b.b))&&
      !(a.b[196]&&gold_club_translation((const char*)a.b+196,(const char*)a.b+248)&&
        !strcasecmp((const char*)a.b+196,(const char*)b.b+196)&&!strcasecmp((const char*)a.b+248,(const char*)b.b+248)))f->ambiguous=1;}
 }
 uint32_t start=c->n;
 for(uint32_t i=0;i<ns;i++){
  const uint8_t *s=row(d,6,(int32_t)i);int32_t pid=i32(s+(d->t[6].size==110?0x61:0x91));
  if(pid==-1)continue; /* non-player staff, not an excluded player */
  const uint8_t *attributes=canonical(d,10,pid);
  Person p;memset(&p,0,sizeof p);const char *reason=NULL;
  int first_ok=name(d,13,i32(s+4),p.b+32,1),last_ok=name(d,14,i32(s+8),p.b+84,0);
  if(!first_ok)memset(p.b+32,0,52);
  if(d->t[15].present&&!name(d,15,i32(s+12),p.b+136,1))memset(p.b+136,0,52);
  int nickname=!last_ok&&p.b[136];
  if(nickname){memset(p.b+32,0,52);memcpy(p.b+84,p.b+136,52);last_ok=1;}
  if(!last_ok||(!nickname&&!identity(&p)))reason="NAME_MISSING";
  /* Legends ages are artificial. Only independently reviewed source records
   * may enter; all other rows remain in the source/research audit. */
  const uint8_t *legend_nat=canonical(d,4,i32(s+26));
  if(legend_nat&&memchr(legend_nat+4,0,51))text(p.b+300,legend_nat+4,50);
  const GoldLegend *legend=legends?gold_legend_source((unsigned)i32(s),p.b):NULL;
  if(legends&&!legend){c->legends_omitted++;continue;}
  int has_birth;
  if(legend){put16(p.b+188,legend->year);put16(p.b+190,legend->day);has_birth=1;}
  else has_birth=birth(&p,s,sh,(int)(date/10000))&&!u32(p.b+192);
  if(u16(p.b+188)&&!gold_intake_birth_allowed(p.b))continue;
  if(!has_birth&&!reason)reason=u16(s+18)?"BIRTH_DATE_INVALID":"BIRTH_DATE_MISSING";
  const uint8_t *nat=canonical(d,4,i32(s+26));
  if(nat&&memchr(nat+4,0,51))text(p.b+300,nat+4,50);
  if(nickname&&!identity(&p)&&!reason)reason="NAME_MISSING";
  if(!p.b[300]&&!reason)reason="NATIONALITY_MISSING";
  First *f=first+i;int unemployed=i32(s+57)==-1;int career=!legends&&!unemployed&&f->club>=0&&(!has_birth||f->year>=(int)u16(p.b+188)+5);int32_t cid=career?f->club:i32(s+57);
  if(!unemployed&&!club(d,cid,p.b+196,p.b+248)&&!reason)reason="CLUB_MISSING";
  if((!attributes||i32(s)!=(int32_t)i)&&!reason)reason="IDENTITY_INCOMPLETE";
  put32(p.b+432,date);put32(p.b+436,career?(unsigned)f->year:date/10000);put32(p.b+440,date);put32(p.b+444,(unemployed?FREE_AGENT:0)|(career?CAREER:0)|(career&&f->ambiguous?CLUB_CONFLICT:0)|(ambiguous[i]?HOMONYM:0)|(!has_birth?INCOMPLETE:0));if(attributes)memcpy(p.b+352,attributes,70);memcpy(p.b+422,s+0x56,8);historical_best_player(p.b+352,p.b+352);historical_best_personality(p.b+422,p.b+422);
  if(unemployed){gold_historical_free_marker(p.b,1);}
  if(has_birth)put16(p.b+430,legend&&legend->end?legend->end:(0x8000u|date/10000));
  corrected_known_profile(&p);
  if(legends&&!reason){
   /* Defer this add-only source until every ordinary ZIP has been merged.
    * Input selection order cannot give Legends precedence over another DB. */
   if(c->nlegends==c->legends_cap){uint32_t cap=c->legends_cap?c->legends_cap*2:32;Person *next=realloc(c->legends,(size_t)cap*sizeof *next);if(!next){free(first);free(ambiguous);return 0;}c->legends=next;c->legends_cap=cap;}
   c->legends[c->nlegends++]=p;continue;
  }
  existing_qualified_person(c,start,&p);
  if(!reason&&(u32(p.b+444)&REVIEW))reason=review_reason(u32(p.b+444));
  if(!has_birth)continue;
  /* Compare against the compact baseline before folding this source away.
   * A newly discovered birth/nation/club conflict still needs a CSV proposal. */
  if(!reason&&start){Person *prior=bsearch(&p,c->p,start,sizeof *c->p,person_cmp);if(prior){Person probe=*prior;merge_person(&probe,&p);unsigned review=u32(probe.b+444)&REVIEW;if(review){put32(p.b+444,u32(p.b+444)|review);reason=review_reason(review);}}}
  if(reason){
   if(!issue_add(c,source,db,i,reason,&p)){free(first);free(ambiguous);return 0;}
   put32(c->issues[c->ni-1].recoverable,attributes&&i32(s)==(int32_t)i);
   snprintf((char *)c->issues[c->ni-1].source_values,160,"staff_id=%d; first_id=%d; surname_id=%d; birth_year=%u; birth_day=%d; nation_id=%d; club_id=%d; player_id=%d",i32(s),i32(s+4),i32(s+8),u16(s+18),(int16_t)u16(s+16),i32(s+26),i32(s+57),pid);
  }
  if(reason&&strcmp(reason,"BIRTH_DATE_MISSING")&&strcmp(reason,"BIRTH_DATE_INVALID")&&strcmp(reason,"HOMONYM")&&strcmp(reason,"CLUB_AMBIGUOUS"))continue;
  if(!grow(c,c->n+1)){free(first);free(ambiguous);message(err,room,"Limite di %u identita superato o memoria insufficiente.",MAX_IDENTITIES);return 0;}c->p[c->n++]=p;
 }
 free(first);free(ambiguous);
 /* Detect same-snapshot homonyms before merging previous snapshots. */
 if(c->n>start)qsort(c->p+start,c->n-start,sizeof *c->p,person_cmp);
 for(uint32_t i=start+1;i<c->n;i++)if(!person_cmp(c->p+i-1,c->p+i)){put32(c->p[i-1].b+444,u32(c->p[i-1].b+444)|HOMONYM);put32(c->p[i].b+444,u32(c->p[i].b+444)|HOMONYM);}
 if(c->n)qsort(c->p,c->n,sizeof *c->p,person_cmp);
 uint32_t out=0;
 for(uint32_t i=0;i<c->n;i++){if(out&&!person_cmp(c->p+out-1,c->p+i))merge_person(c->p+out-1,c->p+i);else c->p[out++]=c->p[i];}c->n=out;
 if(c->n>MAX_IDENTITIES){message(err,room,"Limite di %u identita superato.",MAX_IDENTITIES);return 0;}
 return 1;
}
static int safe_member(const char *s)
{
 if(!*s||*s=='/'||*s=='\\'||strchr(s,':'))return 0;
 for(const char *p=s;*p;){const char *q=p;while(*q&&*q!='/'&&*q!='\\')q++;if(q-p==2&&p[0]=='.'&&p[1]=='.')return 0;p=*q?q+1:q;}return 1;
}
static int equal_case(const char *a,const char *b)
{
 for(;*a&&*b;a++,b++){
  unsigned x=(unsigned char)*a,y=(unsigned char)*b;if(x=='\\')x='/';if(y=='\\')y='/';
  if(tolower((int)x)!=tolower((int)y))return 0;
 }return !*a&&!*b;
}
/* Canonical ZIP paths: Windows separators, ./ components and redundant
 * separators are equivalent. Parent and absolute paths stay forbidden. */
static int normalize_member(char *s)
{
 if(!safe_member(s))return 0;
 char normalized[260];size_t used=0;int directory=0;
 for(const char *p=s;*p;){
  while(*p=='/'||*p=='\\')p++;
  if(!*p){directory=1;break;}
  const char *q=p;while(*q&&*q!='/'&&*q!='\\')q++;
  size_t n=(size_t)(q-p);directory=*q!=0;
  if(n!=1||*p!='.'){
   if(used)normalized[used++]='/';
   if(used+n+2>sizeof normalized)return 0;
   memcpy(normalized+used,p,n);used+=n;
  }
  p=q;
 }
 if(directory&&used)normalized[used++]='/';
 normalized[used]=0;strcpy(s,normalized);return 1;
}
static int retry_structure(const Catalog *c,const uint8_t *source)
{
 int retry=0;
 for(uint32_t i=0;i<c->ni;i++)if(!memcmp(c->issues[i].source,source,32)){
  const ImportIssue *v=c->issues+i;
  if(u32(v->id)!=UINT32_MAX||u32(v->state))return 0;
  if(!strcmp((char *)v->reason,"ZIP_INVALID")||!strcmp((char *)v->reason,"DATABASE_INCOMPLETE"))retry=1;
  else return 0;
 }
 return retry;
}
static void remove_source_issues(Catalog *c,const uint8_t *source)
{
 uint32_t out=0;for(uint32_t i=0;i<c->ni;i++)if(memcmp(c->issues[i].source,source,32))c->issues[out++]=c->issues[i];c->ni=out;
}
static int import_zip(Catalog *c,const char *path,const char *temp,const uint8_t *source,char *err,size_t room)
{
 SeasonsZip z;if(seasons_zip_open(&z,path,err,room))return 0;int ok=0,found=0;uint32_t issue_start=c->ni;
 if(z.count>10000){message(err,room,"Troppi elementi nello ZIP.");goto done;}
 for(int i=0;i<z.count;i++){
  if(!normalize_member(z.e[i].name)){message(err,room,"Percorso non valido nello ZIP.");goto done;}
  size_t length=strlen(z.e[i].name);z.e[i].is_dir=!length||z.e[i].name[length-1]=='/';
  for(int j=0;j<i;j++)if(!z.e[i].is_dir&&!z.e[j].is_dir&&z.e[i].name[0]&&equal_case(z.e[i].name,z.e[j].name)){message(err,room,"Nomi duplicati nello ZIP.");goto done;}
 }
 for(int root=0;root<z.count;root++){
  char member[260];snprintf(member,sizeof member,"%s",z.e[root].name);for(char *p=member;*p;p++)if(*p=='\\')*p='/';
  char *base=strrchr(member,'/');base=base?base+1:member;if(!equal_case(base,"index.dat"))continue;*base=0;
  int indices[8];int complete=1;uint64_t total=0;char missing[160]="";
  for(int f=0;f<8;f++){
   char wanted[340];snprintf(wanted,sizeof wanted,"%s%s",member,file_names[f]);indices[f]=-1;
   for(int i=0;i<z.count;i++){char normalized[260];snprintf(normalized,sizeof normalized,"%s",z.e[i].name);for(char *p=normalized;*p;p++)if(*p=='\\')*p='/';if(equal_case(wanted,normalized)){indices[f]=i;break;}}
   if(indices[f]<0){if(f<6){complete=0;size_t used=strlen(missing);snprintf(missing+used,sizeof missing-used,"%s%s",used?", ":"",file_names[f]);}continue;}total+=z.e[indices[f]].size;if(z.e[indices[f]].size>MAX_FILE){message(err,room,"File database troppo grande.");goto done;}
  }
  if(!complete){if(!issue_add(c,source,member,UINT32_MAX,"DATABASE_INCOMPLETE",NULL))goto done;snprintf((char *)c->issues[c->ni-1].detail,256,"Tabelle mancanti nella cartella di index.dat: %.159s",missing);continue;}
  if(total>MAX_DATABASE){message(err,room,"Database troppo grande.");goto done;}
  Database d;memset(&d,0,sizeof d);int extracted=1;
  for(int f=0;f<8;f++)if(indices[f]>=0){
   char target[1800];snprintf(target,sizeof target,"%s/entry.dat",temp);
   if(seasons_zip_extract(&z,indices[f],target,NULL,err,room)){extracted=0;break;}
   FILE *in=host_fopen(target,"rb");size_t bytes=(size_t)z.e[indices[f]].size;d.files[f].p=malloc(bytes?bytes:1);d.files[f].n=bytes;
   if(!in||!d.files[f].p){if(in)fclose(in);extracted=0;host_unlink(target);break;}
   int read_ok=fread(d.files[f].p,1,bytes,in)==bytes&&!ferror(in);fclose(in);host_unlink(target);if(!read_ok){extracted=0;break;}
  }
  if(!extracted){db_free(&d);if(!*err)message(err,room,"Estrazione database fallita.");goto done;}
  if(!db_tables(&d)){db_free(&d);if(!issue_add(c,source,member,UINT32_MAX,"DATABASE_INCOMPLETE",NULL))goto done;snprintf((char *)c->issues[c->ni-1].detail,256,"index.dat non coerente con le tabelle: formato, numero record o dimensioni non validi.");continue;}
  if(!add_database(c,&d,source,member,err,room)){db_free(&d);goto done;}
  db_free(&d);++found;
 }
 if(!found){
  message(err,room,"Lo ZIP non contiene un database originale completo.");
  if(c->ni==issue_start){
   unsigned nested=0;for(int i=0;i<z.count;i++){size_t n=strlen(z.e[i].name);if(n>=4&&equal_case(z.e[i].name+n-4,".zip"))nested++;}
   if(!issue_add(c,source,"",UINT32_MAX,"DATABASE_INCOMPLETE",NULL))goto done;
   snprintf((char *)c->issues[c->ni-1].detail,256,nested?"index.dat assente: lo ZIP contiene %u archivi ZIP interni. Estrai il pacchetto e seleziona gli ZIP dei singoli database.":"index.dat assente: seleziona uno ZIP contenente le tabelle originali del database, non il programma o un salvataggio.",nested);
  }
 }ok=1;
done:seasons_zip_close(&z);return ok;
}
/* Advisory locks are released by the OS even after a crash. The persistent
 * marker is harmless; an abandoned directory must never block future imports. */
static intptr_t import_lock(const char *path)
{
#ifdef _WIN32
 WCHAR wide[4096];if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,wide,4096))return -1;
 HANDLE h=CreateFileW(wide,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 return h==INVALID_HANDLE_VALUE?-1:(intptr_t)h;
#else
 int fd=open(path,O_CREAT|O_RDWR,0600);if(fd<0)return -1;if(flock(fd,LOCK_EX|LOCK_NB)){close(fd);return -1;}return fd;
#endif
}
static void import_unlock(intptr_t lock)
{
#ifdef _WIN32
 CloseHandle((HANDLE)lock);
#else
 close((int)lock);
#endif
}
/* Offline post-success cleanup: validate current files by streaming, never
 * allocate another multi-GB catalogue merely to remove obsolete generations. */
static int generation_crc(const char *path,int catalog)
{
 FILE *f=host_fopen(path,"rb");if(!f)return 0;
 uint8_t h[32],block[65536];size_t header=catalog?32:24;int ok=0;
 if(fread(h,1,header,f)!=header)goto done;
 uint64_t expected;uint32_t checksum;
 if(catalog){
  uint32_t version=u32(h+8),n=u32(h+12),ns=u32(h+16),ni=u32(h+28);
  if(memcmp(h,"GLDIMP01",8)||version<1||version>5||u32(h+20)!=CROW||n>MAX_IDENTITIES||ns>10000||ni>MAX_IDENTITIES*4u)goto done;
  expected=(uint64_t)ns*32+(uint64_t)n*CROW;
  if(version>=3)expected+=(uint64_t)ns*sizeof(ImportSource)+(uint64_t)ni*sizeof(ImportIssue);
  checksum=u32(h+24);
 }else{
  if(memcmp(h,"BOSINPK1",8)||u32(h+8)!=1||u32(h+16)!=ROW||u32(h+12)>MAX_IDENTITIES)goto done;
  expected=(uint64_t)u32(h+12)*ROW;checksum=u32(h+20);
 }
 uint64_t bytes=0;uint32_t crc=0;size_t n;
 while((n=fread(block,1,sizeof block,f))){bytes+=n;if(bytes>expected)goto done;crc=seasons_crc32(crc,block,n);}
 ok=!ferror(f)&&bytes==expected&&crc==checksum;
done:fclose(f);return ok;
}
int player_import_prune_bundle(const char *bundle,char *report,size_t room)
{
 if(report&&room)*report=0;
 char lock[1800],token[17],path[1800];unsigned failed=0;int ok=0;
 if(!bundle||(size_t)snprintf(lock,sizeof lock,"%s/import.lock",bundle)>=sizeof lock)return 0;
 intptr_t held=import_lock(lock);if(held==-1)return 0;
 if(current(bundle,token)!=1)goto done;
 snprintf(path,sizeof path,"%s/catalog-%s.dat",bundle,token);if(!generation_crc(path,1))goto done;
 snprintf(path,sizeof path,"%s/players-%s.bin",bundle,token);if(!generation_crc(path,0))goto done;
 uint64_t freed=prune_generations(bundle,token,NULL,&failed);ok=1;
 message(report,room,"Cache installer: %.1f MiB obsoleti eliminati; %u file bloccati. File personali e salvataggi conservati.",(double)freed/1048576.0,failed);
done:import_unlock(held);return ok;
}
int player_import_prune_obsolete(char *report,size_t room)
{
 char dir[1600],lock[1800],token[17],path[1800];
 if(!folder(dir,sizeof dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);
 if(held==-1){message(report,room,"Pulizia rinviata: importazione in corso.");return 0;}
 int ok=0;unsigned failed=0;uint64_t freed=0;
 if(current(dir,token)!=1)goto done;
 snprintf(path,sizeof path,"%s/catalog-%s.dat",dir,token);if(!generation_crc(path,1))goto done;
 snprintf(path,sizeof path,"%s/players-%s.bin",dir,token);if(!generation_crc(path,0))goto done;
 freed=prune_generations(dir,token,NULL,&failed);
 snprintf(path,sizeof path,"%s/database.csv",dir);HostStat old_csv;if(!host_stat(path,&old_csv)&&!old_csv.is_dir){if(!host_unlink(path))freed+=old_csv.size;else failed++;}
 const char *temporary_names[]={"current.tmp","correzioni.csv.tmp","database.csv.tmp","riepilogo.txt.tmp","GUIDA-CSV.txt.tmp","risultato-CSV.txt.tmp","new-players.bin.tmp","base-updates.bin.tmp"};
 for(unsigned i=0;i<sizeof temporary_names/sizeof *temporary_names;i++){snprintf(path,sizeof path,"%s/%s",dir,temporary_names[i]);host_unlink(path);}
 snprintf(path,sizeof path,"%s/staging/entry.dat",dir);host_unlink(path);
 snprintf(path,sizeof path,"%s/staging",dir);host_rmdir(path);ok=1;
done:
 import_unlock(held);
 if(ok)message(report,room,"Pulizia completata: %.1f MiB eliminati; %u file non eliminabili. Conservati pacchetto corrente, errori e correzioni.",(double)freed/1048576.0,failed);
 else message(report,room,"Pulizia sospesa: dati correnti non verificati; nessun file eliminato.");
 return ok;
}
#include "player_import_policy.inc"
#include "player_import_recovery.inc"
#include "player_import_variants.inc"
#include "player_import_verified_births.inc"
static int consolidate_catalog(Catalog *c)
{
 verified_catalog_births(c);
 /* Normalize known source aliases once, preserving raw source snapshots. */
 for(uint32_t i=0;i<c->n;i++)corrected_known_profile(c->p+i);
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;
  if(corrected_known_profile(&v->corrected)&&!u32(v->state)&&!strcmp((char*)v->reason,"CLUB_AMBIGUOUS")&&!(u32(v->corrected.b+444)&REVIEW))put32(v->state,1);
 }
 DeletedIndex deleted;if(!deleted_index(c,&deleted))return 0;uint32_t kept=0;for(uint32_t i=0;i<c->n;i++)if(!deleted_person(&deleted,c->p+i))c->p[kept++]=c->p[i];c->n=kept;free(deleted.keys);
 uint32_t ae_removed;
 if(!remove_renamed_profiles(c)||!consolidate_ae_profiles(c,&ae_removed)||!consolidate_variants(c))return 0;
 if(c->n)qsort(c->p,c->n,sizeof *c->p,person_cmp);
 uint32_t unique=0;for(uint32_t i=0;i<c->n;i++){if(unique&&!person_cmp(c->p+unique-1,c->p+i))merge_person(c->p+unique-1,c->p+i);else c->p[unique++]=c->p[i];}c->n=unique;
 uint8_t *show=NULL;uint32_t *counts=NULL;if(!compact_issues(c,&show,&counts))return 0;
 uint32_t out=0;for(uint32_t i=0;i<c->ni;i++){
  unsigned state=u32(c->issues[i].state);
  if((state==0&&show[i])||state==1||state==4||(state==2&&strcmp((char *)c->issues[i].reason,"BIRTH_DATE_INVALID")&&strcmp((char *)c->issues[i].reason,"BIRTH_DATE_MISSING"))){if(out!=i)c->issues[out]=c->issues[i];out++;}
 }
 fprintf(stderr,"recomp: pacchetto consolidato: %u persone; storico %u -> %u errori/correzioni\n",c->n,c->ni,out);
 c->ni=out;free(show);free(counts);return 1;
}
int player_import_repair_clubs(char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);
 if(held==-1){message(report,room,"Catalogo occupato: chiudere il gioco e ripetere la correzione.");return 0;}
 int ok=0;uint32_t ready=0;
 if(!load_catalog(dir,&c)){message(report,room,"Catalogo non valido: dati precedenti conservati.");goto done;}
 unsigned changed=normalize_catalog_clubs(&c);
 if(changed==UINT32_MAX){message(report,room,"Memoria insufficiente: catalogo invariato.");goto done;}
 if(changed&&!save_catalog_internal(dir,&c,&ready,0)){message(report,room,"Correzione non salvata: %s",save_error);goto done;}
 message(report,room,"Catalogo corretto: %u riferimenti tradotti o R/U normalizzati permanentemente; identita e attributi conservati.",changed);ok=1;
 done:catalog_free(&c);import_unlock(held);return ok;
}

int player_import_consolidate(char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 int ok=0;uint32_t ready=0;PolicyResult policy;
 if(!load_catalog(dir,&c)){message(report,room,"Catalogo non valido: nessun dato sostituito.");goto done;}
 if(!c.ns&&!c.n){message(report,room,"Non ci sono dati elaborati da convertire.");goto done;}
 if(!automatic_catalog(&c,&policy)||!reconcile_issues(&c)){message(report,room,"Consolidamento non riuscito; dati precedenti conservati.");goto done;}
 if(!save_catalog(dir,&c,&ready)){message(report,room,"Conversione non salvata: %s",save_error);goto done;}
 if(!export_catalog_csv(dir,&c)){message(report,room,"Pacchetto salvato; ripetere per esportare gli errori.");goto done;}
 ok=1;message(report,room,"Pacchetto consolidato: %u giocatori disponibili; %u errori/correzioni conservati. Nessuno ZIP riletto.",ready,c.ni);
done:catalog_free(&c);import_unlock(held);return ok;
}


static int append_legends(Catalog *c)
{
 /* Sources are complete: only now append verified missing Legends. */
 uint32_t baseline=c->n,legends_added=0;
 for(uint32_t i=0;i<c->nlegends;i++){
  Person p=c->legends[i];existing_qualified_person(c,baseline,&p);
  const Person *prior=baseline?bsearch(&p,c->p,baseline,sizeof *c->p,person_cmp):NULL;
  if(prior){
   if(!memcmp(prior->b+188,p.b+188,4)&&same_text(prior->b+300,p.b+300))continue;
   /* A reviewed Argentine born in 1916 is not the Colombian namesake born
    * in 2007. Keep the old key intact and qualify the new complete identity. */
   if(!qualified_identity(&p,p.b))return 0;
   if(bsearch(&p,c->p,baseline,sizeof *c->p,person_cmp))continue;
  }
  int duplicate=0;for(uint32_t j=baseline;j<c->n;j++)if(!person_cmp(&p,c->p+j)){duplicate=1;break;}
  if(duplicate)continue;
  if(!grow(c,c->n+1)){return 0;}
  c->p[c->n++]=p;legends_added++;
 }
 if(legends_added)qsort(c->p,c->n,sizeof *c->p,person_cmp);
 fprintf(stderr,"recomp: Legends last/add-only: %u verified candidates, %u new identities; existing players untouched\n",c->nlegends,legends_added);
 return 1;
}
int player_import_archives(const char *const *paths,size_t n,char *report,size_t room)
{
 if(report&&room)*report=0;
 if(!paths||!n||n>1000){message(report,room,"Seleziona da 1 a 1000 archivi ZIP.");return 0;}
 char dir[1600],lock[1800],staging[1800],err[512]={0};if(!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Impossibile creare la cartella delle importazioni.");return 0;}
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso oppure cartella non accessibile.");return 0;}
 Catalog c={0};int ok=0;uint32_t imported=0,duplicates=0,ready=0,failed=0;
 snprintf(staging,sizeof staging,"%s/staging",dir);if(host_mkdir(staging)&&errno!=EEXIST){message(report,room,"Impossibile creare la cartella temporanea.");goto done;}
 if(!load_catalog(dir,&c)){message(report,room,"Archivio importazioni danneggiato. Il database precedente non e stato modificato.");goto done;}
 char local_token[17];int rebuild=!valid_pack(&c)||current(dir,local_token)!=1;
 for(size_t i=0;i<n;i++){
  char hex[65];uint64_t size;uint8_t digest[32];if(!paths[i]){message(report,room,"Percorso ZIP non valido.");goto done;}
  int readable=seasons_sha_file(paths[i],&size,hex);
  if(!readable){SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,"unreadable:",11);seasons_sha_update(&sha,paths[i],strlen(paths[i]));seasons_sha_hex(&sha,hex);}
  for(int j=0;j<32;j++){char x[3]={hex[j*2],hex[j*2+1],0};digest[j]=(uint8_t)strtoul(x,NULL,16);}
  int exists=0;for(uint32_t j=0;j<c.ns;j++)if(!memcmp(c.sources+j*32,digest,32)){exists=1;break;}if(exists&&strcmp(hex,gold_legends_archive_sha256)&&!retry_structure(&c,digest)){duplicates++;continue;}
  if(!exists&&c.ns>=10000){message(report,room,"Troppi archivi importati.");goto done;}
  /* Importing a ZIP only appends source issues; existing issue rows and
   * source metadata are untouched. Snapshot the merged players only, rather
   * than copying several GB of source history for every archive. */
  if(exists)remove_source_issues(&c,digest);
  uint32_t before_n=c.n,before_issues=c.ni,before_legends=c.nlegends,before_omitted=c.legends_omitted;
  Person *before=malloc((size_t)c.n*sizeof *before+1);
  if(!before){message(report,room,"Memoria insufficiente per proteggere i giocatori prima dell'importazione.");goto done;}
  if(c.n)memcpy(before,c.p,(size_t)c.n*sizeof *before);
  fprintf(stderr,"recomp: player import: ZIP %zu/%zu: %s; %u persone, %u record fonte\n",i+1,n,paths[i],c.n,c.ni);
  err[0]=0;
  if(!readable||!import_zip(&c,paths[i],staging,digest,err,sizeof err)){
   free(c.p);c.p=before;before=NULL;c.n=c.cap=before_n;c.ni=before_issues;c.nlegends=before_legends;c.legends_omitted=before_omitted;failed++;
   if(!issue_add(&c,digest,"",UINT32_MAX,readable?"ZIP_INVALID":"ZIP_UNREADABLE",NULL))goto done;
   snprintf((char *)c.issues[c.ni-1].detail,256,"%.255s",readable?err:"Impossibile leggere lo ZIP selezionato.");
  }
  free(before);
  fprintf(stderr,"recomp: player import: ZIP %zu/%zu completato; %u persone, %u record fonte\n",i+1,n,c.n,c.ni);
  if(exists){imported++;continue;}
  uint8_t *sources=realloc(c.sources,(size_t)(c.ns+1)*32);if(!sources){message(report,room,"Memoria insufficiente.");goto done;}c.sources=sources;
  ImportSource *meta=realloc(c.meta,(size_t)(c.ns+1)*sizeof *meta);if(!meta)goto done;c.meta=meta;
  memset(c.meta+c.ns,0,sizeof *meta);memcpy(c.meta[c.ns].digest,digest,32);
  const char *base=paths[i];for(const char *p=paths[i];*p;p++)if(*p=='/'||*p=='\\')base=p+1;
  snprintf((char *)c.meta[c.ns].filename,1024,"%s",base);
  uint64_t time=host_unix_time_us();put32(c.meta[c.ns].time,(uint32_t)time);put32(c.meta[c.ns].time+4,(uint32_t)(time>>32));
  memcpy(c.sources+c.ns++*32,digest,32);imported++;

 }
 if(!append_legends(&c)){message(report,room,"Memoria insufficiente per aggiungere Legends. Catalogo precedente conservato.");goto done;}
 fprintf(stderr,"recomp: player import: controllo duplicati e date: %u persone, %u record fonte\n",c.n,c.ni);
 PolicyResult policy;if(!automatic_catalog(&c,&policy)){message(report,room,"Impossibile applicare la pulizia automatica. Catalogo precedente conservato.");goto done;}
 if(policy.changed)rebuild=1;
 if(!reconcile_issues(&c)){message(report,room,"Correzioni in conflitto. Database precedente conservato.");goto done;}
 if((imported||rebuild)&&!save_catalog(dir,&c,&ready)){message(report,room,"Impossibile salvare l'importazione. %s\nIl database precedente resta disponibile.",save_error);goto done;}
 if(!imported&&!rebuild)for(uint32_t i=0;i<c.n;i++)if(!(u32(c.p[i].b+444)&REVIEW))ready++;
 message(report,room,"Importazione completata: %u ZIP registrati, %u gia presenti.\n%u giocatori disponibili, %u identita da verificare.\nI giocatori entrano solo dai 12 anni compiuti.%s",imported,duplicates,ready,c.n-ready,c.old_policy?"\nCatalogo precedente: riseleziona tutti i vecchi ZIP per recuperare motivi ed esclusi.":"");ok=1;
 if(c.nlegends||c.legends_omitted){size_t used=report?strlen(report):0;if(report&&used<room)snprintf(report+used,room-used,"\nLegends: %u candidati verificati elaborati per ultimi; %u record non aggiunti (presenti o non verificati).",c.nlegends,c.legends_omitted);}
 unsigned pending=0;for(uint32_t i=0;i<c.ni;i++)if(!u32(c.issues[i].state))pending++;
 size_t used=report?strlen(report):0;if(report&&used<room)snprintf(report+used,room-used,"\n%u record esclusi/da correggere; %u ZIP rifiutati. Dettagli: correzioni.csv e riepilogo.txt.",pending,failed);
 for(uint32_t j=0;j<c.ni;j++)if(!u32(c.issues[j].state)&&u32(c.issues[j].id)==UINT32_MAX){
  size_t used=report?strlen(report):0;if(report&&used<room)snprintf(report+used,room-used,"\n%.100s: %.180s. Vedi riepilogo.txt.",source_name(&c,c.issues[j].source),c.issues[j].detail);break;
 }
 fprintf(stderr,"recomp: player import: esportazione CSV e riepilogo\n");
 if(!export_catalog_csv(dir,&c))message(report,room,"Catalogo salvato; impossibile aggiornare il CSV. Usa Esporta CSV per riprovare.");
done:catalog_free(&c);host_rmdir(staging);import_unlock(held);return ok;
}

static int existing_key_compare(const void *a,const void *b){return memcmp(a,b,36);}
static int existing_person(const uint8_t *keys,uint32_t n,const uint8_t *ae,uint32_t na,const Person *p)
{
 uint8_t key[36];memcpy(key,p->b,32);memcpy(key+32,p->b+188,4);
 if(n&&bsearch(key,keys,n,36,existing_key_compare))return 1;
 return na&&ae_signature(p,key)&&bsearch(key,ae,na,32,person_cmp)!=NULL;
}
/* Explicit catalogue cleanup against the selected base database. The catalogue
 * is a source for future careers; no live world or save is opened here. */
int player_import_remove_existing(const char *base,char *report,size_t room)
{
 if(report&&room)*report=0;
 Database db={0};Catalog c={0};char dir[1600],lock[1800],path[1800];intptr_t held=-1;uint8_t *keys=NULL,*ae=NULL;int ok=0;uint32_t nk=0,na=0;
 if(!base||!*base||!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Database base non selezionato.");goto done;}
 for(unsigned i=0;i<8;i++){
  if((size_t)snprintf(path,sizeof path,"%s/%s",base,file_names[i])>=sizeof path)goto done;
  HostStat st;if(host_stat(path,&st)){if(i==6||i==7)continue;message(report,room,"Database base incompleto: %s",file_names[i]);goto done;}
  if(st.size>MAX_DATABASE)goto done;
  FILE *f=host_fopen(path,"rb");if(!f)goto done;
  db.files[i].n=(size_t)st.size;db.files[i].p=malloc(db.files[i].n?db.files[i].n:1);
  int read=db.files[i].p&&fread(db.files[i].p,1,db.files[i].n,f)==db.files[i].n;fclose(f);if(!read)goto done;
 }
 if(!db_tables(&db)){message(report,room,"Tabelle del database base non valide: nessuna pulizia applicata.");goto done;}
 size_t staff_count=db.t[6].n?db.t[6].n:1;
 keys=malloc(staff_count*36u);ae=malloc(staff_count*32u);
 if(!keys||!ae)goto done;
 for(uint32_t i=0;i<db.t[6].n;i++){
  const uint8_t *s=row(&db,6,(int32_t)i);unsigned off=db.t[6].size==110?0x61:0x91;
  if(!canonical(&db,10,i32(s+off)))continue;
  Person v={0};if(!name(&db,13,i32(s+4),v.b+32,1)||!name(&db,14,i32(s+8),v.b+84,0)||!identity(&v))continue;
  SeasonDateShifts shifts={0};if(!birth(&v,s,&shifts,(int)u16(s+18)+50)||u32(v.b+192))continue;
  memcpy(keys+nk*36u,v.b,32);memcpy(keys+nk*36u+32,v.b+188,4);nk++;
  const uint8_t *nation=canonical(&db,4,i32(s+26));
  if(nation&&memchr(nation+4,0,51)){
   text(v.b+300,nation+4,50);
   if(ae_signature(&v,ae+na*32u))na++;
  }
 }
 /* Compare exactly the normalized identity plus the real birth date. */
 qsort(keys,nk,36,existing_key_compare);qsort(ae,na,32,person_cmp);
 snprintf(lock,sizeof lock,"%s/import.lock",dir);held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");goto done;}
 if(!load_catalog(dir,&c))goto done;
 uint32_t split[2]={0,0};
 for(unsigned which=0;which<2;which++){
  char target[1800],temporary[1800];snprintf(target,sizeof target,"%s/%s",dir,which?"base-updates.bin":"new-players.bin");snprintf(temporary,sizeof temporary,"%s.tmp",target);
  FILE *f=host_fopen(temporary,"wb");if(!f)goto done;
  uint8_t header[24]={0};uint32_t crc=0;int write=fwrite(header,1,24,f)==24;
  for(uint32_t i=0;i<c.n&&write;i++)if(!(u32(c.p[i].b+444)&REVIEW)&&!!existing_person(keys,nk,ae,na,&c.p[i])==(int)which){write=fwrite(c.p[i].b,1,ROW,f)==ROW;crc=seasons_crc32(crc,c.p[i].b,ROW);split[which]++;}
  memcpy(header,"BOSINPK1",8);put32(header+8,1);put32(header+12,split[which]);put32(header+16,ROW);put32(header+20,crc);
  if(fseek(f,0,SEEK_SET)||fwrite(header,1,24,f)!=24)write=0;
  if(!flush_close(f)||!write||host_replace(temporary,target)){host_unlink(temporary);goto done;}
 }
 /* Keep the complete source catalogue: later ZIPs must recognize previously
  * imported identities and still compare their CA/PA, rather than re-add them. */
 message(report,room,"Preparati: %u nuovi giocatori, %u profili per aggiornamento iniziale del database base. Catalogo precedente conservato per confrontare i prossimi ZIP.",split[0],split[1]);ok=1;
done:
 if(!ok&&report&&room&&!*report)message(report,room,"Preparazione dei file non completata: catalogo sorgente conservato.");
 if(held!=-1)import_unlock(held);free(keys);free(ae);catalog_free(&c);db_free(&db);return ok;
}

#include "player_import_bundle.inc"
#include "player_import_clubs.inc"
