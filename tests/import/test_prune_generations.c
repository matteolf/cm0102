#define _POSIX_C_SOURCE 200809L
#include "../../src/recomp_rt/win/player_import.c"
#include <assert.h>
int main(void)
{
 char dir[]="/tmp/gold-prune-XXXXXX",report[1000],old[17],now[17],path[1800];assert(mkdtemp(dir));setenv("RECOMP_PLAYER_IMPORT_DIR",dir,1);
 Catalog c={0};c.n=c.cap=1;c.p=calloc(1,sizeof *c.p);assert(c.p);c.p->b[0]=1;
 strcpy((char *)c.p->b+32,"Test");strcpy((char *)c.p->b+84,"Surname");put16(c.p->b+188,2000);put32(c.p->b+444,FREE_AGENT);
 uint32_t ready;assert(save_catalog(dir,&c,&ready));assert(current(dir,old)==1);
 assert(save_catalog(dir,&c,&ready));assert(current(dir,now)==1);assert(strcmp(old,now));
 snprintf(path,sizeof path,"%s/catalog-%s.dat",dir,old);assert(!access(path,F_OK));
 char active[1800];snprintf(active,sizeof active,"%s/players-%s.bin",dir,now);
 FILE *f=host_fopen(active,"r+b");assert(f);assert(!fseek(f,24,SEEK_SET));fputc('X',f);fclose(f);
 assert(!player_import_prune_obsolete(report,sizeof report));assert(!access(path,F_OK));
 f=host_fopen(active,"r+b");assert(f);assert(!fseek(f,24,SEEK_SET));fputc(1,f);fclose(f);
 snprintf(active,sizeof active,"%s/catalog-%s.dat",dir,now);f=host_fopen(active,"r+b");assert(f);assert(!fseek(f,32,SEEK_SET));fputc('X',f);fclose(f);
 assert(!player_import_prune_obsolete(report,sizeof report));assert(!access(path,F_OK));
 f=host_fopen(active,"r+b");assert(f);assert(!fseek(f,32,SEEK_SET));fputc(1,f);fclose(f);
 const char *preserved[]={"correzioni.csv","database.csv","save.sav","source.zip","catalog-custom.dat"};
 for(unsigned i=0;i<sizeof preserved/sizeof *preserved;i++){snprintf(path,sizeof path,"%s/%s",dir,preserved[i]);f=host_fopen(path,"wb");assert(f);fputs("keep",f);fclose(f);}
 snprintf(path,sizeof path,"%s/import.lock",dir);intptr_t lock=import_lock(path);assert(lock!=-1);
 assert(!player_import_prune_obsolete(report,sizeof report));import_unlock(lock);
 assert(player_import_prune_obsolete(report,sizeof report));
 snprintf(path,sizeof path,"%s/catalog-%s.dat",dir,old);assert(access(path,F_OK));
 snprintf(path,sizeof path,"%s/players-%s.bin",dir,old);assert(access(path,F_OK));
 for(unsigned i=0;i<sizeof preserved/sizeof *preserved;i++){snprintf(path,sizeof path,"%s/%s",dir,preserved[i]);assert(!access(path,F_OK));}
 catalog_free(&c);assert(load_catalog(dir,&c)&&valid_pack(&c));catalog_free(&c);
 HostDir *d=host_opendir(dir);const char *name;while((name=host_readdir(d))){if(!strcmp(name,".")||!strcmp(name,".."))continue;snprintf(path,sizeof path,"%s/%s",dir,name);assert(!host_unlink(path));}host_closedir(d);assert(!rmdir(dir));
 puts("PASS: obsolete generations removed only after CRC validation; lock and user files preserved");
}
