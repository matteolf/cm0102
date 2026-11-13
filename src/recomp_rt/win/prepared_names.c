#include "prepared_names.h"
#include "../host.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <fcntl.h>

static unsigned get32(const unsigned char *p)
{return (unsigned)p[0]|(unsigned)p[1]<<8|(unsigned)p[2]<<16|(unsigned)p[3]<<24;}
static void put32(unsigned char *p,unsigned x)
{for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(x>>(i*8));}
static int path_for(const char *key,char *path,size_t room)
{
 char folder[1400];const char *override=getenv("RECOMP_PREPARED_DIR");
 if(override && !strcmp(override,"off"))return 0;
 if(override&&*override){if(strlen(override)>=sizeof folder)return 0;strcpy(folder,override);}
 else{char user[1100];if(!host_user_dir(user,sizeof user))return 0;
  if(snprintf(folder,sizeof folder,"%s/PreparedDatabases",user)>=(int)sizeof folder)return 0;}
 /* User directory normally exists; create parents for portable/test locations. */
 char parent[1400];strcpy(parent,folder);
 for(char *p=parent+1;*p;p++)if(*p=='/'||*p=='\\'){
  if(p==parent+2 && parent[1]==':')continue;
  char c=*p;*p=0;if(host_mkdir(parent)&&errno!=EEXIST){*p=c;return 0;}*p=c;
 }
 if(host_mkdir(folder)&&errno!=EEXIST)return 0;
 return snprintf(path,room,"%s/names-v1-%s.bin",folder,key)<(int)room;
}
int prepared_names_read(const char key[65],unsigned *changed,int *added,
                        unsigned char *blocks[4],size_t sizes[4])
{
 char path[1600];if(!path_for(key,path,sizeof path))return 0;
 FILE *f=host_fopen(path,"rb");
 if(!f&&!getenv("RECOMP_PREPARED_DIR")){
  char exe[1400];if(host_program_path(exe,sizeof exe)){
   char *slash=strrchr(exe,'/');if(!slash)slash=strrchr(exe,'\\');
   if(slash){int helper=!strcasecmp(slash+1,"add from downloaded database.exe");*slash=0;if(snprintf(path,sizeof path,"%s/%sPlayerData/PreparedDatabases/names-v1-%s.bin",exe,helper?"":"game/",key)<(int)sizeof path)f=host_fopen(path,"rb");}
  }
 }
 if(!f)return 0;
 unsigned char header[96];unsigned char *data[4]={0};size_t lengths[4]={0};int ok=0;
 if(fread(header,1,sizeof header,f)!=sizeof header || memcmp(header,"GLDPREP1",8) || memcmp(header+8,key,64))goto done;
 unsigned bits=get32(header+72),total=get32(header+76);
 if(bits>7 || total>1200000u)goto done;
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,header,sizeof header);
 for(unsigned i=0;i<4;i++){
  lengths[i]=get32(header+80+i*4);
  if((i==0 && (lengths[i]<8+22*67 || lengths[i]>1000000u)) ||
     (i && (lengths[i]>60000000u || lengths[i]%60 || !!lengths[i]!=!!(bits&(1u<<(i-1))))))goto done;
  if(!lengths[i])continue;
  data[i]=malloc(lengths[i]);if(!data[i] || fread(data[i],1,lengths[i],f)!=lengths[i])goto done;
  seasons_sha_update(&sha,data[i],lengths[i]);
 }
 char wanted[65],stored[64];seasons_sha_hex(&sha,wanted);
 if(fread(stored,1,64,f)!=64 || memcmp(stored,wanted,64) || fgetc(f)!=EOF || ferror(f))goto done;
 for(unsigned i=0;i<4;i++){blocks[i]=data[i];sizes[i]=lengths[i];data[i]=NULL;}
 *changed=bits;*added=(int)total;ok=1;
done:
 fclose(f);for(unsigned i=0;i<4;i++)free(data[i]);return ok;
}
int prepared_names_write(const char key[65],unsigned changed,int added,
                         unsigned char *const blocks[4],const size_t sizes[4])
{
 char path[1600],temp[1620];if(!path_for(key,path,sizeof path))return 0;
 int fd=-1;
 for(unsigned i=0;i<1000;i++){
  snprintf(temp,sizeof temp,"%s.tmp-%u",path,i);
  fd=host_open(temp,O_CREAT|O_EXCL|O_WRONLY,0600);
  if(fd>=0)break;
  if(errno!=EEXIST)return 0;
 }
 if(fd<0)return 0;host_close(fd);
 FILE *f=host_fopen(temp,"wb");if(!f){host_unlink(temp);return 0;}host_compress_file(temp,NULL,NULL);
 unsigned char header[96]={0};memcpy(header,"GLDPREP1",8);memcpy(header+8,key,64);
 put32(header+72,changed);put32(header+76,(unsigned)added);
 for(unsigned i=0;i<4;i++){if(sizes[i]>UINT32_MAX){fclose(f);host_unlink(temp);return 0;}put32(header+80+i*4,(unsigned)sizes[i]);}
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,header,sizeof header);
 int ok=fwrite(header,1,sizeof header,f)==sizeof header;
 for(unsigned i=0;i<4 && ok;i++)if(sizes[i]){
  ok=fwrite(blocks[i],1,sizes[i],f)==sizes[i];seasons_sha_update(&sha,blocks[i],sizes[i]);
 }
 char digest[65];seasons_sha_hex(&sha,digest);if(ok)ok=fwrite(digest,1,64,f)==64;
 if(fclose(f))ok=0;
 if(ok)ok=host_replace(temp,path)==0;
 if(!ok)host_unlink(temp);return ok;
}
