#include "win.h"
#include "options.h"
#include "regen_origin.h"
#include "ui_strings.h"
/* The native pool can reuse player data in a DIFFERENT retired staff slot.
 * Capture the actual owner when those data enter the pool, not the receiver. */
void o_007a8350(void);
RT_WRAP(007a8350, regen_origin_pool_add)
{
 uint32_t id=rt_arg(0),base=rd32(g_mem,0xae23bcu);
 if(base && id<rd32(g_mem,0xae2364u)){
  uint32_t staff=base+id*110u,data=rd32(g_mem,staff+0x61);
  if(data)regen_origin_pool_record(rd32(g_mem,data),staff);
 }
 if(rt_unwinding)return;
 o_007a8350();
}
/* Transfer tab is natively cdecl(top,bottom). Reserve a row above its original
 * Availability row, using the same 2:7 label/value grid and native font 2. */
void o_0087dd80(void);
RT_WRAP(0087dd80, regen_origin_transfer)
{
 Cpu before=cpu;uint32_t zero=0;cpu.ecx=0xb74450u;uint32_t s=rt_callback(0x7ff010u,1,&zero);if(rt_unwinding)return;cpu=before;
 const char *found=options_bool(OPT_SHOW_REGEN_ORIGIN)?regen_origin_name(s):NULL;
 if(!found){o_0087dd80();return;}char name[128];snprintf(name,sizeof name,"%s",found);
 uint32_t top=rt_arg(0),esp=cpu.esp;wr32(g_mem,esp+4,top+23);o_0087dd80();wr32(g_mem,esp+4,top);if(rt_unwinding)return;
 Cpu result=cpu;static uint32_t scratch;if(!scratch)scratch=win_static_alloc(160);
 unsigned ch=rd16(g_mem,0xb77c7au);if(ch>=16)return;uint32_t d=rd32(g_mem,0xb74c4cu+ch*0x300u);
 g_mem[scratch+128]=2;g_mem[scratch+129]=7;uint32_t a[]={110,top,780,top+22,2,scratch+128,1,0,1,0,UINT32_MAX};cpu.ecx=d;uint32_t area=rt_callback(0x55fba0u,11,a);
 for(unsigned i=0;i<2&&!rt_unwinding;i++){snprintf(win_str(scratch),128,"%s",i?name:ui_text("Regenerated From","Rigenerato da"));uint32_t v[]={area,i,0,1,0,1,2,rd16(g_mem,i?0xaebdecu:0xae3184u),scratch};cpu.ecx=0xb74450u;rt_callback(0x804100u,9,v);}
 if(!rt_unwinding)cpu=result;
}
