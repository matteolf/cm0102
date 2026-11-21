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
static int calls,unwind;static uint8_t values[31];
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *args)
{
 assert(fn==0x5431e0&&n==2&&args[0]==PERSON&&args[1]>=1&&args[1]<=31);calls++;
 memset(&cpu,0x11,sizeof cpu);memset(&fpu,0x22,sizeof fpu);rt_unwinding=unwind;
 return values[args[1]-1];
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
 memset(values,10,sizeof values);wr32(g_mem,0xae23bc,PERSON);wr32(g_mem,0xae2364,1);wr16(g_mem,0xae2c92,2001);
 wr32(g_mem,PERSON+0x61,PLAYER);wr32(g_mem,0xae23c4,PLAYER);wr32(g_mem,PLAYER,0);wr32(g_mem,0xae236c,1);wr32(g_mem,0xde1f44,MANAGER);wr32(g_mem,MANAGER+0x651d,TABLE);
 wr32(g_mem,0xb74450+0x7e2,NODE);wr32(g_mem,NODE,0x1234);wr32(g_mem,0xb74c4c,DISPLAY);
 wr32(g_mem,0xaebde4,SURFACE);wr32(g_mem,SURFACE+0x14,PIXELS);wr32(g_mem,SURFACE+0x10,64);wr32(g_mem,SURFACE+8,32);wr32(g_mem,SURFACE+12,32);
 rectangle(1,16);rectangle(2,40);rectangle(3,16);
 uint8_t player[70],person[110],training[6];memcpy(player,g_mem+PLAYER,70);memcpy(person,g_mem+PERSON,110);memcpy(training,g_mem+TABLE,6);Cpu saved=cpu;Fpu fp=fpu;
 attribute_trends_begin(PERSON);values[0]=11;g_mem[PLAYER+27]=1;memcpy(player,g_mem+PLAYER,70);attribute_trends_select(1);attribute_trends_label(1);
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
 memset(g_mem+PIXELS,0,2048);values[1]=9;g_mem[PLAYER+27]=2;attribute_trends_select(2);attribute_trends_label(2);attribute_trends_draw(widget(2));assert(coloured(0xf800)>=45&&!coloured(0x07e0));
 assert(rd16(g_mem,PIXELS+12*64+7*2)==0xf800&&rd16(g_mem,PIXELS+2*64+3*2)==0xf800&&rd16(g_mem,PIXELS+2*64+11*2)==0xf800);
 assert(!rd16(g_mem,PIXELS+2*64+2*2)&&!rd16(g_mem,PIXELS+2*64+12*2));
 memset(g_mem+PIXELS,0,2048);attribute_trends_select(3);attribute_trends_label(3);attribute_trends_draw(widget(3));assert(!coloured(0xf800)&&!coloured(0x07e0));
 int before=calls;attribute_trends_select(0);attribute_trends_label(3);assert(calls==before);
 wr32(g_mem,NODE,0x5678);attribute_trends_draw(widget(1));assert(!coloured(0x07e0));wr32(g_mem,NODE,0x1234);
 attribute_trends_begin(0);attribute_trends_select(1);attribute_trends_label(1);attribute_trends_draw(widget(1));assert(calls==before&&!coloured(0x07e0));
 /* The history survives reload and expires after thirty game days. */
 uint32_t size=attribute_trends_tail_size(),base;assert(size>24);uint8_t *tail=calloc(1,size+20);attribute_trends_tail_write(tail+20);
 assert(attribute_trends_tail_split(tail,size+20,&base)&&base==20);attribute_trends_reset();assert(attribute_trends_tail_read(tail,size+20,base));
 attribute_trends_begin(PERSON);attribute_trends_select(1);attribute_trends_label(1);attribute_trends_draw(widget(1));assert(coloured(0x07e0));
 tail[size+20-12]^=1;assert(!attribute_trends_tail_split(tail,size+20,&base));assert(attribute_trends_tail_size()==size);free(tail);
 wr16(g_mem,0xae2c90,30);attribute_trends_day();attribute_trends_begin(PERSON);attribute_trends_select(1);attribute_trends_label(1);
 memset(g_mem+PIXELS,0,2048);attribute_trends_draw(widget(1));assert(coloured(0x07e0));
 wr16(g_mem,0xae2c90,31);attribute_trends_day();attribute_trends_begin(PERSON);attribute_trends_select(1);attribute_trends_label(1);
 memset(g_mem+PIXELS,0,2048);attribute_trends_draw(widget(1));assert(!coloured(0x07e0));
 int cached=calls;attribute_trends_day();assert(calls==cached); /* unchanged raw data uses cached displayed values */
 memcpy(player,g_mem+PLAYER,70);unwind=1;g_mem[PLAYER+28]=1;memcpy(player,g_mem+PLAYER,70);attribute_trends_begin(PERSON);rt_unwinding=0;
 assert(!memcmp(player,g_mem+PLAYER,70)&&!memcmp(person,g_mem+PERSON,110)&&!memcmp(training,g_mem+TABLE,6));
 /* Managed youth/reserve players acquire a baseline without opening profiles. */
 attribute_trends_reset();unwind=0;wr16(g_mem,0xae2c90,50);wr32(g_mem,0xae2364,17);
 wr32(g_mem,0xae23b4,MANAGER);wr32(g_mem,0xae235c,1);
 wr32(g_mem,PERSON+0x39,MANAGER);wr32(g_mem,PERSON+16*110+0x39,MANAGER);
 g_mem[PERSON+0x5f]=2;memset(values,10,sizeof values);g_mem[PLAYER+28]=2;
 attribute_trends_day();assert(attribute_trends_tail_size()>24);
 wr16(g_mem,0xae2c90,51);values[0]=12;g_mem[PLAYER+28]=3;attribute_trends_day();
 attribute_trends_begin(PERSON);attribute_trends_select(1);attribute_trends_label(1);
 memset(g_mem+PIXELS,0,2048);attribute_trends_draw(widget(1));assert(coloured(0x07e0));
 wr32(g_mem,PERSON+0x61,UINT32_MAX);wr16(g_mem,0xae2c90,52);attribute_trends_day();
 assert(attribute_trends_tail_size()==0); /* retired/invalid pointer removed */
 attribute_trends_reset();free(g_mem);puts("PASS profile triangles, read-only displayed values, thirty-day expiry, bounded cached snapshots, save roundtrip and corrupt-tail rejection");return 0;
}
