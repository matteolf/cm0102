/* Narrow repairs for the two native failures captured in the user's log.
 * Native evidence: docs/research/2026-11-17-preview10-database.md. */
#include "win.h"
#include "../rt_host.h"
#include "database_integrity.h"
#include <stdlib.h>
void o_00600a50(void);
RT_WRAP(00600a50, human_club_without_nation)
{
 uint32_t c=rt_arg(0),base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),staff=rd32(g_mem,0xae23bcu),sn=rd32(g_mem,0xae2364u);
 if(c&&base&&(c<base||(c-base)%581u||(c-base)/581u>=n)){
  static unsigned bad;if(bad++<8)fprintf(stderr,"recomp: invalid human-club reference %#x (base %#x, count %u, caller %#x): lookup rejected\n",c,base,n,rd32(g_mem,cpu.esp));
  rt_ret_cdecl(0);return;
 }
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

/* General.dat stores 79-byte per-staff indexes. Native 4cf5a0/4cf6d0
 * multiplies either index by 80 without an upper-bound/ownership check. */
void database_integrity_loaded(void)
{
 uint32_t rows=rd32(g_mem,0xae2d0cu),sn=rd32(g_mem,0xae2364u),rn=rd32(g_mem,0xae2d10u),staff=rd32(g_mem,0xae23bcu),manager=rd32(g_mem,0xae1050u),clubs=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu);
 if(!rows||!staff||!manager||!clubs||!sn||sn>2000000u||rn<sn||!nc)return;
 uint32_t bank=rd32(g_mem,manager),count=rd32(g_mem,manager+8),capacity=rd32(g_mem,manager+4);
 if(!bank||count>capacity||capacity>4000000u||rt_block_size(rows)<(uint64_t)sn*79u||rt_block_size(bank)<(uint64_t)count*80u)return;
 uint32_t *heads=malloc((size_t)sn*4),*next=malloc((size_t)(count?count:1)*4);
 if(!heads||!next){free(heads);free(next);fprintf(stderr,"recomp: contract index repair deferred: insufficient memory\n");return;}
 for(uint32_t i=0;i<sn;i++)heads[i]=UINT32_MAX;
 for(uint32_t i=0;i<count;i++){
  uint32_t at=bank+i*80u,owner=rd32(g_mem,at),club=rd32(g_mem,at+4);next[i]=UINT32_MAX;
  if(owner<sn&&club<nc){next[i]=heads[owner];heads[owner]=i;}
 }
 unsigned fixed=0,detached=0,ambiguous=0;
 for(uint32_t id=0;id<sn;id++)for(unsigned slot=0;slot<2;slot++){
  uint32_t cell=rows+id*79u+slot*4u,old=rd32(g_mem,cell);
  if(old==UINT32_MAX)continue; /* Absence is not proof of a lost contract. */
  if(old<count&&rd32(g_mem,bank+old*80u)==id&&rd32(g_mem,bank+old*80u+4)<nc)continue;
  uint32_t candidate=UINT32_MAX,matching=UINT32_MAX,choices=0,matches=0,other=rd32(g_mem,rows+id*79u+(1-slot)*4u),employer=rd32(g_mem,staff+id*110u+0x39),club_id=UINT32_MAX;
  if(employer>=clubs&&(employer-clubs)%581u==0&&(employer-clubs)/581u<nc)club_id=(employer-clubs)/581u;
  for(uint32_t j=heads[id];j!=UINT32_MAX;j=next[j]){
   uint32_t at=bank+j*80u;unsigned type=g_mem[at+0x35]&0x3fu,loan=type==6||type==7;
   if(j==other||loan!=slot)continue;
   candidate=j;choices++;if(rd32(g_mem,at+4)==club_id){matching=j;matches++;}
  }
  uint32_t value=choices==1?candidate:choices>1&&matches==1?matching:UINT32_MAX;
  wr32(g_mem,cell,value);if(value==UINT32_MAX){detached++;if(choices)ambiguous++;}else fixed++;
 }
 if(fixed||detached)fprintf(stderr,"recomp: saved contract indexes repaired: %u restored, %u invalid links detached (%u ambiguous); contract records and all player bytes preserved\n",fixed,detached,ambiguous);
 free(heads);free(next);
}
