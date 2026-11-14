#include "win.h"
#include "options.h"
#include "regen_origin.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
const uint32_t rt_site_profile_area=1,rt_site_profile_name=2,rt_site_profile_value=3;
static uint32_t heap=0x200000;static int grouped,fourth,ability,regen,transfer_calls,origin_labels;
static uint32_t transfer_top;
static int native_unwind,pool_calls;
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n;return p;}
void rt_fatal(const char *f,...){(void)f;abort();}
int options_bool(OptionId id){return id==OPT_SHOW_REGEN_ORIGIN?regen:id==OPT_SHOW_ABILITY?ability:id==OPT_ATTRIBUTE_GROUPS?grouped:id==OPT_FOURTH_ATTRIBUTE_COLUMN?fourth:0;}
void attribute_trends_begin(uint32_t s){(void)s;}
void attribute_trends_select(unsigned i){(void)i;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a){(void)n;
 if(fn==0x53dba0){if(native_unwind){rt_unwinding=1;return 0;}snprintf(win_str(a[1]),128,"Heung-Min Son");return 0;}
 if(fn==0x7ff010)return 0x10000;
 if(fn==0x55fba0){assert(a[1]+22==a[3] && a[6]==1);return 99;}
 if(fn==0x804100){assert(a[0]==99 && a[6]==2);origin_labels++;return 0;}
 if(fn==0x5428a0){snprintf(win_str(a[1]),100,"Attribute %u",a[0]);return 0;}
 if(fn==0x543280)return 1;if(fn==0x544380||fn==0x5442f0)return 10;abort();}
void o_0087dd80(void){transfer_calls++;transfer_top=rt_arg(0);cpu.eax=42;cpu.esp+=4;}
void o_007a8350(void){pool_calls++;cpu.esp+=16;}
void f_007a8350(void);
void f_0087dd80(void);
uint32_t rt_groups_cells(uint32_t esp);uint32_t rt_groups_table(void);uint32_t rt_groups_count(void);
void groups_area_before(void);void groups_label_before(void);int groups_value_is_attribute(void);
static void frame(uint32_t ret){cpu.esp=0x100000;wr32(g_mem,cpu.esp,ret);}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);uint32_t staff=0x10000,data=0x11000,esp=0x120000;
 wr32(g_mem,0xae2364,100);wr32(g_mem,staff,7);wr32(g_mem,staff+0x61,data);wr32(g_mem,staff+0x10,1234);
 for(unsigned i=0;i<3;i++){wr32(g_mem,staff+4+i*4,0x15000+i*100);wr32(g_mem,0x15000+i*100,i);}
 for(unsigned i=0;i<31;i++){snprintf(win_str(0xddf570+i*101),100,"Attribute %u",i+1);g_mem[0xddf570+i*101+100]=10;}
 wr32(g_mem,esp+0x20,staff);wr32(g_mem,esp+0x70,staff);wr16(g_mem,data+5,195);wr16(g_mem,data+7,200);
 for(grouped=0;grouped<2;grouped++)for(fourth=0;fourth<2;fourth++)for(ability=0;ability<2;ability++){
  frame(1);wr32(g_mem,cpu.esp+4+6*4,12);groups_area_before();
  uint32_t n=rt_groups_cells(esp),first=rt_groups_table()-100;assert(n>=36);unsigned found=0;
  for(uint32_t i=0;i<rt_groups_count();i++)if(!strcmp(win_str(first+i*101),"Current Ability")||!strcmp(win_str(first+i*101),"Potential Ability")){
   found++;assert(i<(grouped?13:14));uint32_t name=0x13000,text=0x14000;snprintf(win_str(name),100,"  %s",win_str(first+i*101));
   frame(2);wr32(g_mem,cpu.esp+4+8*4,name);groups_label_before();
   frame(3);wr32(g_mem,cpu.esp+4+8*4,text);groups_label_before();assert(!groups_value_is_attribute());assert(!strcmp(win_str(text),found==1?"195":"200"));
  }
  assert(found==(ability?2:0));
 }
 regen_origin_pool_record(123,staff);assert(!strcmp(regen_origin_pool_name(123),"Heung-Min Son"));
 regen_origin_record(staff,regen_origin_pool_name(123));
 frame(99);wr32(g_mem,cpu.esp+4,155);wr32(g_mem,cpu.esp+8,519);regen=0;f_0087dd80();assert(transfer_top==155 && !origin_labels);
 frame(99);wr32(g_mem,cpu.esp+4,155);wr32(g_mem,cpu.esp+8,519);regen=1;f_0087dd80();assert(transfer_top==178 && origin_labels==2 && cpu.eax==42);
 regen_origin_record(staff,"Heung-Min Son");assert(!strcmp(regen_origin_name(staff),"Heung-Min Son"));
 uint32_t size=regen_origin_tail_size(),base;uint8_t *buf=calloc(1,size+7);regen_origin_tail_write(buf+7);
 assert(regen_origin_tail_split(buf,size+7,&base)&&base==7);regen_origin_reset();assert(regen_origin_tail_read(buf,size+7,7));assert(!strcmp(regen_origin_name(staff),"Heung-Min Son"));
 wr32(g_mem,staff+0x10,999);assert(!regen_origin_name(staff));wr32(g_mem,staff+0x10,1234);
 buf[20]^=1;assert(!regen_origin_tail_split(buf,size+7,&base));buf[20]^=1;
 assert(regen_origin_tail_split(buf,7,&base)&&base==7);assert(regen_origin_tail_read(buf,7,7));assert(!regen_origin_name(staff));
 wr32(g_mem,0xae23bc,staff);frame(99);wr32(g_mem,cpu.esp+4,0);native_unwind=1;f_007a8350();assert(rt_unwinding&&!pool_calls);rt_unwinding=0;
 free(buf);regen_origin_reset();free(g_mem);puts("profile extras: layouts, 195/200 values, options and checked regen save roundtrip passed");return 0;
}
