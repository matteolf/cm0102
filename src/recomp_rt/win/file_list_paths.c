/* FILE_LLIST owns a strdup of its immutable filename (0x58e280). Preserve a
 * host snapshot of the one history file observed with a damaged terminator.
 * This does not normalize user paths or guess a destination from a bad string. */
#include "win.h"
#include "file_list_paths.h"
#include <stdio.h>
#define TRACKED 8
#define PATH_ROOM 1024
extern const uint32_t rt_site_club_history_file_list;
static const char history_name[]="club cup history.tmp";
typedef struct {uint32_t object,path,size;size_t length;int reported;char original[PATH_ROOM];} Path;
static Path paths[TRACKED];
static void forget(uint32_t object)
{for(unsigned i=0;i<TRACKED;i++)if(paths[i].object==object)paths[i].object=0;}
static int live(const Path *p)
{return p->object && rd32(g_mem,p->object)==p->path && rd32(g_mem,p->object+4)==p->size;}
static void check(Path *p,const char *phase,uint32_t caller,int repair)
{
 if(!live(p))return;
 int prefix=!memcmp(g_mem+p->path,p->original,p->length);
 unsigned byte=g_mem[p->path+p->length];
 if(prefix && !byte){p->reported=0;return;}
 if(!p->reported){fprintf(stderr,"recomp: history filename changed: phase=%s object=%08x path=%08x prefix_intact=%d terminator=%02x caller=%08x\n",phase,p->object,p->path,prefix,byte,caller);p->reported=1;}
 /* Only the exact observed corruption of an otherwise intact, recorded
  * immutable name. Other corruption is diagnosed and left to the original. */
 if(repair && prefix && byte==1){
  g_mem[p->path+p->length]=0;
  fprintf(stderr,"recomp: restored recorded history filename terminator: object=%08x path=%08x caller=%08x\n",p->object,p->path,caller);
  p->reported=0;
 }
}
void file_list_paths_check(const char *phase)
{for(unsigned i=0;i<TRACKED;i++)check(paths+i,phase,0,0);}
void file_list_paths_prepare_open(uint32_t path,uint32_t caller)
{for(unsigned i=0;i<TRACKED;i++)if(paths[i].object && paths[i].path==path)check(paths+i,"before native fopen",caller,1);}
void o_0058e280(void);
RT_WRAP(0058e280, track_history_file_list)
{
 uint32_t object=cpu.ecx,source=rt_arg(0),size=rt_arg(1),caller=rd32(g_mem,cpu.esp);char saved[PATH_ROOM];size_t n=0;int track=0;
 forget(object);
 if(source){
  n=strnlen(win_str(source),sizeof saved);
  if(n<sizeof saved){
   const char *name=win_str(source);for(const char *s=name;*s;s++)if(*s=='/' || *s=='\\')name=s+1;
   /* This exact native callsite always creates the fixed cup-history list
    * with eleven-byte records. No user-selected filename reaches this rule. */
   if(caller==rt_site_club_history_file_list && size==11 &&
      !strncmp(name,history_name,sizeof history_name-1) &&
      (unsigned char)name[sizeof history_name-1]==1 && !name[sizeof history_name]){
    g_mem[source+(uint32_t)(name-win_str(source))+sizeof history_name-1]=0;n--;
    fprintf(stderr,"recomp: restored fixed cup-history filename before construction: source=%08x caller=%08x\n",source,caller);
   }
   track=!strcmp(name,history_name);
   if(track)memcpy(saved,win_str(source),n+1);
   else if(!strncmp(name,history_name,sizeof history_name-1))fprintf(stderr,"recomp: history filename invalid before FILE_LLIST construction: source=%08x terminator=%02x\n",source,(unsigned char)name[sizeof history_name-1]);
  }
 }
 o_0058e280();
 if(rt_unwinding || !track || !object)return;
 uint32_t path=rd32(g_mem,object);if(!path)return;
 for(unsigned i=0;i<TRACKED;i++)if(!paths[i].object){
  Path *p=paths+i;p->object=object;p->path=path;p->size=size;p->length=n;p->reported=0;memcpy(p->original,saved,n+1);check(p,"FILE_LLIST construction",0,0);break;
 }
}
void o_0058e330(void);
RT_WRAP(0058e330, untrack_history_file_list)
{forget(cpu.ecx);o_0058e330();}
