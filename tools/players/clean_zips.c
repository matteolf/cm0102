/* Copy the original compressed streams; remove only entries the native player
 * importer never reads. No recompression or change to database table bytes. */
#include "clean_zips.h"
#include "seasons_zip.h"
#include "../host.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
static const char *tables[]={"index.dat","staff.dat","club.dat","nation.dat","first_names.dat","second_names.dat","common_names.dat","staff_history.dat"};
typedef struct {int entry;char name[260];uint32_t offset;unsigned flags;} Kept;
static unsigned u16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static uint32_t u32(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void p16(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void p32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static int seek_to(FILE *f,uint64_t at){
#ifdef _WIN32
 return _fseeki64(f,(int64_t)at,SEEK_SET)==0;
#else
 return fseeko(f,(off_t)at,SEEK_SET)==0;
#endif
}
static int which(const char *name,const char **base)
{const char *p=strrchr(name,'/');*base=p?p+1:name;for(int i=0;i<8;i++)if(!strcasecmp(*base,tables[i]))return i;return -1;}
static int safe_path(const char *s)
{
 if(!*s||*s=='/'||strchr(s,':'))return 0;
 for(const char *p=s;*p;){const char *q=strchr(p,'/');if(!q)q=p+strlen(p);
  if(q-p==2&&p[0]=='.'&&p[1]=='.')return 0;p=*q?q+1:q;
 }return 1;
}
static int clean_one(const char *source,const char *target)
{
 SeasonsZip z;char error[400],temporary[2200],verify[2200];FILE *out=NULL;Kept *keep=NULL;int count=0,ok=0;
 if(seasons_zip_open(&z,source,error,sizeof error)){fprintf(stderr,"ZIP rifiutato: %s: %s\n",source,error);return 0;}
 snprintf(temporary,sizeof temporary,"%s.tmp",target);snprintf(verify,sizeof verify,"%s.verify",target);
 keep=calloc(z.count?z.count:1,sizeof *keep);if(!keep)goto done;
 for(int i=0;i<z.count;i++)for(char *p=z.e[i].name;*p;p++)if(*p=='\\')*p='/';
 for(int i=0;i<z.count;i++){
  const char *base;if(z.e[i].is_dir||which(z.e[i].name,&base)!=0)continue;
  size_t prefix=(size_t)(base-z.e[i].name);int ids[8];for(int k=0;k<8;k++)ids[k]=-1;
  for(int j=0;j<z.count;j++){
   const char *other;int k=which(z.e[j].name,&other);if(z.e[j].is_dir||k<0||(size_t)(other-z.e[j].name)!=prefix||strncasecmp(z.e[i].name,z.e[j].name,prefix))continue;
   if(!safe_path(z.e[j].name)){fprintf(stderr,"Percorso ZIP non valido: %s\n",source);goto done;}
   if(ids[k]>=0){fprintf(stderr,"Tabelle duplicate: %s\n",source);goto done;}ids[k]=j;
  }
  for(int k=0;k<6;k++)if(ids[k]<0){fprintf(stderr,"Database incompleto in %s: manca %s\n",source,tables[k]);goto done;}
  for(int k=0;k<8;k++)if(ids[k]>=0){
   if(count>=65535)goto done;keep[count].entry=ids[k];snprintf(keep[count].name,sizeof keep[count].name,"%s",z.e[ids[k]].name);count++;
  }
 }
 if(!count){fprintf(stderr,"Nessun database completo in %s\n",source);goto done;}
 out=host_fopen(temporary,"wb");if(!out)goto done;uint64_t written=0;
 for(int i=0;i<count;i++){
  SeasonsZipEntry *e=z.e+keep[i].entry;
  /* Validate uncompressed data and CRC before publishing the cleaned copy. */
  if(seasons_zip_extract(&z,keep[i].entry,verify,NULL,error,sizeof error)){fprintf(stderr,"Tabella non valida: %s\n",error);goto done;}
  host_unlink(verify);uint8_t original[30];
  if(!seek_to(z.f,e->header)||fread(original,1,30,z.f)!=30||u32(original)!=0x04034b50u)goto done;
  if(e->size>UINT32_MAX||e->csize>UINT32_MAX||written>UINT32_MAX)goto done;
  keep[i].offset=(uint32_t)written;keep[i].flags=u16(original+6)&0x800u;size_t n=strlen(keep[i].name);uint8_t h[30]={0};
  p32(h,0x04034b50u);p16(h+4,20);p16(h+6,keep[i].flags);p16(h+8,e->method);p16(h+12,0x21);p32(h+14,e->crc);p32(h+18,(uint32_t)e->csize);p32(h+22,(uint32_t)e->size);p16(h+26,(unsigned)n);
  if(fwrite(h,1,30,out)!=30||fwrite(keep[i].name,1,n,out)!=n||!seek_to(z.f,e->header+30u+u16(original+26)+u16(original+28)))goto done;
  uint64_t left=e->csize;uint8_t buffer[65536];
  while(left){size_t bytes=left>sizeof buffer?sizeof buffer:(size_t)left;if(fread(buffer,1,bytes,z.f)!=bytes||fwrite(buffer,1,bytes,out)!=bytes)goto done;left-=bytes;}
  written+=30u+n+e->csize;
 }
 if(written>UINT32_MAX)goto done;uint32_t central=(uint32_t)written;
 for(int i=0;i<count;i++){
  SeasonsZipEntry *e=z.e+keep[i].entry;size_t n=strlen(keep[i].name);uint8_t h[46]={0};
  p32(h,0x02014b50u);p16(h+4,20);p16(h+6,20);p16(h+8,keep[i].flags);p16(h+10,e->method);p16(h+14,0x21);p32(h+16,e->crc);p32(h+20,(uint32_t)e->csize);p32(h+24,(uint32_t)e->size);p16(h+28,(unsigned)n);p32(h+42,keep[i].offset);
  if(fwrite(h,1,46,out)!=46||fwrite(keep[i].name,1,n,out)!=n)goto done;written+=46u+n;
 }
 if(written>UINT32_MAX)goto done;uint8_t end[22]={0};p32(end,0x06054b50u);p16(end+8,count);p16(end+10,count);p32(end+12,(uint32_t)written-central);p32(end+16,central);
 if(fwrite(end,1,22,out)!=22||fflush(out)||host_sync(out))goto done;
 {int closed=fclose(out);out=NULL;if(closed||host_replace(temporary,target))goto done;}
 printf("ZIP pulito: %s (%d tabelle; originali conservati)\n",target,count);ok=1;
done:
 if(out)fclose(out);host_unlink(verify);if(!ok)host_unlink(temporary);free(keep);seasons_zip_close(&z);return ok;
}
int player_zip_clean_folder(const char *source,char *output,size_t room)
{
 if((size_t)snprintf(output,room,"%s/ZIP-alleggeriti",source)>=room)return 0;
 if(host_mkdir(output)&&errno!=EEXIST)return 0;
 HostDir *d=host_opendir(source);if(!d)return 0;const char *name;unsigned processed=0,failed=0;
 while((name=host_readdir(d))){size_t n=strlen(name);if(n<4||strcasecmp(name+n-4,".zip"))continue;
  char from[2200],to[2200];if((size_t)snprintf(from,sizeof from,"%s/%s",source,name)>=sizeof from||(size_t)snprintf(to,sizeof to,"%s/%s",output,name)>=sizeof to){failed++;continue;}
  if(clean_one(from,to))processed++;else failed++;
 }
 host_closedir(d);printf("Pulizia ZIP: %u completati, %u non completati. Cartella: %s\n",processed,failed,output);return processed&&!failed;
}
