#define _GNU_SOURCE
#include "host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../tools/players/repair_career_clubs.inc"
int main(void)
{
 char root[]="/tmp/gold-career-clubs-XXXXXX",path[2040],result[2048];assert(mkdtemp(root));
 snprintf(path,sizeof path,"%s/HistoricalCareers",root);assert(!host_mkdir(path));
 snprintf(path,sizeof path,"%s/catalog-club-aliases.tsv",root);FILE *f=fopen(path,"wb");assert(f);fputs("Milan (R3)\tItaly\tMilan\n",f);assert(!fclose(f));
 const char *before="# GOLDCAREERS1\nPlayer\t1980\t0\tItaly\t20010101\t20050101\tMilan (R3)\tItaly\nOther\t1981\t1\tUSA\t20020101\t20060101\tMilan (R3)\tUSA\nBayernPlayer\t1984\t2\tGermany\t20030101\t20060101\tBayern Monaco\tGermania\nReserve\t1985\t3\tGermany\t20030101\t20060101\tBayern Munich II\tGermany\n";
 snprintf(path,sizeof path,"%s/HistoricalCareers/careers.tsv",root);f=fopen(path,"wb");assert(f);fputs(before,f);assert(!fclose(f));
 assert(repair_career_clubs(root));f=fopen(path,"rb");assert(f);size_t n=fread(result,1,sizeof result-1,f);result[n]=0;fclose(f);
 assert(strstr(result,"20050101\tMilan\tItaly")&&strstr(result,"Milan (R3)\tUSA"));
 assert(strstr(result,"20060101\tBayern Munich\tGermany")&&strstr(result,"Bayern Munich II\tGermany"));
 char backup[2080];snprintf(backup,sizeof backup,"%s.before-club-catalog",path);f=fopen(backup,"rb");assert(f);char saved[2048];n=fread(saved,1,sizeof saved-1,f);saved[n]=0;fclose(f);assert(!strcmp(saved,before));
 assert(repair_career_clubs(root));f=fopen(path,"rb");assert(f);n=fread(saved,1,sizeof saved-1,f);saved[n]=0;fclose(f);assert(!strcmp(saved,result));
 host_unlink(path);host_unlink(backup);snprintf(path,sizeof path,"%s/catalog-club-aliases.tsv",root);host_unlink(path);snprintf(path,sizeof path,"%s/HistoricalCareers",root);host_rmdir(path);host_rmdir(root);
 puts("Career club transaction: exact nation, dates preserved, backup and idempotence passed");
}
