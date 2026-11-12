#include "player_import.h"
/* Canonical name storage must be allocated before the original resolves pointers (0x528540).
 * Original 0x529f07..0x529f37 carves all three 60-byte tables out of one contiguous allocation.
 * Original 0x52a9d3 reserves names for the last sixteen human-manager rows. New historical names
 * and new empty manager names enter the virtual files before that allocation; no live table moves. */
#include "historical_names.h"
#include "prepared_names.h"
#include "season_records.h"
#include "win.h"
#include "../host.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <limits.h>

#define NAME_SIZE 60u
#define MAX_NAMES 1000000u
static uint8_t *index_data, *names[3];
static size_t index_size, names_size[3];
static unsigned changed;
static int cache_hit,cache_ready;
int historical_names_cache_hit(void){return cache_hit;}

static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24; }
static void put32(uint8_t *p,uint32_t n) { for(int i=0;i<4;i++)p[i]=(uint8_t)(n>>(i*8)); }
static int failure(char *error,size_t room,const char *why) { if(room)snprintf(error,room,"%s",why);return -1; }
void historical_names_release(void)
{
    free(index_data); index_data=NULL; index_size=0;
    for(int i=0;i<3;i++){free(names[i]);names[i]=NULL;names_size[i]=0;}
    changed=0;
}

