#include "win.h"
#include "club_teams.h"
#include "club_teams_ui.h"
#include "options.h"
static int categories=4;
int youth_club_playable(unsigned club){(void)club;return 1;}
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return categories;}
int youth_tactics_ui_build(uint32_t c,unsigned t,unsigned m,int top,int own){(void)c;(void)t;(void)m;(void)top;(void)own;return 0;}
static uint32_t tactic_input;
int youth_tactics_ui_input(uint32_t c,unsigned t,uint32_t id,uint32_t data,int own){(void)c;(void)t;(void)data;(void)own;tactic_input=id;return 1;}
int youth_leagues_ui_build(uint32_t c,unsigned t,unsigned m,int top){(void)c;(void)t;(void)m;(void)top;return 0;}
int youth_leagues_ui_input(uint32_t c,unsigned t,uint32_t id,uint32_t v,int own){(void)c;(void)t;(void)id;(void)v;(void)own;return 1;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static uint32_t shown_staff[12];
static uint32_t slots[32],presses,shown,popups,capacity=64;static int managed=1;
static unsigned native_opened,native_team;
void youth_club_open(uint32_t club,unsigned team){assert(club==0x20000);native_opened++;native_team=team;slots[13]=team;slots[14]=slots[15]=0;}
int club_team_move_guest(uint32_t c,uint32_t s,unsigned team) {return club_team_move(rd32(g_mem,c),rd32(g_mem,s),team,(int16_t)rd16(g_mem,s+0x18));}
enum {CLUB=0x20000,DATA=0x30000,PEOPLE=0x40000,WIDGET=0x70000};
uint32_t rt_alloc_zero(uint32_t n){assert(n==144);return 0x90000;}
uint32_t win_press_count(void){return presses;}
uint32_t rt_club_roster_data(uint32_t c,uint32_t n){assert(c==CLUB && !n);return DATA;}
uint32_t rt_club_roster_capacity(uint32_t c){assert(c==CLUB);return capacity;}
uint32_t rt_club_roster_count(uint32_t c){assert(c==CLUB);return 64;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 switch(fn){
 case 0x7ff010:assert(n==1 && a[0]<32);return slots[a[0]];
 case 0x7ff270:assert(n==3 && a[0]<32);slots[a[0]]=a[1];return 0;
 case 0x600c90:return managed;
 case 0x4cc130:return 2;
 case 0x53dba0:assert(n==4);snprintf(win_str(a[1]),a[2],"Player %u",rd32(g_mem,a[0]));return 1;
 case 0x53ee50:snprintf(win_str(a[1]),a[2],"D C");return 1;
 case 0x55fba0:return 10;
 case 0x804100:return 0;
 case 0x8040a0:if(a[9]==0x7d7){assert(shown<12);shown_staff[shown++]=a[10];}return 1;
 case 0x55f990:assert(n==18);assert(a[15]==0x7d76);popups++;return 0;
 default:fprintf(stderr,"unexpected %x\n",fn);abort();
 }
}
static int click(uint32_t id,uint32_t value)
{wr32(g_mem,WIDGET,id);wr32(g_mem,WIDGET+0x40,value);presses++;return club_teams_ui_input(CLUB,WIDGET);}
static void build(void){shown=popups=0;club_teams_ui_build(CLUB,100);}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,CLUB,7);wr32(g_mem,0xae2364,1000);
 for(unsigned i=0;i<64;i++){uint32_t s=PEOPLE+i*110;wr32(g_mem,s,i);wr16(g_mem,s+0x18,i==1?20:13);wr32(g_mem,s+0x61,0x80000);wr32(g_mem,DATA+i*4,s);}
 build();assert(shown==12 && popups==68); /* 11 minors *6 + one adult *2 */
 assert(click(0x7d76,CLUB_U14)==1);assert(club_team_current(7,0,0,13)==CLUB_U14);
 wr32(g_mem,WIDGET,0x7d76);assert(club_teams_ui_input(CLUB,WIDGET)==2); /* held click */
 assert(click(0x7d74,CLUB_U14)==3 && native_opened && native_team==CLUB_U14);build();assert(shown==1);
 assert(click(0x7d76,CLUB_RESERVES)==1);assert(club_team_current(7,0,0,13)==CLUB_RESERVES);
 assert(click(0x7d74,CLUB_FIRST)==3);build();assert(shown==12);
 assert(click(0x7d76,CLUB_U14)==1); /* row 0 is now the 20-year-old */
 assert(club_team_current(7,1,0,20)==CLUB_FIRST);
 assert(click(0x7d75,1)==1);build();assert(shown==12); /* >50 roster pagination */
 managed=0;build();assert(popups==0);assert(click(0x7d76,CLUB_U20)==1);
 unsigned t;assert(!club_team_assigned(7,13,&t));
 managed=1;build();wr32(g_mem,DATA+13*4,0);assert(click(0x7d76,CLUB_U20)==1);assert(!club_team_assigned(7,13,&t));
 assert(click(0x7d8a,0)==1 && tactic_input==0x7d8a); /* Undo must reach the tactics handler */
 /* Disabled categories are absent from menus and reject stale widgets. */
 slots[13]=CLUB_FIRST;slots[14]=0;categories=1;build();assert(shown==12 && popups==35);
 assert(click(0x7d74,CLUB_U14)==1 && slots[13]==CLUB_FIRST);
 assert(click(0x7d76,CLUB_U14)==1);assert(club_team_current(7,1,0,20)==CLUB_FIRST);
 slots[13]=CLUB_U14;slots[15]=2;build();assert(slots[13]==CLUB_FIRST && slots[15]==0);
 for(int n=0;n<=4;n++){categories=n;slots[13]=CLUB_FIRST;build();assert(popups==2+11*(2+(unsigned)n));}
 categories=4;slots[13]=CLUB_FIRST;slots[14]=0;
 assert(click(0x7d79,2)==1);build();assert(rd16(g_mem,shown_staff[0]+0x18)==13);
 assert(click(0x7d79,2)==1);build();assert(shown_staff[0]==PEOPLE+110); /* age 20 first */
 assert(slots[27]==2 && slots[28]==1 && slots[14]==0);
 assert(click(0x7d74,CLUB_TEAMS)==1);assert(click(0x7d79,4)==1);build();assert(shown==12);
 club_teams_reset();free(g_mem);puts("club teams UI: visible groups, move menus, age rejection, permissions, stale rows, held clicks and >50 pagination passed");
}

