#include "win.h"
#include "options.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_runtime.h"
#include "youth_tactics_ui.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static int categories=4,leagues_enabled=1;
int options_enum(OptionId id){(void)id;return categories;}
int options_bool(OptionId id){(void)id;return leagues_enabled;}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {CLUB=0x20000,AWAY=0x21000,DATA=0x30000,DATA2=0x31000,STAFF=0x100000,STORE=0x600000,STACK=0x800000};
static uint32_t heap=0x900000,fallbacks,promotes,removes,undo_drops,fail_at;
static unsigned legacy[24],ui_slots[20],ui_rows,ui_items;
int picker_pick(uint32_t club,uint32_t team,int kind){(void)club;(void)team;(void)kind;return 1;}

uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=(n+15)&~15u;assert(heap<0xa00000);memset(g_mem+p,0,n);return p;}
void rt_fatal(const char *s,...){(void)s;abort();}
uint32_t rt_club_roster_data(uint32_t c,uint32_t n){assert(!n && (c==CLUB || c==AWAY));return c==CLUB?DATA:DATA2;}
uint32_t rt_club_roster_capacity(uint32_t c){assert(c==CLUB || c==AWAY);return 12;}
void rt_club_roster_promote(uint32_t c,uint32_t p){(void)c;(void)p;promotes++;}
void f_008968f0(void);
void f_00896c60(void);
void f_00896e90(void);
void f_00896fe0(void);
void f_00897250(void);
void f_008972c0(void);
void f_008973e0(void);
void f_00897590(void);
void f_008976a0(void);
void f_00897760(void);
void f_00897880(void);
void f_00897990(void);
void f_00897bb0(void);
void f_00897dc0(void);
void f_00897ee0(void);
void f_00898040(void);
void f_00898150(void);
void f_008983f0(void);
void f_008984d0(void);
void f_00896660(void);
void f_008967d0(void);
void f_005fbd00(void);
void f_004cbd20(void);
void f_00896a90(void);
void o_008968f0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00896e90(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897250(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_008972c0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008973e0(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00897590(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008976a0(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_00897760(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897880(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897990(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00897bb0(void) { fallbacks++; rt_ret_stdcall(0xabc,5); }
void o_00897dc0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00897ee0(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_00898040(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00898150(void) { fallbacks++; rt_ret_stdcall(0xabc,4); }
void o_008983f0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_008984d0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_00896660(void) { fallbacks++; rt_ret_stdcall(0xabc,2); }
void o_008967d0(void) { fallbacks++; rt_ret_stdcall(0xabc,3); }
void o_005fbd00(void) { fallbacks++; rt_ret_stdcall(0xabc,1); }
void o_004cbd20(void){legacy[rd32(g_mem,rt_arg(0))]=legacy[rd32(g_mem,rt_arg(0))]==2?1:2;rt_ret_stdcall(1,3);}
void o_00896c60(void){removes++;rt_ret_stdcall(1,4);}
void o_00896fe0(void){undo_drops++;rt_ret_stdcall(1,4);}
void o_00896a90(void){fallbacks++;rt_ret_stdcall(1,4);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==fail_at){rt_unwinding=1;cpu.esp=0x777000;cpu.eax=0xdead;return 0;}
 if(fn==0x7ff010){assert(a[0]<20);return ui_slots[a[0]];}
 if(fn==0x7ff270){assert(a[0]<20);ui_slots[a[0]]=a[1];return 1;}
 if(fn==0x55fba0)return 0x70000;
 if(fn==0x804100)return 0;
 if(fn==0x8040a0){if(a[9]==0x7d7)ui_rows++;return 0x70000;}
 if(fn==0x55f990){ui_items++;assert(n==18);return 0;}
 if(fn==0x53dba0){snprintf(win_str(a[1]),a[2],"Player %u",rd32(g_mem,a[0]));return 1;}
 if(fn==0x600c90)return 1;
 if(fn==0x4cc130)return 0x12340000u|legacy[rd32(g_mem,a[0])];
 if(fn==0x896570){assert(n==2);return 0x500000+(a[0]%3)*YOUTH_TACTIC_SIZE;}
 Cpu saved=cpu;cpu.esp-=4*(uint32_t)(n+1);uint32_t frame=cpu.esp;
 wr32(g_mem,frame,0xdeadbeef);for(int i=0;i<n;i++)wr32(g_mem,frame+4+4*(uint32_t)i,a[i]);
 switch(fn){
case 0x8968f0:f_008968f0();break;
case 0x896c60:f_00896c60();break;
case 0x896e90:f_00896e90();break;
case 0x896fe0:f_00896fe0();break;
case 0x897250:f_00897250();break;
case 0x8972c0:f_008972c0();break;
case 0x8973e0:f_008973e0();break;
case 0x897590:f_00897590();break;
case 0x8976a0:f_008976a0();break;
case 0x897760:f_00897760();break;
case 0x897880:f_00897880();break;
case 0x897990:f_00897990();break;
case 0x897bb0:f_00897bb0();break;
case 0x897dc0:f_00897dc0();break;
case 0x897ee0:f_00897ee0();break;
case 0x898040:f_00898040();break;
case 0x898150:f_00898150();break;
case 0x8983f0:f_008983f0();break;
case 0x8984d0:f_008984d0();break;
case 0x896660:f_00896660();break;
case 0x8967d0:f_008967d0();break;
case 0x5fbd00:f_005fbd00();break;
case 0x4cbd20:f_004cbd20();break;
case 0x896a90:f_00896a90();break;
default:fprintf(stderr,"unexpected callback %x\n",fn);abort();
 }
 if(rt_unwinding)return 0;
 assert(cpu.esp==frame+4*(uint32_t)(n+1));uint32_t result=cpu.eax;cpu=saved;return result;
}
static uint32_t call(uint32_t fn,int n,uint32_t *a){cpu.ecx=STORE;return rt_callback(fn,n,a);}
static uint32_t person(unsigned i){return STAFF+i*110;}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);cpu.esp=STACK;
 wr32(g_mem,CLUB,7);wr32(g_mem,AWAY,8);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,24);wr32(g_mem,0xde1d08,STORE);wr32(g_mem,STORE+0x5f5,2);wr32(g_mem,STORE+0x5fd,3);
 for(unsigned i=0;i<3;i++)memset(g_mem+0x500000+i*YOUTH_TACTIC_SIZE,(int)i,YOUTH_TACTIC_SIZE);
 for(unsigned i=0;i<24;i++){uint32_t p=person(i);wr32(g_mem,p,i);wr16(g_mem,p+0x18,13);wr32(g_mem,p+0x61,0x400000+i*80);wr32(g_mem,p+0x39,i<12?CLUB:AWAY);wr32(g_mem,(i<12?DATA:DATA2)+(i%12)*4,p);legacy[i]=1;assert(club_team_move(i<12?7:8,i,CLUB_U20+(i%12)/3,13));}
 for(unsigned t=CLUB_U20;t<CLUB_JUNIORES;t++){
  unsigned id=(t-CLUB_U20)*3;uint32_t a[]={CLUB,0,person(id),t};
  assert(call(0x896a90,4,a)==1);uint32_t q[]={CLUB,0,t};assert(call(0x8968f0,3,q)==person(id));
  a[1]=1;assert(call(0x896a90,4,a)==1);q[1]=0;assert(call(0x8968f0,3,q)==0);q[1]=1;assert(call(0x8968f0,3,q)==person(id));
  uint32_t cap[]={CLUB,1,t};assert(call(0x897760,3,cap)==1);uint32_t ck[]={CLUB,t};assert(call(0x8976a0,2,ck)==id);
  uint32_t roles[]={CLUB,0,0,person(id),t};assert(call(0x897bb0,5,roles)==1);uint32_t roleq[]={CLUB,0,0,t};assert(call(0x897990,4,roleq)==person(id));
  uint32_t play[]={CLUB,0,person(id),t};assert(call(0x897ee0,4,play)==1);uint32_t playq[]={CLUB,0,t};assert(call(0x897dc0,3,playq)==person(id));
  uint32_t order[]={CLUB,0,1,t};assert(call(0x898150,4,order)==1);uint32_t ordq[]={CLUB,0,t};assert(call(0x898040,3,ordq)==1);
  uint32_t clear[]={CLUB,t,1,0};assert(call(0x896fe0,4,clear)==1);q[1]=1;assert(call(0x8968f0,3,q)==0);assert(call(0x897250,2,ck)==1);clear[3]=1;assert(call(0x896fe0,4,clear)==1);assert(call(0x8968f0,3,q)==person(id));
  uint32_t wrong[]={CLUB,0,person((id+3)%12),t};assert(call(0x896a90,4,wrong)==0);
 }
 /* Exercise the actual tactics widgets and event handlers. */
 assert(youth_tactics_ui_build(CLUB,CLUB_U20,1,100,1));
 assert(!club_team_context(7));
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d80,0,1));
 assert(ui_slots[15]==5);
 ui_rows=0;assert(youth_tactics_ui_build(CLUB,CLUB_U20,5,100,1));assert(ui_rows==3);
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d81,1,1));
 assert(youth_record_id(youth_tactics_get(7,CLUB_U20,0)->record,2)==1);
 ui_items=0;assert(youth_tactics_ui_build(CLUB,CLUB_U20,7,100,1));assert(ui_items==11*21);
 assert(youth_tactics_ui_build(CLUB,CLUB_U20,6,100,1));
 assert(youth_tactics_ui_build(CLUB,CLUB_U20,4,100,1));
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d82,3,1));
 assert(youth_tactics_get(7,CLUB_U20,0)->record[0]==3);
 uint8_t before_ui[YOUTH_SELECTION_SIZE];memcpy(before_ui,youth_tactics_get(7,CLUB_U20,0)->record,sizeof before_ui);
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d84,0,0));
 assert(!memcmp(before_ui,youth_tactics_get(7,CLUB_U20,0)->record,sizeof before_ui));
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d84,0,1));
 assert(youth_tactics_ui_input(CLUB,CLUB_U20,0x7d8a,0,1));
 assert(!memcmp(before_ui,youth_tactics_get(7,CLUB_U20,0)->record,sizeof before_ui));
 assert(!fallbacks && !promotes); /* no writes into the first/reserve working sets */
 uint32_t senior[]={CLUB,0,person(0),1};assert(call(0x896a90,4,senior)==1 && promotes==1 && fallbacks==1);
 assert(youth_context_begin(CLUB,AWAY,CLUB_U20));
 uint32_t home[]={CLUB,0,person(0),0},away[]={AWAY,0,person(12),0};assert(call(0x896a90,4,home)==1 && call(0x896a90,4,away)==1);
 uint32_t hq[]={CLUB,0,0},aq[]={AWAY,0,0};assert(call(0x8968f0,3,hq)==person(0) && call(0x8968f0,3,aq)==person(12));
 uint32_t ht[]={CLUB,0},at[]={AWAY,0};uint32_t hb=call(0x896660,2,ht),ab=call(0x896660,2,at);assert(hb && ab && hb!=ab);wr8(g_mem,hb+50,19);wr8(g_mem,ab+50,29);youth_context_end();
 assert(youth_tactics_get(7,CLUB_U20,0)->tactic[50]==19 && youth_tactics_get(8,CLUB_U20,0)->tactic[50]==29);
 categories=1;assert(!youth_context_begin(CLUB,0,CLUB_U18));assert(!club_team_move_guest(CLUB,person(0),CLUB_U18));categories=0;assert(!club_team_move_guest(CLUB,person(0),CLUB_U20));categories=4;assert(club_team_move_guest(CLUB,person(0),CLUB_U18));assert(removes>=2 && undo_drops>=2);assert(youth_record_id(youth_tactics_get(7,CLUB_U20,0)->record,2)==UINT32_MAX);
 uint32_t original_move[]={person(0),CLUB,0};assert(call(0x4cbd20,3,original_move)==1);assert(club_team_current(7,0,0,13)==CLUB_RESERVES);assert(club_team_move_guest(CLUB,person(0),CLUB_FIRST));assert(legacy[0]==1 && club_team_current(7,0,1,13)==CLUB_FIRST);assert(club_team_move_guest(CLUB,person(0),CLUB_RESERVES));assert(legacy[0]==2&&club_team_current(7,0,0,13)==CLUB_RESERVES);assert(club_team_move_guest(CLUB,person(0),CLUB_U18));
 uint32_t n=youth_tactics_tail_size();uint8_t *saved=malloc(n);youth_tactics_tail_write(saved);uint32_t base;assert(youth_tactics_tail_split(saved,n,&base) && !base);youth_runtime_reset();youth_tactics_reset();assert(youth_tactics_tail_read(saved,n,base));assert(youth_tactics_get(8,CLUB_U20,0)->tactic[50]==29);saved[n-20]^=1;assert(!youth_tactics_tail_split(saved,n,&base));free(saved);
 /* A player already stored by an older version must disappear from both the
  * selected lineup and chooser until the actual twelfth birthday. */
 uint32_t child_set[]={CLUB,2,person(2),CLUB_U20},child_get[]={CLUB,2,CLUB_U20};
 assert(call(0x896a90,4,child_set)==1);
 wr16(g_mem,person(2)+0x12,2008);wr16(g_mem,person(2)+0x10,100);
 wr16(g_mem,0xae2c92,2020);wr16(g_mem,0xae2c90,99);
 assert(call(0x8968f0,3,child_get)==0);
 assert(call(0x896a90,4,child_set)==0);
 assert(!club_team_move_guest(CLUB,person(2),CLUB_U14));
 ui_rows=0;assert(youth_tactics_ui_build(CLUB,CLUB_U20,5,100,1));assert(ui_rows==1);
 wr16(g_mem,0xae2c90,100);
 assert(call(0x896a90,4,child_set)==1);
 ui_rows=0;assert(youth_tactics_ui_build(CLUB,CLUB_U20,5,100,1));assert(ui_rows==2);
 fail_at=0x896fe0;uint32_t before=club_team_current(7,0,0,13);assert(!club_team_move_guest(CLUB,person(0),CLUB_U14));assert(rt_unwinding && cpu.esp==0x777000 && cpu.eax==0xdead);assert(club_team_current(7,0,0,13)==before);
 rt_unwinding=0;youth_runtime_reset();youth_tactics_reset();club_teams_reset();free(g_mem);puts("youth tactics: four isolated lineups, roles, undo, original fallback/moves, paired context, independent tactic blocks, serialization and unwind passed");
}