/* Prefer the already merged virtual database (new clubs can also add people/names). */
static uint8_t *read_input(const char *dir,const char *wanted,size_t *size)
{
    for(int i=0;;i++){
        const char *name;const uint8_t *data;size_t bytes;
        if(!season_records_merged(i,&name,&data,&bytes))break;
        if(data&&!strcasecmp(name,wanted)){
            if(bytes>120000000u)return NULL;
            uint8_t *copy=malloc(bytes?bytes:1);if(copy)memcpy(copy,data,bytes);*size=bytes;return copy;
        }
    }
    char path[1600],found[256]="";HostDir *d=host_opendir(dir);const char *e;
    while(d&&(e=host_readdir(d)))if(!strcasecmp(e,wanted)){snprintf(found,sizeof found,"%s",e);break;}
    if(d)host_closedir(d);
    if(!found[0])return NULL;
    if(snprintf(path,sizeof path,"%s/%s",dir,found)>=(int)sizeof path)return NULL;
    FILE *f=host_fopen(path,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long n=ftell(f);
    if(n<0||n>120000000||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    uint8_t *buf=malloc(n?(size_t)n:1);
    if(buf&&fread(buf,1,(size_t)n,f)!=(size_t)n){free(buf);buf=NULL;}
    fclose(f);*size=(size_t)n;return buf;
}
static uint32_t hash_name(const char *s)
{
    uint32_t h=2166136261u;for(;*s;s++)h=(h^(uint8_t)*s)*16777619u;return h;
}
static int insert_name(uint32_t *slots,size_t mask,uint8_t *data,uint32_t *count,const char *name,int add)
{
    size_t len=strlen(name);if(!len)return 0;if(len>50)return -1;
    size_t slot=hash_name(name)&mask;
    while(slots[slot]){
        if(!strcmp((const char *)data+(slots[slot]-1)*NAME_SIZE,name))return 0;
        slot=(slot+1)&mask;
    }
    slots[slot]=*count+1;
    if(add){uint8_t *row=data+(size_t)*count*NAME_SIZE;memset(row,0,NAME_SIZE);memcpy(row,name,len);put32(row+51,*count);put32(row+55,UINT32_MAX);row[59]=1;}
    ++*count;return 1;
}

static int prepare(const char *dir,const HistoricalNameRequest *requests,size_t count,char *error,size_t room,int publish)
{
    static const char *files[]={"first_names.dat","second_names.dat","common_names.dat"};
    if(count>PLAYER_IMPORT_MAX_PLAYERS||(!requests&&count)||!dir)return failure(error,room,"invalid historical name request");
    historical_names_release();cache_hit=cache_ready=0;if(!count)return 0;
    index_data=read_input(dir,"index.dat",&index_size);
    if(!index_data||index_size<8+22*67)return failure(error,room,"missing historical name index");
    uint32_t old_managers=get32(index_data+4);if(old_managers>16)return failure(error,room,"invalid manager reserve");
    uint8_t *inputs[3]={0};size_t input_sizes[3]={0};
    SeasonsSha sha;seasons_sha_init(&sha);
    const char version[]="historical-names-v1";seasons_sha_update(&sha,version,sizeof version);
    seasons_sha_update(&sha,index_data,index_size);
    for(int t=0;t<3;t++){
        inputs[t]=read_input(dir,files[t],&input_sizes[t]);
        if(!inputs[t]){for(int j=0;j<3;j++)free(inputs[j]);return failure(error,room,"missing name input");}
        uint8_t length[4];put32(length,(uint32_t)input_sizes[t]);seasons_sha_update(&sha,length,4);
        seasons_sha_update(&sha,inputs[t],input_sizes[t]);free(inputs[t]);inputs[t]=NULL;
    }
    for(size_t i=0;i<count;i++){
        const char *parts[]={requests[i].first,requests[i].last,requests[i].common};
        for(int j=0;j<3;j++){const char *v=parts[j]?parts[j]:"";seasons_sha_update(&sha,v,strlen(v)+1);}
    }
    char key[65];seasons_sha_hex(&sha,key);int total=0;
    uint8_t *cached[4]={0};size_t cached_sizes[4]={0};unsigned cached_changed=0;
    cache_hit=prepared_names_read(key,&cached_changed,&total,cached,cached_sizes);
    cache_ready=cache_hit;
    if(cache_hit){
        free(index_data);index_data=cached[0];index_size=cached_sizes[0];changed=cached_changed;
        for(int t=0;t<3;t++){free(inputs[t]);inputs[t]=NULL;names[t]=cached[t+1];names_size[t]=cached_sizes[t+1];}
        goto ready;
    }
    for(int table=0;table<3;table++){
        uint8_t *entry=NULL;
        for(int i=0;i<22;i++)if(get32(index_data+8+i*67+51)==(uint32_t)(13+table)){if(entry)return failure(error,room,"duplicate name index");entry=index_data+8+i*67;}
        if(!entry)return failure(error,room,"missing name table");
        uint32_t old=get32(entry+55),off=get32(entry+59);size_t size=0;
        uint8_t *source=read_input(dir,files[table],&size);
        if(!source||off||old>MAX_NAMES||size!=(size_t)old*NAME_SIZE){free(source);return failure(error,room,"invalid name file layout");}
        size_t cap=(size_t)old+count+old_managers;if(cap>MAX_NAMES){free(source);return failure(error,room,"too many historical names");}
        uint8_t *out=calloc(cap?cap:1,NAME_SIZE);size_t slots_n=1;
        while(slots_n<cap*2+1)slots_n*=2;
        uint32_t *slots=calloc(slots_n,sizeof *slots);
        if(!out||!slots){free(source);free(out);free(slots);return failure(error,room,"no memory for historical names");}
        memcpy(out,source,size);free(source);
        /* Existing duplicate strings keep their first canonical row; every original ID remains unchanged. */
        for(uint32_t i=0;i<old;i++){
            if(!memchr(out+(size_t)i*NAME_SIZE,0,51)){free(out);free(slots);return failure(error,room,"unterminated original name");}
            const char *s=(const char *)out+(size_t)i*NAME_SIZE;if(!*s)continue;
            size_t at=hash_name(s)&(slots_n-1);while(slots[at]&&strcmp((const char *)out+(slots[at]-1)*NAME_SIZE,s))at=(at+1)&(slots_n-1);
            if(!slots[at])slots[at]=i+1;
        }
        uint32_t used=old;
        for(size_t i=0;i<count;i++){
            const char *s=table==0?requests[i].first:table==1?requests[i].last:requests[i].common;
            int n=insert_name(slots,slots_n-1,out,&used,s?s:"",1);
            if(n<0){free(out);free(slots);return failure(error,room,"historical name exceeds 50 bytes");}total+=n;
        }
        free(slots);
        if(used==old){free(out);continue;}
        for(uint32_t i=0;i<old_managers;i++){uint8_t *row=out+(size_t)(used+i)*NAME_SIZE;put32(row+51,used+i);put32(row+55,UINT32_MAX);row[59]=1;}
        used+=old_managers;names[table]=out;names_size[table]=(size_t)used*NAME_SIZE;
        put32(entry+55,used);changed|=1u<<table;
    }
    {
        uint8_t *blocks[]={index_data,names[0],names[1],names[2]};
        size_t sizes[]={index_size,names_size[0],names_size[1],names_size[2]};
        cache_ready=prepared_names_write(key,changed,total,blocks,sizes);
        if(!cache_ready)
            fprintf(stderr,"recomp: database preparation: cannot persist names; using prepared memory\n");
    }
ready:
    if(!changed){historical_names_release();return 0;}
    if(!publish)return total;
    fprintf(stderr,"recomp: database preparation: %s historical names\n",cache_hit?"reused prepared":cache_ready?"built and cached":"built (not persisted)");
    char path[1600];
    if(strlen(dir)+32>=sizeof path)return failure(error,room,"historical database path too long");
    snprintf(path,sizeof path,"%s/index.dat",dir);win_memory_file(path,index_data,index_size);
    for(int i=0;i<3;i++)if(changed&(1u<<i)){snprintf(path,sizeof path,"%s/%s",dir,files[i]);win_memory_file(path,names[i],names_size[i]);}
    return total;
}

void historical_names_after_load(void)
{
    if(!changed)return;
    static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u};
    static const uint32_t counts[]={0xae2398u,0xae239cu,0xae23a0u};
    uint32_t staff=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
    if(!staff||n<16)return;
    for(int table=0;table<3;table++)if(changed&(1u<<table)){
        uint32_t names_base=rd32(g_mem,bases[table]),names_count=rd32(g_mem,counts[table]);
        if(!names_base||names_count<16)continue;
        for(uint32_t i=1;i<=16;i++)wr32(g_mem,staff+(n-i)*110+4+table*4,names_base+(names_count-i)*NAME_SIZE);
    }
}

int historical_names_prepare(const char *dir,const HistoricalNameRequest *r,size_t n,char *e,size_t z)
{return prepare(dir,r,n,e,z,1);}
int historical_names_prebuild(const char *dir,const HistoricalNameRequest *r,size_t n,char *e,size_t z)
{int result=prepare(dir,r,n,e,z,0);if(result>=0 && !cache_ready)result=failure(e,z,"cannot save prepared name tables");historical_names_release();return result;}
