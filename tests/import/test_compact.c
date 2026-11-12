/* Exercise the production compaction job, simulating NTFS allocation only. */
#define _POSIX_C_SOURCE 200809L
#define host_compress_file test_compress_file
#include "../../src/recomp_rt/win/player_import.c"
#undef host_compress_file
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
static unsigned calls;static int outcome=1;
int test_compress_file(const char *path,uint64_t *before,uint64_t *after)
{
 assert(strstr(path,"catalog-")||strstr(path,"players-")||strstr(path,"database.csv")||strstr(path,"correzioni.csv"));calls++;
 if(before)*before=5ull*1024*1024*1024;if(after)*after=1024ull*1024*1024;return outcome;
}
int main(void)
{
 char dir[]="/tmp/gold-compact-XXXXXX",path[1800],report[4096];assert(mkdtemp(dir));setenv("RECOMP_PLAYER_IMPORT_DIR",dir,1);
 const char *names[]={"catalog-0000000000000001.dat","catalog-0000000000000002.dat","players-0000000000000001.bin","players-0000000000000002.bin","database.csv","correzioni.csv","current","save.sav","original.zip","catalog-not-a-generation.dat"};
 for(unsigned i=0;i<sizeof names/sizeof *names;i++){snprintf(path,sizeof path,"%s/%s",dir,names[i]);FILE *f=fopen(path,"wb");assert(f);assert(fwrite("unchanged",1,9,f)==9);fclose(f);}
 assert(player_import_compact(report,sizeof report));assert(calls==6);assert(strstr(report,"24576.0 MiB liberati")&&strstr(report,"Dimensioni su disco"));
 for(unsigned i=0;i<sizeof names/sizeof *names;i++){snprintf(path,sizeof path,"%s/%s",dir,names[i]);FILE *f=fopen(path,"rb");char data[10]={0};assert(f&&fread(data,1,9,f)==9&&fgetc(f)==EOF);fclose(f);assert(!strcmp(data,"unchanged"));}
 outcome=0;assert(!player_import_compact(report,sizeof report));assert(strstr(report,"non disponibile"));
 outcome=-1;assert(!player_import_compact(report,sizeof report));assert(strstr(report,"6 non completati"));
 snprintf(path,sizeof path,"%s/import.lock",dir);intptr_t lock=import_lock(path);assert(lock!=-1);unsigned before=calls;assert(!player_import_compact(report,sizeof report));assert(calls==before&&strstr(report,"gia in corso"));import_unlock(lock);
 HostDir *entries=host_opendir(dir);assert(entries);const char *name;while((name=host_readdir(entries))){if(!strcmp(name,".")||!strcmp(name,".."))continue;snprintf(path,sizeof path,"%s/%s",dir,name);assert(!host_unlink(path));}host_closedir(entries);assert(!rmdir(dir));
 puts("PASS: compaction includes both backups and CSV, excludes saves/ZIPs, 64-bit allocation, unsupported/failure/lock and unchanged file contents");return 0;
}
