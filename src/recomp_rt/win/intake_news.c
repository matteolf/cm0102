/* Injury/recovery notifications for staged or not-yet-visible real people
 * have no usable player link. Suppress delivery, not injury/treatment logic. */
#include "win.h"
#include "player_visibility.h"
#define ITEM_SIZE 0xdfu
/* Native NewsItem: 0x78726b compares ID +0xd6; +0xda is read status.
 * Recovery 0x630f64/0x630f86 puts stage in slot 0, staff ID in slot 2. */
#define ITEM_ID 0xd6u
static uint32_t cleaned[16],store_seen,scratch;
int intake_news_unavailable(uint32_t item)
{
 if(!item)return 0;uint32_t type=rd32(g_mem,item);if(type!=2000&&type!=2001)return 0;
 uint32_t id=rd32(g_mem,item+(type==2001?0x0du:5u)),base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 if(!base||id>=n)return 1;uint32_t staff=base+id*110u;
 return rd32(g_mem,staff)!=id||!rd32(g_mem,staff+0x61)||g_mem[staff+0x5f]==6||!player_is_visible(staff);
}
static uint32_t call(uint32_t f,uint32_t self,unsigned n,const uint32_t *a)
{Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(f,n,a);if(!rt_unwinding)cpu=saved;return v;}
void o_00785d40(void);
RT_WRAP(00785d40, intake_news_delivery)
{if(intake_news_unavailable(rt_arg(0))){rt_ret_stdcall(0,3);return;}o_00785d40();}
void o_00786960(void);
RT_WRAP(00786960, intake_news_inbox)
{
 uint32_t store=cpu.ecx,manager=rt_arg(0),out_count=rt_arg(1);o_00786960();if(rt_unwinding)return;
 Cpu result=cpu;uint32_t list=cpu.eax,n=out_count?rd32(g_mem,out_count):0;if(!list||n>100)return;
 unsigned kept=0;
 for(unsigned i=0;i<n&&!rt_unwinding;i++){
  uint32_t item=list+i*ITEM_SIZE;
  if(intake_news_unavailable(item))call(0x787140u,store,3,(uint32_t[]){manager,rd32(g_mem,item+ITEM_ID),0});
  else{if(kept!=i)memmove(g_mem+list+kept*ITEM_SIZE,g_mem+item,ITEM_SIZE);kept++;}
 }
 if(!rt_unwinding){wr32(g_mem,out_count,kept);cpu=result;}
}
void o_00786fe0(void);
RT_WRAP(00786fe0, intake_news_unread)
{
 uint32_t store=cpu.ecx,manager=rt_arg(0);if(store_seen!=store){memset(cleaned,0,sizeof cleaned);store_seen=store;}
 unsigned ch=rd16(g_mem,0xb77c7au);
 if(ch<16&&manager&&cleaned[ch]!=manager){
  if(!scratch)scratch=win_static_alloc(4);
  uint32_t list=call(0x786960u,store,3,(uint32_t[]){manager,scratch,0});if(rt_unwinding)return;
  if(list)call(0x944c94u,0,1,&list);if(rt_unwinding)return;cleaned[ch]=manager;
 }
 o_00786fe0();
}
void o_00787780(void);
RT_WRAP(00787780, intake_news_loaded)
{o_00787780();if(!rt_unwinding){memset(cleaned,0,sizeof cleaned);store_seen=0;}}
