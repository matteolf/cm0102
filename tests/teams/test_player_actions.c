/* Native service doubles: original action items/handlers remain authoritative. */
#include "win.h"
#include "player_actions.h"
#include "role_editor.h"
#include "player_market.h"
#include "club_teams.h"
#include "options.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
void hidden_search_area_before(void){}
Cpu cpu;uint8_t *g_mem;int rt_unwinding;uint32_t rt_screen_w=1280,rt_screen_h=800;
const uint32_t rt_site_main_poll=0x7fcc19,rt_site_profile_background=0x55f43b;
enum {S=0xb74450,D=0x200000,PERSON=0x10000,CLUB=0x11000,NODE=0x12000,STACK=0x100000,SURFACE=0x13000,PIXELS=0x800000};
static RtFn hook;static uint32_t heap=0x900000,press,slots[60],moves,move_team,original_inputs,leaves,background_calls;
static int owner=1,age=13,playable=1,categories=4,full_menu;
static uint32_t native_result=0xfffffff5u;
static unsigned market_offers,market_kind;
int player_market_can_offer(uint32_t p){return p==PERSON&&owner;}
int player_market_offer(uint32_t p,unsigned kind){if(!player_market_can_offer(p)||kind>1)return 0;market_offers++;market_kind=kind;return 1;}
static uint32_t item_ids[128],item_data[128],items;
static unsigned changed_number,number_changes,next_widget,next_area;
int shirt_number_change(uint32_t club,uint32_t person,unsigned number){assert(club==CLUB&&person==PERSON);changed_number=number;number_changes++;return owner;}
void f_0055f300(void);void f_00870700(void);void f_00888260(void);void f_0088b8a0(void);void f_005e3fd0(void);
static uint32_t widget(unsigned i){return D+0xba95eu+8+i*0x18c;}
static uint32_t area(unsigned i){return D+4+i*0xbf1;}
uint32_t rt_host_fn(const char *name,RtFn f){assert(!strcmp(name,"player_actions_open"));hook=f;return 0x63000000;}
uint32_t win_press_count(void){return press;}
void attribute_trends_begin(uint32_t p){(void)p;}
uint32_t rt_alloc_zero(uint32_t n){uint32_t p=heap;heap+=n;memset(g_mem+p,0,n);return p;}
uint32_t rt_alloc_str(const char *s){uint32_t p=heap;strcpy(win_str(p),s);heap+=(uint32_t)strlen(s)+1;return p;}
int player_is_visible(uint32_t p){return p==PERSON;}
static int role_enabled;
int options_bool(OptionId id){assert(id==OPT_ROLE_EDITOR);return role_enabled;}
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return categories;}
int youth_category_enabled(unsigned t){return t<CLUB_U20||t-CLUB_U20<(unsigned)categories;}
int youth_club_playable(unsigned c){return c==CLUB&&playable;}
int club_team_move_guest(uint32_t c,uint32_t p,unsigned t)
{assert(c==CLUB&&p==PERSON);moves++;move_team=t;return owner&&youth_category_enabled(t)&&club_team_eligible(t,age);}
static void args(unsigned n,const uint32_t *a,uint32_t ret)
{cpu=(Cpu){.esp=STACK,.ecx=D,.ebx=44};wr32(g_mem,STACK,ret);for(unsigned i=0;i<n;i++)wr32(g_mem,STACK+4+4*i,a[i]);}
static void native_area(void)
{
 uint32_t a[]={0,0,0,0,0,0,0,0,0x130,0,0};Cpu old=cpu;args(11,a,0x871699);
 int hit=player_actions_area_before();assert(hit);cpu.eax=1;wr16(g_mem,area(1)+0x20e,0);wr32(g_mem,area(1)+0x18,0x130);player_actions_area_after(hit);cpu=old;
}
void o_00870700(void)
{
 /* A normal profile build retains original commands and unavailable actions. */
 wr32(g_mem,area(0)+0x18,0);uint32_t w=widget(0);wr32(g_mem,w+8,1056);wr32(g_mem,w+0xc,5);native_area();
 wr16(g_mem,D+0x12f4f6,2);wr16(g_mem,D+0x12e9a2,0);wr16(g_mem,D+0x12e9a4,1);wr16(g_mem,D+0x12f4f8,3);
 memset(g_mem+PIXELS,0xaa,64);items=0;
 next_widget=full_menu?40:10;next_area=2;wr16(g_mem,D+0x12e99e,2);
 unsigned ids[]={7,8,9},commands[]={3,5,9};
 unsigned rows=full_menu?30:3;wr16(g_mem,area(1)+0xb74,rows);wr8(g_mem,area(1)+0xbab,1);wr8(g_mem,area(1)+0xbac,rows);wr32(g_mem,area(1)+0xc,rows*21);
 for(unsigned i=0;i<rows;i++){unsigned id=i<3?ids[i]:10+i;uint32_t q=widget(id);wr16(g_mem,area(1)+0x212+2*i,id);wr16(g_mem,q,i<3?commands[i]:0);wr16(g_mem,q+0x72,1);wr16(g_mem,q+0x74,UINT16_MAX);wr32(g_mem,q+0x1c,i);g_mem[q+0x78]=0;}
 item_ids[items]=3;item_data[items++]=0;item_ids[items]=5;item_data[items++]=0;item_ids[items]=9;item_data[items++]=0;
 rt_ret_cdecl(0);
}
void o_00403760(void){wr32(g_mem,rt_arg(0),111);wr32(g_mem,rt_arg(1),222);rt_ret_stdcall(42,2);}
void f_00403760(void);
void o_0055f300(void){rt_ret_stdcall(1,4);}
void o_00888260(void){original_inputs++;rt_ret_cdecl(native_result);}
void o_0088b8a0(void){leaves++;rt_ret_cdecl(0);}
void o_005e3fd0(void){background_calls++;rt_ret_cdecl(0);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x5e8290){assert(n==3);return 0;}
 if(fn==0x7ff010){assert(n==1);return slots[a[0]];}
 if(fn==0x8702a0){assert(n==5&&a[0]==PERSON);wr32(g_mem,S+0x7e2+rd16(g_mem,S+0x382a)*0x300,NODE);slots[0]=PERSON;return 1;}
 if(fn==0x53dba0){strcpy(win_str(a[1]),"Test Player");return a[1];}
 if(fn==0x542100){strcpy(win_str(a[2]),"Milan");return a[2];}
 if(fn==0x600c90){assert(n==3&&a[0]==CLUB);return owner;}
 if(fn==0x55f990){assert(n==18);assert(items<128);item_ids[items]=a[15];item_data[items++]=a[16];unsigned id=next_widget++;uint32_t w=widget(id),ar=area(a[17]);wr16(g_mem,w,a[15]);wr32(g_mem,w+0x40,a[16]);snprintf(win_str(w+0x78),256,"%s",win_str(a[13]));wr16(g_mem,w+0x72,a[17]);wr16(g_mem,w+0x74,UINT16_MAX);unsigned row=rd16(g_mem,ar+0xb74);wr16(g_mem,ar+0x212+row*2,id);wr16(g_mem,ar+0xb74,row+1);wr8(g_mem,ar+0xbac,row+1);wr32(g_mem,ar+0xc,rd32(g_mem,ar+0xc)+21);wr32(g_mem,w+0x1c,row);return id;}
 if(fn==0x55fba0){assert(n==11&&a[8]==0x130&&a[10]<1200);unsigned id=next_area++;uint32_t ar=area(id);memset(g_mem+ar,0,0xbf1);wr32(g_mem,ar+0x18,0x130);wr16(g_mem,ar+0x20e,a[10]);wr16(g_mem,widget(a[10])+0x74,id);wr8(g_mem,ar+0xbab,1);wr16(g_mem,D+0x12e99e,next_area);return id;}
 if(fn==0x402d10){assert(n==0&&cpu.ecx==area(1));return 1;}
 fprintf(stderr,"unexpected %x\n",fn);abort();
}
static void prepare(unsigned ch)
{
 memset(g_mem,0,0x900000);memset(g_mem+0xa00000,0,0x600000);wr16(g_mem,S+0x382a,ch);wr32(g_mem,S+0x7fc+ch*0x300,D);wr32(g_mem,PERSON,7);wr32(g_mem,PERSON+0x39,CLUB);wr32(g_mem,PERSON+0x61,0x14000);wr16(g_mem,PERSON+0x18,(uint16_t)age);wr32(g_mem,0xae2364,100);
 wr32(g_mem,0xaebde4,SURFACE);wr32(g_mem,SURFACE+0x14,PIXELS);wr32(g_mem,SURFACE+0x10,8);wr32(g_mem,SURFACE+0xc,8);memset(g_mem+PIXELS,0x55,64);
 wr16(g_mem,D+0x12e9a0,1);uint32_t w=widget(0);wr16(g_mem,w,0x7d7);wr32(g_mem,w+4,2);wr32(g_mem,w+8,200);wr32(g_mem,w+0xc,200);wr32(g_mem,w+0x10,400);wr32(g_mem,w+0x14,230);wr32(g_mem,w+0x40,PERSON);wr16(g_mem,w+0x72,0xffff);wr16(g_mem,D+0x12f4f8,1);wr16(g_mem,D+0x12eb96,0);
 wr32(g_mem,0xb67a20,210);wr32(g_mem,0xb67a14,215);wr32(g_mem,S+0x37ee,0x823930);wr32(g_mem,S+0x37f2,0x423);press++;
}
static void open(void)
{
 wr32(g_mem,0xb67a38,1);wr32(g_mem,0xb67a1c,1);assert(player_actions_before_poll(rt_site_main_poll,D));assert(!rd32(g_mem,0xb67a38)&&!rd32(g_mem,0xb67a1c));
 assert(rd16(g_mem,0xdd6bde)==0x7dc8&&hook);args(0,NULL,0x40000000);hook();assert(rd32(g_mem,S+0x37ee)==0x823930&&rd32(g_mem,S+0x37f2)==0x423&&!rd16(g_mem,0xdd6bde));
 args(0,NULL,0x40000000);f_00870700();assert(cpu.ebx==44&&cpu.esp==STACK+4);
 uint32_t draw[]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};args(4,draw,0x40000000);f_0055f300();assert(cpu.esp==STACK+20);
}
static void input(uint32_t id,uint32_t data){wr16(g_mem,widget(5),(uint16_t)id);wr32(g_mem,widget(5)+0x40,data);uint32_t a[]={5};args(1,a,0x40000000);f_00888260();}
static void menu_order_and_left(int italian)
{
 uint32_t root=area(1);unsigned n=rd16(g_mem,root+0xb74);assert(n<=30);unsigned first=rd16(g_mem,root+0x212);assert(!strcmp(win_str(widget(first)+0x78),italian?"Squadre":"Squads"));
 int release=-1,number=-1,status=-1,market=-1;for(unsigned i=0;i<n;i++){unsigned id=rd16(g_mem,root+0x212+i*2);assert(rd32(g_mem,widget(id)+0x1c)==i);if(rd16(g_mem,widget(id))==9)release=(int)i;if(rd16(g_mem,widget(id))==5)status=(int)i;if(!strcmp(win_str(widget(id)+0x78),italian?"Trasferimenti":"Transfers"))market=(int)i;if(!strcmp(win_str(widget(id)+0x78),italian?"Modifica numeri":"Edit squad numbers"))number=(int)i;}
 assert(release>=0&&number==release-1);assert(status>=0&&market==status+1);
 unsigned last=rd16(g_mem,root+0x212+(n-1)*2);if(role_enabled)assert(!strcmp(win_str(widget(last)+0x78),italian?"Modifica ruoli":"Edit positions"));
 unsigned child=rd16(g_mem,widget(first)+0x74);uint32_t ar=area(child);wr32(g_mem,root,700);wr32(g_mem,ar,0);wr32(g_mem,ar+8,200);wr32(g_mem,ar+4,0);wr32(g_mem,ar+12,100);wr32(g_mem,widget(first)+0xc,25);
 uint32_t a[]={0x16000,0x16004};args(2,a,0x40000000);cpu.ecx=ar;f_00403760();assert(rd32(g_mem,a[0])==497&&rd32(g_mem,a[1])==25&&cpu.eax==42&&cpu.esp==STACK+12);
 unsigned market_widget=rd16(g_mem,root+0x212+(unsigned)market*2),market_area=rd16(g_mem,widget(market_widget)+0x74);ar=area(market_area);
 wr32(g_mem,ar,0);wr32(g_mem,ar+8,220);wr32(g_mem,ar+4,0);wr32(g_mem,ar+12,100);wr32(g_mem,widget(market_widget)+0xc,42);
 args(2,a,0x40000000);cpu.ecx=ar;f_00403760();assert(rd32(g_mem,a[0])==477&&rd32(g_mem,a[1])==42);

}
static uint32_t heading_object;
void f_004aeaf0(void);
void o_004aeaf0(void)
{
 assert(cpu.ecx==heading_object);
 const char *h=win_str(rd32(g_mem,heading_object));
 assert(strstr(h,"Under 18")&&!strstr(h,"Riserve")&&strstr(h,"<29 - squad number>")&&strstr(h,"<Milan - club>"));
 rt_ret_stdcall(42,8);
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);prepare(0);
 assert(!player_actions_before_poll(rt_site_main_poll,D));wr32(g_mem,0xb67a38,1);assert(!player_actions_before_poll(123,D));
 wr32(g_mem,0xb67a1c,1);wr16(g_mem,widget(0)+0x72,0);wr16(g_mem,D+0x12e99e,1);wr16(g_mem,D+0x12f4f6,1);wr16(g_mem,D+0x12e9a2,0);wr32(g_mem,area(0)+0x18,0x130);
 assert(!player_actions_before_poll(rt_site_main_poll,D)); /* closed popup link is not visible */
 wr16(g_mem,widget(0)+0x72,0xffff);open();
 assert(rd32(g_mem,D)==1&&rd16(g_mem,D+0x12f52d)==1);assert(rd16(g_mem,D+0x12f4f6)==1&&rd16(g_mem,D+0x12e9a2)==1&&!rd16(g_mem,D+0x12f4f8));
 for(unsigned i=0;i<64;i++)assert(g_mem[PIXELS+i]==0x55);
 assert(item_ids[0]==3&&item_ids[1]==5&&items==67); /* Native commands, squad destinations and the 54-widget number submenu. */
 menu_order_and_left(0);
 for(unsigned t=0;t<CLUB_TEAMS;t++)assert(item_ids[4+t]==0x7dc9&&item_data[4+t]==t);
 args(0,NULL,rt_site_profile_background);f_005e3fd0();assert(!background_calls);args(0,NULL,123);f_005e3fd0();assert(background_calls==1);
 input(0x7dc9,CLUB_U14);assert(moves==1&&move_team==CLUB_U14&&cpu.eax==0xfffffffeu&&!original_inputs);
 prepare(0);open();input(0x7e71,PLAYER_MARKET_LOAN);assert(market_offers==1&&market_kind==PLAYER_MARKET_LOAN&&cpu.eax==0xfffffffeu);
 /* Editing is Off by default; when enabled, commands are independent. */
 prepare(0);wr32(g_mem,0x9eb2dcu,4);role_enabled=1;wr8(g_mem,0x14000+0x11,20);wr8(g_mem,0x14000+0x13,20);wr8(g_mem,0x14000+0x17,20);wr8(g_mem,0x14000+0x19,20);open();menu_order_and_left(1);
 int whole_d=0,right_d=0,right_side=0;for(unsigned i=0;i<items;i++)if(item_ids[i]==0x7e70){whole_d|=item_data[i]==17;right_d|=item_data[i]==16;right_side|=item_data[i]==52;}assert(whole_d&&right_d&&right_side);
 input(0x7e70,16);assert(!role_editor_allowed(PERSON,2,4)&&role_editor_allowed(PERSON,4,4));
 args(0,NULL,0x40000000);f_00870700();int restore=0;for(unsigned i=0;i<items;i++)restore|=item_ids[i]==0x7e70&&item_data[i]==54;assert(restore);
 input(0x7e70,54);assert(!role_editor_changed(PERSON));
 role_enabled=0;args(0,NULL,0x40000000);f_00870700();for(unsigned i=0;i<items;i++)assert(item_ids[i]!=0x7e70);
 input(0x7e70,17);assert(!role_editor_changed(PERSON));
 role_editor_reset();
 prepare(0);open();input(0x7dca,42);assert(number_changes==1&&changed_number==42&&cpu.eax==0xfffffffeu);
 /* Same builder and original handler for the ordinary top-right menu. */
 args(0,NULL,0x40000000);f_00870700();assert(items==67);input(5,0);assert(original_inputs==1&&cpu.eax==0xfffffff5u);
 prepare(3);age=19;wr16(g_mem,PERSON+0x18,19);open();assert(items==64); /* U20 only, plus first/reserves */
 input(5,0);assert(original_inputs==2&&cpu.eax==0xfffffff5u);
 prepare(3);open();native_result=0;input(5,0);assert(cpu.eax==0xfffffff5u);native_result=0xfffffff5u; /* keep native confirmation parent */
 age=13;prepare(0);full_menu=1;open();assert(items==67&&!rd16(g_mem,widget(7))&&rd16(g_mem,widget(7)+0x72)==UINT16_MAX&&rd16(g_mem,area(1)+0xb74)<=30);input(0x7dc9,CLUB_U14);assert(cpu.eax==0xfffffffeu);full_menu=0;
 prepare(0);owner=0;open();assert(items==3);input(0x7dc9,CLUB_U14);assert(cpu.eax==0xfffffffeu);owner=1;
 prepare(0);playable=0;open();assert(items==63);wr32(g_mem,D,0);uint32_t a[]={UINT32_MAX};args(1,a,0x40000000);f_00888260();assert(cpu.eax==0xfffffffeu);
 prepare(0);playable=1;categories=0;open();assert(items==63);args(0,NULL,0x40000000);f_0088b8a0();assert(leaves==1);
 prepare(0);slots[0]=PERSON;wr32(g_mem,CLUB,123);wr32(g_mem,0x9eb2dc,4);
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
  age=t==CLUB_U20?19:t==CLUB_U18?17:t==CLUB_U16?15:13;wr16(g_mem,PERSON+0x18,age);
  assert(club_team_move(123,7,t,age));args(0,NULL,0x871005);
  uint32_t h=player_actions_heading(0);assert(strstr(win_str(h),club_team_name(t))&&!strstr(win_str(h),"Riserve"));
 }
 /* Exercise the rich heading call sites used by ordinary contracted players,
  * the path missed by the old plain-heading-only regression. */
 uint32_t original=rt_alloc_str("<29 - squad number>. <Massimo De Martin - player> ({}<Milan - club>{} Riserve)");
 const uint32_t sites[]={0x870cde,0x870d37,0x870e29,0x870f67};
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
  age=t==CLUB_U20?19:t==CLUB_U18?17:t==CLUB_U16?15:13;wr16(g_mem,PERSON+0x18,age);assert(club_team_move(123,7,t,age));
  for(unsigned j=0;j<4;j++){
   args(0,NULL,sites[j]);uint32_t h=player_actions_linked_heading(original);
   assert(h!=original&&strstr(win_str(h),club_team_name(t))&&!strstr(win_str(h),"Riserve"));
   assert(!strncmp(win_str(h),"<29 - squad number>. <Massimo De Martin - player> ({}<Milan - club>{}",65));
   assert(strstr(win_str(original),"Riserve"));
  }
 }
 const char *formats[]={"<29 - squad number>. <Massimo De Martin - player> (<Milan - club> Riserve)","<29 - squad number>. <Massimo De Martin - player> ({}<Milan - club> Riserve)","29. Massimo De Martin (Milan Riserve)"};
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
  age=t==CLUB_U20?19:t==CLUB_U18?17:t==CLUB_U16?15:13;wr16(g_mem,PERSON+0x18,age);assert(club_team_move(123,7,t,age));
  for(unsigned k=0;k<3;k++)for(unsigned j=0;j<4;j++){
   uint32_t input=rt_alloc_str(formats[k]);args(0,NULL,sites[j]);uint32_t h=player_actions_linked_heading(input);
   assert(h!=input&&strstr(win_str(h),club_team_name(t))&&!strstr(win_str(h),"Riserve"));assert(strstr(win_str(input),"Riserve"));
  }
 }
 age=17;wr16(g_mem,PERSON+0x18,age);assert(club_team_move(123,7,CLUB_U18,age));
 heading_object=0x18000;wr32(g_mem,heading_object,original);uint32_t draw_args[8]={0,100,790,0,7,0,3,0};args(8,draw_args,sites[0]);cpu.ecx=heading_object;
 f_004aeaf0();assert(cpu.eax==42&&cpu.esp==STACK+36&&rd32(g_mem,heading_object)==original&&strstr(win_str(original),"Riserve"));
 assert(club_team_move(123,7,CLUB_FIRST,age));args(0,NULL,sites[0]);uint32_t first_heading=player_actions_linked_heading(original);assert(strstr(win_str(first_heading),"club>{})")&&!strstr(win_str(first_heading),"Under"));
 args(0,NULL,0x40000000);assert(player_actions_linked_heading(original)==original);
 free(g_mem);puts("Player Actions: native commands, right-click overlay, explicit squad moves, age/options/ownership, cancellation and network channel passed");
}
