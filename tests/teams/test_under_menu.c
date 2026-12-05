#include "win.h"
#include "assistant.h"
#include "club_teams.h"
#include "club_teams_ui.h"
#include "options.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
const uint32_t rt_site_tactics_assistant_area=0x89a1ce,rt_site_tactics_assistant_edit=0x89acec;
const uint32_t rt_site_squad_clear=0x458ad5,rt_site_squad_filter=0x458b15,rt_site_squad_selector_item=0x482378;
static uint32_t slots[40],heap=0x30000,links,opened,opened_group,originals;
static int categories=4,playable=1,has_popup=1;
static int owned=1,pick_kind,pick_count=11,clear_flag,tactics_original,added_button;
static uint32_t pick_team;static uint16_t pick_masks[11];
static unsigned current_youth;
static Cpu result;
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return categories;}
int options_bool(OptionId id){(void)id;return 1;}
void youth_club_selector_prepare(void){}
unsigned youth_club_screen_team(uint32_t club){(void)club;return current_youth;}
int youth_club_playable(unsigned club){assert(club==0x20000);return playable;}
uint32_t rt_alloc_str(const char *s){uint32_t p=heap;heap+=(uint32_t)strlen(s)+1;strcpy(win_str(p),s);return p;}
void foreign_cell_button(void){}
int picker_pick(uint32_t c,uint32_t t,int k){(void)c;(void)t;(void)k;abort();}
void views_open(uint32_t c,uint32_t t){opened=c;opened_group=98;(void)t;}
int picker_pick_formation(uint32_t c,uint32_t t,int k,const uint16_t *m){assert(c==0x20000);pick_team=t;pick_kind=k;memcpy(pick_masks,m,sizeof pick_masks);return pick_count;}
void scout_assignments_open(uint32_t c){opened=c;opened_group=100;}
void coach_assignments_open(uint32_t c){opened=c;opened_group=99;}
void club_teams_open(uint32_t c){opened=c;}
void club_teams_open_category(uint32_t c,unsigned t){opened=c;opened_group=t;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 switch(fn){
 case 0x600c90:assert(n==3);return owned;
 case 0x897250:return 1;
 case 0x8976a0:assert(n==2);return 42;
 case 0x896fe0:assert(n==4&&a[0]==0x20000&&a[3]==0);clear_flag=(int)a[2];return 1;
 case 0x8040a0:assert(n==11&&a[1]==2&&a[9]==0);added_button++;return 7;
 case 0x7ff010:assert(n==1 && a[0]<40);return slots[a[0]];
 case 0x804030:assert(n==12);return 7;
 case 0x55fba0:return 8;
 case 0x55f990:
  assert(n==18);
  if(a[15]==0x7e60)assert(a[16]>=1&&a[16]<=5);
  if(a[15]==0x60 && a[16]>=32+CLUB_U20 && a[16]<32+CLUB_TEAMS){
   assert(a[17]==8);assert(strstr(win_str(a[13]),"Under "));links++;
  }
  return 9;
 default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
}
void o_00481ef0(void)
{
 originals++;
 if(has_popup){
  Cpu save=cpu;cpu.esp=0x50000;wr32(g_mem,cpu.esp,rt_site_squad_selector_item);
  wr32(g_mem,cpu.esp+4+17*4,8);club_teams_selector_widget_before();cpu=save;
 }
 rt_ret_cdecl(1);cpu.ebx=123;result=cpu;
}
void o_008040a0(void){rt_ret_stdcall(7,11);}
void o_004671f0(void){rt_ret_cdecl(17);}
void o_0089f710(void){tactics_original++;rt_ret_cdecl(17);}
void f_0089f710(void);
void f_00481ef0(void);void f_004671f0(void);void f_008040a0(void);
static void frame(void){cpu=(Cpu){0};cpu.esp=0x40000;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);}
static void selector(void)
{
 frame();wr32(g_mem,cpu.esp+4,0x20000);wr32(g_mem,cpu.esp+28,1);
 links=0;f_00481ef0();assert(!memcmp(&cpu,&result,sizeof cpu));
}
static void input(unsigned group)
{
 frame();wr32(g_mem,cpu.esp+4,3);
 uint32_t w=0x100000+0xba966+3*0x18c;
 wr32(g_mem,w,0x60);wr32(g_mem,w+0x40,32+group);opened=0;f_004671f0();
}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);wr32(g_mem,0xb74c4c,0x100000);
 slots[0]=0x20000;slots[4]=1;
 for(int c=0;c<=4;c++){categories=c;selector();assert(links==(unsigned)c);}
 categories=4;has_popup=0;selector();assert(links==4); /* no players/reserves */
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){input(t);assert(opened==slots[0] && opened_group==t && cpu.eax==0xfffffffcu);}
 categories=0;input(CLUB_U14);assert(!opened && cpu.eax==0xfffffff5u);
 categories=4;playable=0;selector();assert(!links);input(CLUB_U20);assert(!opened);
 playable=1;slots[4]=2;selector();assert(!links);slots[4]=1;
 /* Assistant creates the same direct links after its existing actions. */
 frame();wr32(g_mem,cpu.esp,rt_site_squad_clear);wr32(g_mem,cpu.esp+4+9*4,0x25);
 links=0;f_008040a0();assert(links==4);
 frame();wr32(g_mem,cpu.esp+4,3);wr32(g_mem,0x100000+0xba966+3*0x18c+0x40,6);
 opened=0;f_004671f0();assert(opened==slots[0] && opened_group==99);
 current_youth=CLUB_U18;slots[4]=4;selector();assert(links==4);input(CLUB_U14);assert(opened_group==CLUB_U14);
 frame();wr32(g_mem,cpu.esp+4,3);wr32(g_mem,0x100000+0xba966+3*0x18c,0x60);wr32(g_mem,0x100000+0xba966+3*0x18c+0x40,8);
 f_004671f0();assert(opened_group==CLUB_FIRST);wr32(g_mem,0x100000+0xba966+3*0x18c+0x40,9);frame();wr32(g_mem,cpu.esp+4,3);f_004671f0();assert(opened_group==CLUB_RESERVES);
 /* Tactics uses the same commands and working formation, with three buttons over the player list. */
 slots[0]=0x80000;wr32(g_mem,0x80000,0x20000);wr32(g_mem,0x80008,1);wr32(g_mem,0x80010,UINT32_MAX);
 for(unsigned i=0;i<11;i++)wr16(g_mem,0x80000+0xe44+0x12d+2*i,0x101+i);
 frame();wr32(g_mem,cpu.esp,rt_site_tactics_assistant_area);wr32(g_mem,cpu.esp+4,110);wr32(g_mem,cpu.esp+12,360);wr32(g_mem,cpu.esp+20,2);assistant_tactics_area_before();assert(rt_arg(0)==110&&rt_arg(2)==440&&rt_arg(4)==3);
 frame();wr32(g_mem,cpu.esp,rt_site_tactics_assistant_edit);f_008040a0();assert(added_button==1&&cpu.eax==7);
 uint8_t working[0x18e3];memcpy(working,g_mem+0x80000+0xe44,sizeof working);
 for(int kind=1;kind<=3;kind++){
  frame();wr32(g_mem,cpu.esp+4,3);uint32_t w=0x100000+0xba966+3*0x18c;wr16(g_mem,w,0x7e60);wr32(g_mem,w+0x40,kind);f_0089f710();
  assert(pick_kind==kind&&pick_team==1&&cpu.eax==0xfffffff5u&&rd32(g_mem,0x80000+0x4a20)==42);
  for(unsigned j=0;j<11;j++)assert(pick_masks[j]==0x101+j);
  assert(!memcmp(working,g_mem+0x80000+0xe44,sizeof working));
 }
 for(int undo=0;undo<=1;undo++){frame();wr32(g_mem,cpu.esp+4,3);uint32_t w=0x100000+0xba966+3*0x18c;wr16(g_mem,w,0x7e61);wr32(g_mem,w+0x40,undo);clear_flag=-1;f_0089f710();assert(clear_flag==undo&&cpu.eax==0xfffffff5u);}
 for(unsigned kind=4;kind<=7;kind++){frame();wr32(g_mem,cpu.esp+4,3);uint32_t w=0x100000+0xba966+3*0x18c;wr16(g_mem,w,0x7e60);wr32(g_mem,w+0x40,kind);opened=0;f_0089f710();assert(opened==0x20000&&cpu.eax==0xfffffffcu);}
 for(unsigned mode=0;mode<4;mode++){
  wr32(g_mem,0x80004,mode==0?1:0);wr32(g_mem,0x80010,mode==1?1:UINT32_MAX);wr32(g_mem,0x80000+0xe40,mode==2);owned=mode!=3;
  frame();wr32(g_mem,cpu.esp,rt_site_tactics_assistant_area);wr32(g_mem,cpu.esp+12,360);wr32(g_mem,cpu.esp+20,2);assistant_tactics_area_before();assert(rt_arg(2)==360&&rt_arg(4)==2);
  frame();wr32(g_mem,cpu.esp+4,3);int before=tactics_original;f_0089f710();assert(tactics_original==before+1&&cpu.eax==17);
 }
 free(g_mem);puts("Under menus: empty squads, category options, selected leagues, direct navigation and original CPU result passed");
}

