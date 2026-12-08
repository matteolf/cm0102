#define _POSIX_C_SOURCE 200809L
#include "win.h"
#include "host.h"
#include "historical_names.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>

uint8_t *g_mem;
static uint8_t source_index[8+22*67],source_first[17*60],source_last[17*60],source_common[17*60];
static const uint8_t *registered[4];static size_t sizes[4];static int registrations;
int season_records_merged(int i,const char **name,const uint8_t **data,size_t *size)
{
 static const char *const names[]={"index.dat","first_names.dat","second_names.dat","common_names.dat"};
 const uint8_t *blocks[]={source_index,source_first,source_last,source_common};
 if(i<0||i>=4)return 0;*name=names[i];*data=blocks[i];*size=i?sizeof source_first:sizeof source_index;return 1;
}
void win_memory_file(const char *path,const uint8_t *data,size_t size)
{
 unsigned k=strstr(path,"first_names")?1:strstr(path,"second_names")?2:strstr(path,"common_names")?3:0;
 assert(!registered[k]);registered[k]=data;sizes[k]=size;registrations++;
}
int main(void)
{
    char cache[]="/tmp/gold-prepared-names-XXXXXX";assert(mkdtemp(cache));
    assert(!setenv("RECOMP_PREPARED_DIR",cache,1));
 wr32(source_index,4,16);
 for(int i=0;i<22;i++){
  uint8_t *entry=source_index+8+i*67;wr32(entry,51,i);wr32(entry,63,1);
  if(i>=13&&i<=15)wr32(entry,55,17);
 }
 for(unsigned i=0;i<17;i++){wr32(source_first,i*60+51,i);wr32(source_last,i*60+51,i);wr32(source_common,i*60+51,i);}
 strcpy((char *)source_first,"Existing");strcpy((char *)source_last,"Player");
 HistoricalNameRequest requests[]={{"Francesco","Camarda",""},{"Existing","Player",""},{"Francesco","Camarda",""}};
 char error[128];assert(historical_names_prepare("/not-used/merged-input",requests,3,error,sizeof error)==2);assert(registrations==3);assert(!registered[3]);
 assert(sizes[1]==34*60&&sizes[2]==34*60);assert(rd32(registered[0],8+13*67+55)==34);assert(rd32(registered[0],8+14*67+55)==34);
 assert(!memcmp(source_first,registered[1],17*60));assert(!strcmp((char *)registered[1]+17*60,"Francesco"));assert(rd32(registered[1],17*60+51)==17);assert(rd32(registered[1],17*60+55)==UINT32_MAX);
 for(unsigned i=18;i<34;i++)assert(!registered[1][i*60]&&rd32(registered[1],i*60+51)==i);
 assert(rd32(source_index,8+13*67+55)==17); /* merged/disk source unchanged */
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae23bc,0x100000);wr32(g_mem,0xae2364,40);
 wr32(g_mem,0xae23f0,0x200000);wr32(g_mem,0xae2398,34);wr32(g_mem,0xae23f4,0x210000);wr32(g_mem,0xae239c,34);
 historical_names_after_load();for(unsigned i=1;i<=16;i++){assert(rd32(g_mem,0x100000+(40-i)*110+4)==0x200000+(34-i)*60);assert(rd32(g_mem,0x100000+(40-i)*110+8)==0x210000+(34-i)*60);}
 assert(!historical_names_cache_hit());
 char cache_file[1600]="";HostDir *d=host_opendir(cache);assert(d);const char *entry;
 while((entry=host_readdir(d)))if(strstr(entry,".bin"))snprintf(cache_file,sizeof cache_file,"%s/%s",cache,entry);
 host_closedir(d);assert(cache_file[0]);
 uint8_t *expected[4]={0};size_t expected_sizes[4];
 for(int i=0;i<4;i++){expected_sizes[i]=sizes[i];if(sizes[i]){expected[i]=malloc(sizes[i]);memcpy(expected[i],registered[i],sizes[i]);}}
 historical_names_release();memset(registered,0,sizeof registered);memset(sizes,0,sizeof sizes);registrations=0;
 assert(historical_names_prebuild("/not-used/merged-input",requests,3,error,sizeof error)==2);
 assert(historical_names_cache_hit() && !registrations); /* no guest overlays on the prepare worker */
 assert(historical_names_prepare("/not-used/merged-input",requests,3,error,sizeof error)==2);
 assert(historical_names_cache_hit() && registrations==3);
 for(int i=0;i<4;i++){assert(sizes[i]==expected_sizes[i]);if(sizes[i])assert(!memcmp(registered[i],expected[i],sizes[i]));}
 historical_names_release();memset(registered,0,sizeof registered);registrations=0;
 source_first[0]='N';
 assert(historical_names_prepare_parallel("/not-used/merged-input",requests,3,error,sizeof error,2)>=2);
 assert(!historical_names_cache_hit());source_first[0]='E';
 historical_names_release();memset(registered,0,sizeof registered);registrations=0;
 HistoricalNameRequest different[]={{"Other","Player",""}};
 assert(historical_names_prepare("/not-used/merged-input",different,1,error,sizeof error)==1 && !historical_names_cache_hit());
 historical_names_release();memset(registered,0,sizeof registered);registrations=0;
 FILE *bad=fopen(cache_file,"r+b");assert(bad);assert(!fseek(bad,100,SEEK_SET));fputc(0xff,bad);assert(!fclose(bad));
 assert(historical_names_prepare_parallel("/not-used/merged-input",requests,3,error,sizeof error,3)==2 && !historical_names_cache_hit());
 for(int i=0;i<4;i++)if(expected_sizes[i])assert(!memcmp(registered[i],expected[i],expected_sizes[i]));
 historical_names_release();memset(registered,0,sizeof registered);registrations=0;
 assert(historical_names_prepare("/not-used/merged-input",requests,3,error,sizeof error)==2 && historical_names_cache_hit());
 historical_names_release();
 d=host_opendir(cache);assert(d);while((entry=host_readdir(d)))if(strcmp(entry,".")&&strcmp(entry,"..")){char path[1600];snprintf(path,sizeof path,"%s/%s",cache,entry);assert(!host_unlink(path));}host_closedir(d);assert(!rmdir(cache));
 for(int i=0;i<4;i++)free(expected[i]);free(g_mem);
 puts("PASS canonical names and persistent preparation: cache reuse, worker isolation, exact-input invalidation and corrupt-cache rebuild");return 0;
}
