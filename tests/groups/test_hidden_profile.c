#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Cpu cpu;uint8_t *g_mem;
const uint32_t rt_site_profile_area=1,rt_site_profile_name=2,rt_site_profile_value=3;
static uint32_t heap=0x1000000;static int hidden=1,grouped=1,converted,known;
uint32_t win_static_alloc(uint32_t n){uint32_t p=heap;heap+=n+16;return p;}
int options_bool(OptionId id){assert(id==OPT_HIDDEN_ATTRIBUTES || id==OPT_ATTRIBUTE_GROUPS);return id==OPT_HIDDEN_ATTRIBUTES?hidden:grouped;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x5428a0){assert(n==4);snprintf(win_str(a[1]),a[2],"Attr %u",a[0]);return 0;}
 if(fn==0x544380){assert(n==2 && a[0]==0x20000);converted++;return 17;}
 if(fn==0x543280){known++;return 1;}
 assert(0);return 0;
}
void groups_area_before(void);
uint32_t rt_groups_cells(uint32_t esp),rt_groups_count(void),rt_groups_table(void);
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);uint32_t frame=0x4000;
 wr32(g_mem,0x10000+0x61,0x20000);g_mem[0x20000+0x11]=15;
 static const unsigned offsets[]={0x21,0x22,0x25,0x2c,0x2d,0x30,0x34,0x35,0x38,0x3b,0x41,0x42};
 static const char *const labels[]={"Consistency","Corners","Dirtiness","Important Matches","Injury Proneness","Left Foot","Natural Fitness","One On Ones","Penalties","Right Foot","Throw Ins","Versatility"};
 for(unsigned i=0;i<12;i++)g_mem[0x20000+offsets[i]]=(uint8_t)(i+2);
 uint8_t original[70];memcpy(original,g_mem+0x20000,70);
 for(unsigned i=0;i<36;i++){snprintf(win_str(0xddf570+i*101),100,"Attr %u",i+1);g_mem[0xddf570+i*101+100]=(uint8_t)(i%20+1);}
 for(int mode=0;mode<4;mode++){
  grouped=(mode&1)!=0;hidden=(mode&2)!=0;cpu.esp=0x1000;wr32(g_mem,cpu.esp,rt_site_profile_area);
  wr32(g_mem,cpu.esp+4+4*4,6);wr32(g_mem,cpu.esp+4+4*6,12);
  groups_area_before();assert(rt_arg(4)==(hidden?8u:6u));assert(rt_arg(6)==((hidden||grouped)?13u:12u));
  wr32(g_mem,frame+0x20,0x10000);wr32(g_mem,frame+0x70,0);g_mem[frame+0x1f]=0xa5;converted=known=0;
  unsigned n=rt_groups_cells(frame);assert(n==(hidden?52u:grouped?39u:36u));assert(rt_groups_count()==n);
  assert(cpu.esp==0x1000);assert(rd32(g_mem,frame+0x20)==0x10000);
  if(hidden){uint32_t start=rt_groups_table()-100+39*101;assert(g_mem[start]==1 && !strcmp(win_str(start+1),"Hidden"));
   for(unsigned i=0;i<12;i++){uint32_t p=start+(i+1)*101;assert(!strcmp(win_str(p),labels[i]));assert(g_mem[p+100]==((i==7||i==8||i==10)?17:i+2));}
   assert(converted==3 && !known && !g_mem[frame+0x1f]);
  }
  assert(!memcmp(original,g_mem+0x20000,70));
 }
 free(g_mem);puts("PASS fourth attribute column: all 12 hidden fields, native relative conversion, grouped/ungrouped layouts, masking isolation and unchanged player data");
}
