#include "win.h"
#include "club_teams.h"
#include "options.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
const uint32_t rt_site_manager_reserves_item=0x75ebbcu;
const uint32_t rt_site_manager_first_item=0x75eb41u;
static unsigned categories=4,created,opened,team_opened,coaches_opened,scouts_opened;
static int playable=1,managed=1;
static uint32_t ids[8],heap=0x90000;
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return (int)categories;}
int youth_club_playable(unsigned club){assert(club==0x20000);return playable;}
uint32_t rt_alloc_str(const char *s){uint32_t p=heap;heap+=128;snprintf(win_str(p),128,"%s",s);return p;}
void rt_free(uint32_t p){(void)p;}
void club_teams_open_category(uint32_t club,unsigned team){assert(club==0x20000);opened++;team_opened=team;}
void coach_assignments_open(uint32_t club){assert(club==0x20000);coaches_opened++;}
void scout_assignments_open(uint32_t club){assert(club==0x20000);scouts_opened++;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x600c90){assert(n==3 && a[0]==0x20000);return managed;}
 assert(fn==0x55f990 && n==18 && cpu.ecx==0x30000);
 assert(a[0]==2 && a[8]==8 && a[17]==17 && a[16]==0x20000);
 ids[created++]=a[15];return 123;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);cpu.esp=0x80000;cpu.ecx=0x30000;
 wr32(g_mem,cpu.esp,rt_site_manager_reserves_item);
 for(unsigned i=0;i<18;i++)wr32(g_mem,cpu.esp+4+4*i,i);
 wr32(g_mem,cpu.esp+4,2);wr32(g_mem,cpu.esp+4+16*4,0x20000);
 for(categories=0;categories<=4;categories++){
  created=0;assert(manager_teams_widget_before());Cpu saved=cpu;manager_teams_widget_after();
  assert(created==categories+2 && !memcmp(&saved,&cpu,sizeof cpu));
  for(unsigned i=0;i<categories;i++)assert(ids[i]==0x7d90+CLUB_U20+i);
 }
 categories=1;uint32_t w=0x40000;wr16(g_mem,w,0x7d90+CLUB_U14);wr32(g_mem,w+0x40,0x20000);
 assert(manager_teams_input(w) && !opened);
 wr16(g_mem,w,0x7d90+CLUB_U20);assert(manager_teams_input(w) && opened==1 && team_opened==CLUB_U20);
 playable=0;assert(manager_teams_input(w) && opened==1);created=0;assert(manager_teams_widget_before());manager_teams_widget_after();assert(created==2);
 managed=0;wr16(g_mem,w,0x7d96);assert(manager_teams_input(w) && !coaches_opened);
 managed=1;assert(manager_teams_input(w) && coaches_opened==1);
 wr16(g_mem,w,0x7d98);assert(manager_teams_input(w) && scouts_opened==1);
 wr32(g_mem,0x9eb2dc,4);wr32(g_mem,cpu.esp,rt_site_manager_first_item);assert(!manager_teams_widget_before());assert(!strcmp(win_str(rd32(g_mem,cpu.esp+4+13*4)),"Prima Squadra"));
 wr32(g_mem,cpu.esp,rt_site_manager_reserves_item);assert(manager_teams_widget_before());assert(!strcmp(win_str(rd32(g_mem,cpu.esp+4+13*4)),"Riserve"));
 free(g_mem);puts("Original manager menu: 0-4 Under entries, coach assignments, permissions, disabled/stale entries and CPU preserved");
}
