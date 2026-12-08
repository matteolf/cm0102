#ifndef GOLD_SUBTEAM_PREPARATION_H
#define GOLD_SUBTEAM_PREPARATION_H
#include "../host.h"
#include <string.h>
#include <inttypes.h>
/* Constant-time proof that this prepared folder still represents the original
 * identified database. Any changed table invalidates the proof. */
static inline int gold_subteams_original(const char *dir,char club[65],char staff[65])
{
 char path[1800],magic[40];snprintf(path,sizeof path,"%s/gold-subteams-origin",dir);
 FILE *f=host_fopen(path,"rb");if(!f)return 0;
 int ok=fgets(magic,sizeof magic,f)&&!strcmp(magic,"GOLDSUBTEAMS2\n")&&fscanf(f,"%64s %64s\n",club,staff)==2;
 for(int i=0;i<3&&ok;i++){
  char name[80];uint64_t size;int64_t time;HostStat st;
  ok=fscanf(f,"%79s %"SCNu64" %"SCNd64"\n",name,&size,&time)==3&&!strchr(name,'/')&&!strchr(name,'\\');
  if(ok){snprintf(path,sizeof path,"%s/%s",dir,name);ok=!host_stat(path,&st)&&!st.is_dir&&st.size==size&&st.mtime==time;}
 }
 fclose(f);return ok;
}
static inline int gold_subteams_source_club(const char *dir,int original)
{
 char path[1800],club[65],staff[65];if(original<0||!gold_subteams_original(dir,club,staff))return original;
 snprintf(path,sizeof path,"%s/gold-subteams-club-map.bin",dir);FILE *f=host_fopen(path,"rb");if(!f)return original;
 unsigned char h[12],v[4];int ok=fread(h,1,12,f)==12&&!memcmp(h,"GLDSMAP1",8);
 uint32_t n=ok?(uint32_t)h[8]|(uint32_t)h[9]<<8|(uint32_t)h[10]<<16|(uint32_t)h[11]<<24:0;
 ok=ok&&(unsigned)original<n&&!fseek(f,12L+4L*original,SEEK_SET)&&fread(v,1,4,f)==4;fclose(f);
 return ok?(int)((uint32_t)v[0]|(uint32_t)v[1]<<8|(uint32_t)v[2]<<16|(uint32_t)v[3]<<24):-1;
}
int season_records_prepare_subteams(const char *dir,char *report,size_t room);
void season_records_assign_subteams(void);
void season_records_assign_starting_youth(void);
unsigned season_records_reassign_youth(uint32_t club);
#endif
