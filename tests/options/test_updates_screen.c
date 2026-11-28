/* Exercise the real Updates screen callbacks with native widget services. */
#include "../../src/recomp_rt/win/database.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static uint32_t heap=0x200000,built,shown,banner_calls;static RtFn callbacks[2];
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;return p;}
uint32_t rt_host_fn(const char *name,RtFn fn){unsigned i=!strcmp(name,"updates_input");callbacks[i]=fn;return 0x63000000+i*4;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==PUSH){assert(n==5&&a[0]==0x63000000&&a[1]==0x63000004);shown++;return 0;}
 if(fn==MENU){assert(n==11&&a[4]==1&&a[5]==15&&a[7]==33);for(unsigned i=0;i<33;i++){const char *s=win_str(a[8]+i*ITEM_SIZE+4);assert(strlen(s)<ITEM_TEXT_SIZE);if(i<2){assert(strstr(s,i==0?"Agg. 2.6 Integrati":"Agg. 2.5.2 Integrate")==s);continue;}if(i<5){assert(!strncmp(s,i==2?"Agg. 2.5 Aggiornat":i==3?"Agg. 2.24 Aggiornat":"Agg. 2.23 Aggiornat",16));continue;}unsigned k=i-5;if(k<4){assert(!strncmp(s,k==0?"Agg. 2.22 Aggiornat":k==1?"Agg. 2.21 Aggiornat":k==2?"Agg. 2.20 Aggiornat":"Agg. 2.19 Aggiornat",17));continue;}unsigned q=k-4;int j=(int)q-6;assert(!strncmp(s,q==0?"Agg. 2.18 Aggiornat":q==1?"Agg. 2.17 Aggiornat":q<4?"Agg. 2.16 Aggiornat":q==4?"Agg. 2.15 Aggiornat":q==5?"Agg. 2.14 Aggiornat":j<3?"Agg. 2.13 Aggiornat":j<4?"Agg. 2.12 Aggiornat":j<5?"Agg. 2.11 Aggiornat":j<6?"Agg. 2.10 Aggiornat":j<7?"Agg. 2.09 Aggiornat":j<8?"Agg. 2.08 Aggiornat":j<10?"Agg. 2.07 Aggiornat":j<11?"Agg. 2.06 Aggiornat":j<12?"Agg. 2.05 Aggiornat":j<13?"Agg. 2.04 Aggiornat":j<15?"Agg. 2.03 Aggiornat":j<17?"Agg. 2.02 Aggiornat":"Agg. 2.01 Aggiornat",17));}built++;return 0;}
 if(fn==BOX_TEXT){
  assert(n==11&&a[0]==100&&a[1]==10&&a[2]==790&&a[3]==70);
  assert(a[4]==0x30&&a[5]==0xf800&&a[6]==0xc&&a[7]==4&&a[8]==0xffff);
  assert(!strcmp(win_str(a[9]),TITLE_GOLD)&&a[10]==1);
  banner_calls++;
  return 7;
 }
 if(fn==SUB_HEADING){assert(strstr(win_str(a[0]) ,"2.6"));return 0;}
 if(fn==CANNOT_GO_BACK)return 0;
 if(fn==SIDE_BAR_INPUT)return 0;
 if(fn==GAME_INPUT)return 0xfffffff7u;
 if(fn==SET_PICTURE||fn==HEADING||fn==SIDE_BAR||fn==BACK_BAR)return 0;
 fprintf(stderr,"Unexpected native callback %x\n",fn);abort();
}
uint32_t youth_club_heading(uint32_t at){return at;}
uint32_t player_actions_heading(uint32_t at){return at;}
void o_00803f30(void){}
static void check_start_banner(void)
{
 uint32_t other=win_static_alloc(32);
 win_put_str(other,"Titolo localizzato",32);
 wr16(g_mem,HEADING_RED,0xf800);wr16(g_mem,TEXT_LIGHT,0xffe0);
 wr32(g_mem,cpu.esp,SETUP_HEADING_RETURN);
 wr32(g_mem,cpu.esp+4,0);wr32(g_mem,cpu.esp+8,0);wr32(g_mem,cpu.esp+12,other);
 f_00803f30();
 assert(banner_calls==1&&cpu.eax==7&&cpu.esp==0x100010);
 cpu.esp=0x100000;
 wr32(g_mem,cpu.esp,0x1234);wr32(g_mem,cpu.esp+4,7);wr32(g_mem,cpu.esp+12,other);
 f_00803f30();
 assert(rt_arg(0)==7&&rt_arg(2)==other&&banner_calls==1);
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);cpu.esp=0x100000;
 check_start_banner();
 updates_open();assert(shown==1&&callbacks[0]&&callbacks[1]);callbacks[0]();assert(built==1);
 cpu.esp=0x100000;wr32(g_mem,cpu.esp+4,0);callbacks[1]();assert(cpu.eax==0xfffffff7u);
 free(g_mem);puts("Updates screen: native push, release notes, version heading and Back routing passed");
}
