#include "player_import.h"
#include "seasons_zip.h"
#include "../host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned get32(const unsigned char *p){return p[0]|(unsigned)p[1]<<8|(unsigned)p[2]<<16|(unsigned)p[3]<<24;}
int main(int argc,char **argv)
{
 assert(argc==2);char dir[200];snprintf(dir,sizeof dir,"/tmp/gold-import-test-%llu",(unsigned long long)host_unix_time_us());setenv("RECOMP_PLAYER_IMPORT_DIR",dir,1);
 assert(!player_import_pack_path());char report[1024];const char *paths[]={argv[1]};
 assert(player_import_archives(paths,1,report,sizeof report));puts(report);const char *pack=player_import_pack_path();assert(pack);
 char first[1800];snprintf(first,sizeof first,"%s",pack);FILE *f=fopen(pack,"rb");assert(f);unsigned char h[24];assert(fread(h,1,24,f)==24);assert(!memcmp(h,"BOSINPK1",8));unsigned n=get32(h+12);assert(n>100000&&n<150000);assert(get32(h+16)==432);
 unsigned char row[432],previous[32]={0};unsigned crc=0,messi=0;
 for(unsigned i=0;i<n;i++){assert(fread(row,1,432,f)==432);assert(memcmp(previous,row,32)<0);memcpy(previous,row,32);crc=seasons_crc32(crc,row,432);
  if(!strcmp((char *)row+32,"Lionel")&&!strcmp((char *)row+84,"Messi")){assert(!strcmp((char *)row+196,"F.C. Barcelona"));assert((row[188]|row[189]<<8)==1987);messi++;}
 }
 assert(crc==get32(h+20)&&messi==1&&fgetc(f)==EOF);fclose(f);
 assert(player_import_archives(paths,1,report,sizeof report));assert(strstr(report,"0 ZIP aggiunti, 1 gia presenti"));assert(!strcmp(first,player_import_pack_path()));
 const char *invalid[]={"/tmp/nonexistent-gold-database.zip"};assert(!player_import_archives(invalid,1,report,sizeof report));assert(!strcmp(first,player_import_pack_path()));
 puts("native sample import, sorted identities, CRC, Messi, deduplication and rollback passed");return 0;
}
