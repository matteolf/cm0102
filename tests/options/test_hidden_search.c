#include "win.h"
#include "hidden_search.h"
#include "options.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
const uint32_t rt_site_hidden_filter_tabs_area=0x81377f,rt_site_hidden_filter_body_area=0x813a3d;
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {STAFF=0x10000,PLAYER=0x20000,SESSION=0x30000,NODE=0x40000,DISPLAY=0x100000,STACK=0x400000};
static int enabled=1;
int options_bool(OptionId id){assert(id==OPT_HIDDEN_SEARCH);return enabled;}
static uint32_t slots[3],heap=0x500000;static unsigned labels,buttons,original_matches,hidden_grid,value_buttons;
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;return p;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x544380||fn==0x5442f0)return 0xa5000000u|(a[1]>20?20:a[1]);
 if(fn==0x7ff010)return slots[a[0]];
 if(fn==0x7ff270){slots[a[0]]=a[1];return 0;}
 if(fn==0x55fba0){assert(n==11);if(a[4]==9){static const uint8_t native[]={6,1,1,1,1,6,1,1,1};assert(!memcmp(g_mem+a[5],native,9));assert(a[6]==16&&a[8]==1);hidden_grid++;}return 5;}
 if(fn==0x8040a0){assert(n==11);if(a[9]==0x7e13){assert(a[6]==2&&a[3]==1&&!a[4]);assert(a[5]==1||a[5]==12);value_buttons++;}if(a[9]==0x7e11||a[9]==0x7e12){assert(a[6]==1&&a[5]==12&&a[3]==0x30&&a[4]==rd16(g_mem,0xae3150));}buttons++;return 0;}
 if(fn==0x804100){assert(n==9);labels++;return 0;}
 abort();
}
static void frame(void){cpu.esp=STACK;wr32(g_mem,STACK,0);}
static void bounds(uint32_t ret,uint32_t x1,uint32_t y1,uint32_t x2,uint32_t y2)
{Cpu saved=cpu;frame();wr32(g_mem,STACK,ret);uint32_t v[]={x1,y1,x2,y2};for(unsigned i=0;i<4;i++)wr32(g_mem,STACK+4+i*4,v[i]);hidden_search_area_before();cpu=saved;}
void o_008133a0(void){bounds(0x81377f,117,85,367,105);bounds(0x813a3d,132,125,756,450);rt_ret_cdecl(0);}
void o_00813210(void){rt_ret_cdecl(0);}
void o_00818100(void){rt_ret_cdecl(0xfffffff7u);}
void o_00804a40(void){rt_ret_stdcall(0,3);}
void f_00804a40(void);
void o_00807450(void){original_matches++;rt_ret_stdcall(42,1);}
void f_00813210(void);void f_008133a0(void);void f_00818100(void);void f_00807450(void);
static void click(unsigned id,unsigned value)
{uint32_t w=DISPLAY+0xba95eu+8;wr16(g_mem,w,id);wr32(g_mem,w+0x40,value);frame();wr32(g_mem,STACK+4,0);f_00818100();}
static void open(void){slots[0]=SESSION;slots[2]=1;frame();f_00813210();}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);wr16(g_mem,0xae3150,0x03e0);wr16(g_mem,0xae317e,0x7bef);wr16(g_mem,0xae3154,0x1234);wr16(g_mem,0xdd6cc6,0x4567);wr16(g_mem,0xaebdec,0x7fe0);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,20);wr32(g_mem,STAFF,0);wr32(g_mem,STAFF+0x61,PLAYER);wr16(g_mem,PLAYER+5,120);wr16(g_mem,PLAYER+7,180);
 wr32(g_mem,SESSION+1,19);wr32(g_mem,0xb74450+0x7e2,NODE);wr32(g_mem,0xb74c4c,DISPLAY);
 uint16_t min[HIDDEN_SEARCH_COUNT],out[HIDDEN_SEARCH_COUNT];hidden_search_get(19,0,min);for(unsigned i=0;i<HIDDEN_SEARCH_COUNT;i++)assert(min[i]==1);
 for(unsigned field=0;field<HIDDEN_SEARCH_COUNT;field++){
  min[field]=hidden_search_limit(field);hidden_search_set(19,0,min);
  unsigned offset[]={0x56,0x2c,0x21,0x22,0x25,0x34,0x2d,0x59,0x35,0x38,0x42,5,7};uint32_t source=field==0||field==7?STAFF:PLAYER;
  if(field<11)g_mem[source+offset[field]]=20;else wr16(g_mem,source+offset[field],200);
  assert(hidden_search_matches(19,0,STAFF));if(field<11)g_mem[source+offset[field]]=19;else wr16(g_mem,source+offset[field],199);
  assert(!hidden_search_matches(19,0,STAFF));assert(hidden_search_matches(18,0,STAFF)&&hidden_search_matches(19,1,STAFF));min[field]=1;
 }
 hidden_search_set(19,0,min);min[11]=192;hidden_search_set(19,0,min);
 open();click(0x7e10,3);assert(slots[2]==3);frame();f_008133a0();assert(hidden_grid==1&&value_buttons==26);
 click(0x7e12,11);click(8,0);hidden_search_get(19,0,out);assert(out[11]==192);
 open();click(0x7e10,3);click(0x7e12,11);click(9,0);hidden_search_get(19,0,out);assert(out[11]==193);
 uint32_t size=hidden_search_tail_size(),base;uint8_t *buf=malloc(size);hidden_search_tail_write(buf);hidden_search_reset();assert(hidden_search_tail_split(buf,size,&base)&&!base);assert(hidden_search_tail_read(buf,size,0));hidden_search_get(19,0,out);assert(out[11]==193);buf[12]^=1;assert(!hidden_search_tail_split(buf,size,&base));free(buf);
 /* Click labels/numbers like native Attributes: 1 -> 10 -> 15 -> 20 -> 1;
  * CA/PA advance in tens through 200 and wrap without overflowing. */
 open();click(0x7e10,3);click(0x7e13,0);click(9,0);hidden_search_get(19,0,out);assert(out[0]==10);
 open();click(0x7e10,3);click(0x7e13,0);click(9,0);hidden_search_get(19,0,out);assert(out[0]==15);
 open();click(0x7e10,3);click(0x7e13,0);click(0x7e13,0);click(0x7e13,12);click(9,0);hidden_search_get(19,0,out);assert(out[0]==1&&out[12]==10);
 open();click(0x7e10,3);click(0x7e13,11);click(9,0);hidden_search_get(19,0,out);assert(out[11]==200);
 open();click(0x7e10,3);click(0x7e13,11);click(8,0);hidden_search_get(19,0,out);assert(out[11]==200);
 out[11]=193;out[12]=1;hidden_search_set(19,0,out);
 /* Native predicate composes hidden thresholds with all existing filters. */
 uint32_t search=0x600000,row=0x610000;wr32(g_mem,search,19);assert(rt_hidden_search_active(search));wr32(g_mem,row+12,0);wr16(g_mem,PLAYER+5,192);frame();wr32(g_mem,STACK+4,row);cpu.ecx=search+0x1fa;f_00807450();assert(!cpu.eax&&!original_matches);
 wr16(g_mem,PLAYER+5,193);frame();wr32(g_mem,STACK+4,row);cpu.ecx=search+0x1fa;f_00807450();assert(cpu.eax==42&&original_matches==1);
 enabled=0;assert(!rt_hidden_search_active(search));frame();wr32(g_mem,STACK+4,row);cpu.ecx=search+0x1fa;f_00807450();assert(cpu.eax==42);
 hidden_search_get(19,0,out);assert(out[11]==193);slots[2]=3;frame();f_008133a0();assert(slots[2]==2);
 cpu.ecx=SESSION;frame();f_00804a40();wr32(g_mem,SESSION+0x3634,1);enabled=1;cpu.ecx=SESSION;frame();f_00804a40();assert(!rd32(g_mem,SESSION+0x3634));
 open();click(0x7e10,3);click(2,0);click(9,0);assert(!hidden_search_tail_size()&&!rt_hidden_search_active(search));
 /* Staff-only attributes apply to non-players; player-only requirements do not. */
 min[11]=1;min[0]=15;hidden_search_set(19,0,min);wr32(g_mem,STAFF+0x61,0);g_mem[STAFF+0x56]=15;assert(hidden_search_matches(19,0,STAFF));min[12]=100;hidden_search_set(19,0,min);assert(!hidden_search_matches(19,0,STAFF));
 wr32(g_mem,STAFF+0x69,0x22000);wr16(g_mem,0x22000+4,150);wr16(g_mem,0x22000+6,190);
 assert(hidden_search_matches_for(19,0,STAFF,1));min[11]=160;hidden_search_set(19,0,min);assert(!hidden_search_matches_for(19,0,STAFF,1));
 wr32(g_mem,STAFF+0x61,PLAYER);assert(hidden_search_matches_for(19,0,STAFF,0));assert(!hidden_search_matches_for(19,0,STAFF,1));
 hidden_search_reset();free(g_mem);puts("hidden search: 13 real thresholds, manager/list isolation, native tab, +/-/reset, Cancel/OK, predicate composition and checked save roundtrip passed");
}
