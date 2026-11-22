#define _POSIX_C_SOURCE 200809L
#include "../../src/recomp_rt/win/player_import.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
static Person person(const char *first,unsigned year,unsigned day)
{
 Person p={0};strcpy((char *)p.b+32,first);strcpy((char *)p.b+84,"Surname");strcpy((char *)p.b+300,"England");put16(p.b+188,year);put16(p.b+190,day);put32(p.b+432,20080101);put32(p.b+444,FREE_AGENT);p.b[430]='F';p.b[431]='A';assert(identity(&p));return p;
}
int main(void)
{
 char dir[]="/tmp/gold-prepare-XXXXXX",report[2048],path[1800];assert(mkdtemp(dir));setenv("RECOMP_PLAYER_IMPORT_DIR",dir,1);
 Catalog c={0};c.n=c.cap=3;c.p=calloc(c.n,sizeof *c.p);assert(c.p);c.ns=1;c.sources=calloc(1,32);c.meta=calloc(1,sizeof *c.meta);assert(c.sources&&c.meta);strcpy((char *)c.meta->filename,"Legacy.zip");
 Person old=person("Old",1979,364),boundary=person("Boundary",1980,0),fixed=person("Corrected",1980,0),raw=person("Corrected",1979,364);
 c.p[0]=old;c.p[1]=boundary;c.p[2]=fixed;qsort(c.p,c.n,sizeof *c.p,person_cmp);
 assert(issue_add(&c,c.sources,"Data/",1,"",&old));put32(c.issues[0].state,3);
 assert(issue_add(&c,c.sources,"Data/",2,"",&boundary));put32(c.issues[1].state,3);
 assert(issue_add(&c,c.sources,"CSV",UINT32_MAX,"",&boundary));c.issues[2].corrected=person("Boundary",1970,100);put32(c.issues[2].state,1);
 assert(issue_add(&c,c.sources,"Data/",3,"",&raw));c.issues[3].corrected=fixed;put32(c.issues[3].state,1);
 uint32_t ready;assert(save_catalog(dir,&c,&ready));assert(ready==3);catalog_free(&c);
 assert(player_import_prepare_catalog(report,sizeof report));assert(strstr(report,"Pulizia"));
 assert(load_catalog(dir,&c));assert(c.n==3&&c.ni==2&&c.ns==1);assert(valid_pack(&c));unsigned old_kept=0,manual_kept=0;for(uint32_t i=0;i<c.n;i++){old_kept+=u16(c.p[i].b+188)==1979;manual_kept+=u16(c.p[i].b+188)==1970;}assert(old_kept==1&&manual_kept==1);
 int correction=0;for(uint32_t i=0;i<c.ni;i++)if(u32(c.issues[i].state)==1&&u16(c.issues[i].original.b+188)==1979){assert(u16(c.issues[i].corrected.b+188)==1980);correction++;}assert(correction==1);catalog_free(&c);
 char before[17],after[17];assert(current(dir,before)==1);assert(player_import_prepare_catalog(report,sizeof report));assert(current(dir,after)==1&&!strcmp(before,after));
 HostDir *entries=host_opendir(dir);assert(entries);const char *name;while((name=host_readdir(entries))){if(!strcmp(name,".")||!strcmp(name,".."))continue;snprintf(path,sizeof path,"%s/%s",dir,name);assert(!host_unlink(path));}host_closedir(entries);assert(!rmdir(dir));
 puts("PASS: legacy catalogue cleanup, historical births admitted, preserved valid correction, old manual overlay removed, idempotent prepare");return 0;
}
