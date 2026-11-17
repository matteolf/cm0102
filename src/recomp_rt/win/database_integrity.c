/* Narrow repairs for the two native failures captured in the user's log.
 * Native evidence: docs/research/2026-11-17-preview10-database.md. */
#include "win.h"
#include "../rt_host.h"
void o_00600a50(void);
RT_WRAP(00600a50, human_club_without_nation)
{
 uint32_t c=rt_arg(0),base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),staff=rd32(g_mem,0xae23bcu),sn=rd32(g_mem,0xae2364u);
 if(base&&c>=base&&(c-base)%581u==0&&(c-base)/581u<n&&!rd32(g_mem,c+83)){
  uint32_t manager=rd32(g_mem,c+0xcf);
  /* A country-less club with no human manager cannot be controlled through
   * a national team. Do not call nation_get_team(NULL) or invent a country. */
  if(!manager||(staff&&sn>=16&&manager>=staff&&(manager-staff)%110u==0&&(manager-staff)/110u<sn-16)){
   static unsigned reports;if(reports++<8)fprintf(stderr,"recomp: nation-less unmanaged club %u: national-manager lookup skipped\n",(c-base)/581u);
   rt_ret_cdecl(0);return;
  }
 }
 o_00600a50();
}
void o_00544f30(void);
RT_WRAP(00544f30, free_language_tables_once)
{
 uint32_t self=cpu.ecx;
 if(self&&self<0xfffffff0u-0x40u){
  for(unsigned off=0x20;off<0x40;off+=4){
   uint32_t p=rd32(g_mem,self+off);
   if(p&&!rt_is_block(p)){
    fprintf(stderr,"recomp: language-cache cleanup: detached non-owning/stale buffer at +%#x (%#x); valid allocations retained\n",off,p);
    wr32(g_mem,self+off,0);
   }
  }
 }
 o_00544f30();
}
