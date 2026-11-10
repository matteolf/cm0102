/* Use the same stored training delta as the original Training screen
 * (0x8b8184 -> 0x8b37c0). No invented comparison with database attributes. */
#include "win.h"
#include "../rt_host.h"
#include "draw.h"
#include "attribute_trends.h"
static uint32_t person,node,build,selected;
static struct {uint32_t address;int sign;} arrows[32];
static unsigned count;
static uint32_t top(void){unsigned c=rd16(g_mem,0xb77c7au);return c<16?rd32(g_mem,0xb74450u+0x7e2u+c*0x300u):0;}
void attribute_trends_begin(uint32_t staff){person=staff;node=top();build=node?rd32(g_mem,node):0;selected=count=0;}
void attribute_trends_select(unsigned attribute){selected=attribute<=31?attribute:0;}
void attribute_trends_label(uint32_t widget)
{
 unsigned k=selected;selected=0;
 if(!k || !person || count>=32 || widget>=1200 || !node)return;
 uint32_t p=rd32(g_mem,person+0x61),manager=rd32(g_mem,0xde1f44u);
 if(!p || !manager)return;
 uint32_t id=rd32(g_mem,p),table=rd32(g_mem,manager+0x651du);
 if(!table || id>=rd32(g_mem,0xae236cu) || (uint64_t)(id+1)*6>rt_block_size(table))return;
 uint8_t before[70],training[6];memcpy(before,g_mem+p,70);memcpy(training,g_mem+table+id*6u,6);
 Cpu saved=cpu;Fpu fp=fpu;cpu.ecx=manager;uint32_t args[]={person,k};
 int delta=(int8_t)rt_callback(0x8b37c0u,2,args);
 memcpy(g_mem+p,before,70);memcpy(g_mem+table+id*6u,training,6);
 fpu=fp;if(rt_unwinding)return;cpu=saved;
 if(!delta)return;
 unsigned ch=rd16(g_mem,0xb77c7au);if(ch>=16)return;
 uint32_t display=rd32(g_mem,0xb74c4cu+ch*0x300u);
 arrows[count].address=display+0xba95eu+8+widget*0x18cu;
 arrows[count++].sign=delta>0?1:-1;
}
void attribute_trends_draw(uint32_t widget)
{
 if(!node || top()!=node || rd32(g_mem,node)!=build || rd32(g_mem,0xaebe0cu))return;
 int sign=0;for(unsigned i=0;i<count;i++)if(arrows[i].address==widget){sign=arrows[i].sign;break;}
 uint32_t surface=rd32(g_mem,0xaebde4u);if(!sign || !surface)return;
 DrawTarget t={g_mem+rd32(g_mem,surface+0x14),rd32(g_mem,surface+0x10),(int)rd32(g_mem,surface+8),(int)rd32(g_mem,surface+12)};
 int x1=(int32_t)rd32(g_mem,widget+0x10),y1=(int32_t)rd32(g_mem,widget+0x14),x2=(int32_t)rd32(g_mem,widget+0x18),y2=(int32_t)rd32(g_mem,widget+0x1c);
 int r=(y2-y1)/4;if(r>5)r=5;if(r<2 || x2-x1<6*r)return;
 int x=x1+2*r,y=(y1+y2)/2;
 int tri[]={x,y-sign*r,x-r,y,x+r,y};uint16_t colour=sign>0?0x37e6u:0xfa8au;
 draw_polygon(&t,tri,3,colour,256);draw_line(&t,x,y,x,y+sign*r,colour);draw_line(&t,x+1,y,x+1,y+sign*r,colour);
}
