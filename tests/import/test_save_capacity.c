/* Regression: a valid catalogue above 400000 must commit and reload intact.
 * Exercise the transaction itself, rather than constructing 400001 ZIP staff. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
static size_t bounded_write(const void *p,size_t size,size_t count,FILE *f);
#define fwrite bounded_write
#include "../../src/recomp_rt/win/player_import.c"
#undef fwrite
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <sys/stat.h>
static size_t largest_write,written_before_fault;
static int simulate_disk_full;
static size_t bounded_write(const void *p,size_t size,size_t count,FILE *f)
{
 size_t bytes=size*count;assert(bytes<=1024u*1024u);
 if(bytes>largest_write)largest_write=bytes;
 if(simulate_disk_full&&written_before_fault+bytes>2u*1024u*1024u){errno=ENOSPC;return 0;}
 if(simulate_disk_full)written_before_fault+=bytes;
 return fwrite(p,size,count,f);
}
int main(void)
{
 char dir[]="/tmp/gold-import-capacity-XXXXXX";assert(mkdtemp(dir));assert(!setenv("RECOMP_PLAYER_IMPORT_DIR",dir,1));
 Catalog c={0};c.n=c.cap=400001;c.p=calloc(c.n,sizeof *c.p);assert(c.p);
 for(uint32_t i=0;i<c.n;i++){
  Person *p=c.p+i;p->b[0]=1;p->b[1]=(uint8_t)(i>>24);p->b[2]=(uint8_t)(i>>16);p->b[3]=(uint8_t)(i>>8);p->b[4]=(uint8_t)i;
  strcpy((char *)p->b+32,"Name");strcpy((char *)p->b+84,"Surname");put16(p->b+188,2000);strcpy((char *)p->b+300,"England");put32(p->b+444,FREE_AGENT);p->b[430]='F';p->b[431]='A';
 }
 uint32_t ready=0;assert(save_catalog(dir,&c,&ready));assert(ready==400001);assert(valid_pack(&c));
 char previous[17];assert(current(dir,previous)==1);
 assert(largest_write==1024u*1024u);
 simulate_disk_full=1;assert(!save_catalog(dir,&c,&ready));simulate_disk_full=0;
 char unchanged[17];assert(current(dir,unchanged)==1&&!strcmp(unchanged,previous));assert(valid_pack(&c));
 Catalog loaded={0};assert(load_catalog(dir,&loaded));assert(loaded.n==c.n);assert(!memcmp(loaded.p,c.p,(size_t)c.n*sizeof *c.p));catalog_free(&loaded);
 /* A blocked manifest must retain the entire committed generation and expose
  * the failing stage/path, including when the catalogue is large. */
 char path[1800];snprintf(path,sizeof path,"%s/current.tmp",dir);assert(!mkdir(path,0700));
 assert(!save_catalog(dir,&c,&ready));assert(strstr(save_error,"indice temporaneo")&&strstr(save_error,"current.tmp"));
 char after[17];assert(current(dir,after)==1);assert(!strcmp(after,previous));assert(valid_pack(&c));
 assert(!rmdir(path));HostDir *entries=host_opendir(dir);assert(entries);const char *name;
 while((name=host_readdir(entries))){if(!strcmp(name,".")||!strcmp(name,".."))continue;snprintf(path,sizeof path,"%s/%s",dir,name);assert(!host_unlink(path));}host_closedir(entries);assert(!rmdir(dir));catalog_free(&c);
 puts("PASS: 400001-player commit, bounded 1 MiB writes, mid-write disk failure, CRC/reload and atomic rollback");return 0;
}
