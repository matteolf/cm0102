void rt_attribute_audit(const char *stage){(void)stage;}
/* Real profile trend service and renderer, with only native training simulated. */
#include "win.h"
#include "attribute_trends.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
enum {PERSON=0x10000,PLAYER=0x11000,MANAGER=0x20000,TABLE=0x30000,DISPLAY=0x40000,NODE=0x140000,SURFACE=0x150000,PIXELS=0x160000};
static int delta,calls,unwind;
uint32_t rt_block_size(uint32_t p){assert(p==TABLE);return 6;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *args)
{
 assert(fn==0x8b37c0&&n==2&&cpu.ecx==MANAGER&&args[0]==PERSON&&args[1]>=1&&args[1]<=31);calls++;
 /* The native routine temporarily applies/reverts training; even a rounding
  * change or unwind must leave opening a profile unable to alter the player. */
 memset(g_mem+PLAYER,0xab,70);memset(g_mem+PERSON,0xcd,110);memset(g_mem+TABLE,0xef,6);memset(&cpu,0x11,sizeof cpu);memset(&fpu,0x22,sizeof fpu);rt_unwinding=unwind;
 return (uint32_t)delta;
}
static uint32_t widget(unsigned i){return DISPLAY+0xba95eu+i*0x18c;}
static void rectangle(unsigned i,int width)
{
 uint32_t p=widget(i);wr32(g_mem,p+0x10,0);wr32(g_mem,p+0x14,0);wr32(g_mem,p+0x18,width);wr32(g_mem,p+0x1c,14);
}
static int coloured(uint16_t colour)
{
 int n=0;for(unsigned i=0;i<32*32;i++)if(rd16(g_mem,PIXELS+i*2)==colour)n++;return n;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 wr32(g_mem,PERSON+0x61,PLAYER);wr32(g_mem,PLAYER,0);wr32(g_mem,0xae236c,1);wr32(g_mem,0xde1f44,MANAGER);wr32(g_mem,MANAGER+0x651d,TABLE);
 wr32(g_mem,0xb74450+0x7e2,NODE);wr32(g_mem,NODE,0x1234);wr32(g_mem,0xb74c4c,DISPLAY);
 wr32(g_mem,0xaebde4,SURFACE);wr32(g_mem,SURFACE+0x14,PIXELS);wr32(g_mem,SURFACE+0x10,64);wr32(g_mem,SURFACE+8,32);wr32(g_mem,SURFACE+12,32);
 rectangle(1,16);rectangle(2,40);rectangle(3,16);
 uint8_t player[70],person[110],training[6];memcpy(player,g_mem+PLAYER,70);memcpy(person,g_mem+PERSON,110);memcpy(training,g_mem+TABLE,6);Cpu saved=cpu;Fpu fp=fpu;
 attribute_trends_begin(PERSON);delta=1;attribute_trends_select(1);attribute_trends_label(1);
 assert(!memcmp(player,g_mem+PLAYER,70)&&!memcmp(person,g_mem+PERSON,110)&&!memcmp(training,g_mem+TABLE,6));assert(!memcmp(&cpu,&saved,sizeof cpu)&&!memcmp(&fpu,&fp,sizeof fpu));
 /* Native 0x55fa98 constructs Widget at Display+0xba95e+i*0x18c.
  * +8 is the action-ID field, never the this pointer passed to draw. */
 attribute_trends_draw(widget(1)+8);assert(!coloured(0x07e0));
 attribute_trends_draw(widget(1));assert(coloured(0x07e0)>=25&&!coloured(0xf800));
 /* Solid triangle: tip above the centre, full base below it. */
 assert(rd16(g_mem,PIXELS+2*64+4*2)==0x07e0);
 assert(rd16(g_mem,PIXELS+12*64+2*2)==0x07e0&&rd16(g_mem,PIXELS+12*64+6*2)==0x07e0);
 for(int y=0;y<15;y++)for(int x=9;x<16;x++)assert(!rd16(g_mem,PIXELS+y*64+x*2));
 /* Light background stays untouched around the triangle: no border or stem. */
 memset(g_mem+PIXELS,0xff,2048);attribute_trends_draw(widget(1));
 assert(rd16(g_mem,PIXELS+1*64+4*2)==0xffff&&rd16(g_mem,PIXELS+2*64+4*2)==0x07e0);
 for(int y=0;y<15;y++)for(int x=9;x<16;x++)assert(rd16(g_mem,PIXELS+y*64+x*2)==0xffff);
 memset(g_mem+PIXELS,0,2048);delta=-1;attribute_trends_select(2);attribute_trends_label(2);attribute_trends_draw(widget(2));assert(coloured(0xf800)>=45&&!coloured(0x07e0));
 assert(rd16(g_mem,PIXELS+12*64+7*2)==0xf800&&rd16(g_mem,PIXELS+2*64+3*2)==0xf800&&rd16(g_mem,PIXELS+2*64+11*2)==0xf800);
 assert(!rd16(g_mem,PIXELS+2*64+2*2)&&!rd16(g_mem,PIXELS+2*64+12*2));
 memset(g_mem+PIXELS,0,2048);delta=0;attribute_trends_select(3);attribute_trends_label(3);attribute_trends_draw(widget(3));assert(!coloured(0xf800)&&!coloured(0x07e0));
 int before=calls;attribute_trends_select(0);attribute_trends_label(3);assert(calls==before);
 wr32(g_mem,NODE,0x5678);attribute_trends_draw(widget(1));assert(!coloured(0x07e0));wr32(g_mem,NODE,0x1234);
 attribute_trends_begin(0);attribute_trends_select(1);attribute_trends_label(1);attribute_trends_draw(widget(1));assert(calls==before&&!coloured(0x07e0));
 attribute_trends_begin(PERSON);unwind=1;delta=1;attribute_trends_select(1);attribute_trends_label(1);assert(!memcmp(player,g_mem+PLAYER,70)&&!memcmp(person,g_mem+PERSON,110)&&!memcmp(training,g_mem+TABLE,6));rt_unwinding=0;attribute_trends_draw(widget(1));assert(!coloured(0x07e0));
 wr32(g_mem,0xde1f44,0);attribute_trends_begin(PERSON);attribute_trends_select(1);before=calls;attribute_trends_label(1);assert(calls==before);
 free(g_mem);puts("PASS: profile arrows up/down/unchanged, narrow cells, tab invalidation and read-only training preview");return 0;
}
